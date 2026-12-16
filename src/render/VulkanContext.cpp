#include "render/VulkanContext.hpp"

#include <SDL_vulkan.h>

#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <vector>

namespace wmp {

namespace {

VkBool32 debug_callback(
    VkDebugUtilsMessageSeverityFlagBitsEXT,
    VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT* data,
    void*) {
    std::cerr << "[Vulkan] " << (data->pMessage ? data->pMessage : "unknown") << '\n';
    return VK_FALSE;
}

} // namespace

bool VulkanContext::initialize(SDL_Window* window) {
    unsigned int extension_count = 0;
    if (!SDL_Vulkan_GetInstanceExtensions(window, &extension_count, nullptr)) {
        std::cerr << "SDL_Vulkan_GetInstanceExtensions failed: " << SDL_GetError() << '\n';
        return false;
    }
    std::vector<const char*> extensions(extension_count);
    SDL_Vulkan_GetInstanceExtensions(window, &extension_count, extensions.data());

#ifdef WMP_ENABLE_VALIDATION
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
#endif

    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "WiredMediaPrism";
    app.applicationVersion = VK_MAKE_API_VERSION(0, 0, 1, 0);
    app.pEngineName = "WiredMediaPrism";
    app.engineVersion = VK_MAKE_API_VERSION(0, 0, 1, 0);
    app.apiVersion = VK_API_VERSION_1_2;

    VkInstanceCreateInfo instance{};
    instance.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance.pApplicationInfo = &app;
    instance.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    instance.ppEnabledExtensionNames = extensions.data();
#ifdef WMP_ENABLE_VALIDATION
    const char* validation[] = {"VK_LAYER_KHRONOS_validation"};
    instance.enabledLayerCount = 1;
    instance.ppEnabledLayerNames = validation;
#endif

    if (vkCreateInstance(&instance, nullptr, &instance_) != VK_SUCCESS) {
        std::cerr << "vkCreateInstance failed\n";
        return false;
    }

    if (!SDL_Vulkan_CreateSurface(window, instance_, &surface_)) {
        std::cerr << "SDL_Vulkan_CreateSurface failed: " << SDL_GetError() << '\n';
        return false;
    }

    uint32_t device_count = 0;
    vkEnumeratePhysicalDevices(instance_, &device_count, nullptr);
    std::vector<VkPhysicalDevice> devices(device_count);
    vkEnumeratePhysicalDevices(instance_, &device_count, devices.data());
    if (devices.empty()) return false;

    uint32_t selected_score = 0;
    for (VkPhysicalDevice candidate : devices) {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(candidate, &properties);
        uint32_t queue_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &queue_count, nullptr);
        std::vector<VkQueueFamilyProperties> queues(queue_count);
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &queue_count, queues.data());

        bool found_graphics = false;
        bool found_present = false;
        for (uint32_t i = 0; i < queue_count; ++i) {
            VkBool32 present = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(candidate, i, surface_, &present);
            if (queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                graphics_family_ = i;
                found_graphics = true;
            }
            if (present) {
                present_family_ = i;
                found_present = true;
            }
        }
        if (!found_graphics || !found_present) continue;

        uint32_t score = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 10000 : 100;
        score += properties.limits.maxImageDimension2D / 1024;
        if (score > selected_score) {
            selected_score = score;
            physical_ = candidate;
        }
    }
    if (physical_ == VK_NULL_HANDLE) return false;

    std::vector<VkDeviceQueueCreateInfo> queue_infos;
    std::vector<uint32_t> unique_families;
    if (graphics_family_ != present_family_) {
        unique_families = {graphics_family_, present_family_};
    } else {
        unique_families = {graphics_family_};
    }
    constexpr float priority = 1.0f;
    for (uint32_t family : unique_families) {
        VkDeviceQueueCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        info.queueFamilyIndex = family;
        info.queueCount = 1;
        info.pQueuePriorities = &priority;
        queue_infos.push_back(info);
    }

    const char* extensions_needed[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkPhysicalDeviceFeatures features{};
    VkDeviceCreateInfo device_info{};
    device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_info.queueCreateInfoCount = static_cast<uint32_t>(queue_infos.size());
    device_info.pQueueCreateInfos = queue_infos.data();
    device_info.enabledExtensionCount = 1;
    device_info.ppEnabledExtensionNames = extensions_needed;
    device_info.pEnabledFeatures = &features;
    if (vkCreateDevice(physical_, &device_info, nullptr, &device_) != VK_SUCCESS) return false;

    vkGetDeviceQueue(device_, graphics_family_, 0, &graphics_queue_);
    vkGetDeviceQueue(device_, present_family_, 0, &present_queue_);

    if (!recreate_swapchain()) return false;
    initialized_ = true;
    return true;
}

bool VulkanContext::recreate_swapchain() {
    if (device_ == VK_NULL_HANDLE) return false;

    VkSurfaceCapabilitiesKHR capabilities{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_, surface_, &capabilities);
    uint32_t format_count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical_, surface_, &format_count, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(format_count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical_, surface_, &format_count, formats.data());
    VkSurfaceFormatKHR chosen = formats.front();
    for (const VkSurfaceFormatKHR& candidate : formats) {
        if (candidate.format == VK_FORMAT_B8G8R8A8_SRGB
            && candidate.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosen = candidate;
            break;
        }
    }
    format_ = chosen.format;

    uint32_t present_count = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physical_, surface_, &present_count, nullptr);
    std::vector<VkPresentModeKHR> modes(present_count);
    vkGetPhysicalDeviceSurfacePresentModesKHR(physical_, surface_, &present_count, modes.data());
    VkPresentModeKHR present_mode = VK_PRESENT_MODE_FIFO_KHR;
    for (VkPresentModeKHR mode : modes) {
        if (mode == VK_PRESENT_MODE_MAILBOX_KHR) present_mode = mode;
    }

    extent_ = capabilities.currentExtent;
    if (extent_.width == std::numeric_limits<uint32_t>::max()) return false;

    uint32_t image_count = std::clamp(
        capabilities.minImageCount + 1,
        capabilities.minImageCount,
        capabilities.maxImageCount == 0 ? capabilities.minImageCount + 1 : capabilities.maxImageCount);

    VkSwapchainCreateInfoKHR create{};
    create.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    create.surface = surface_;
    create.minImageCount = image_count;
    create.imageFormat = format_;
    create.imageColorSpace = chosen.colorSpace;
    create.imageExtent = extent_;
    create.imageArrayLayers = 1;
    create.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    create.imageSharingMode = graphics_family_ == present_family_
        ? VK_SHARING_MODE_EXCLUSIVE : VK_SHARING_MODE_CONCURRENT;
    if (graphics_family_ != present_family_) {
        uint32_t families[] = {graphics_family_, present_family_};
        create.queueFamilyIndexCount = 2;
        create.pQueueFamilyIndices = families;
    }
    create.preTransform = capabilities.currentTransform;
    create.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    create.presentMode = present_mode;
    create.clipped = VK_TRUE;
    create.oldSwapchain = swapchain_;

    VkSwapchainKHR new_swapchain = VK_NULL_HANDLE;
    if (vkCreateSwapchainKHR(device_, &create, nullptr, &new_swapchain) != VK_SUCCESS) return false;
    if (swapchain_ != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(device_);
        vkDestroySwapchainKHR(device_, swapchain_, nullptr);
    }
    swapchain_ = new_swapchain;

    uint32_t count = 0;
    vkGetSwapchainImagesKHR(device_, swapchain_, &count, nullptr);
    images_.resize(count);
    vkGetSwapchainImagesKHR(device_, swapchain_, &count, images_.data());

    for (VkImageView view : image_views_) vkDestroyImageView(device_, view, nullptr);
    image_views_.clear();
    for (VkImage image : images_) {
        VkImageViewCreateInfo view{};
        view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view.image = image;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = format_;
        view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        view.subresourceRange.levelCount = 1;
        view.subresourceRange.layerCount = 1;
        VkImageView image_view = VK_NULL_HANDLE;
        if (vkCreateImageView(device_, &view, nullptr, &image_view) != VK_SUCCESS) return false;
        image_views_.push_back(image_view);
    }

    if (command_pool_ == VK_NULL_HANDLE) {
        VkCommandPoolCreateInfo pool{};
        pool.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        pool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        pool.queueFamilyIndex = graphics_family_;
        vkCreateCommandPool(device_, &pool, nullptr, &command_pool_);
        VkCommandBufferAllocateInfo allocate{};
        allocate.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocate.commandPool = command_pool_;
        allocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocate.commandBufferCount = static_cast<uint32_t>(images_.size());
        command_buffers_.resize(images_.size());
        vkAllocateCommandBuffers(device_, &allocate, command_buffers_.data());

        image_available_.resize(images_.size());
        render_finished_.resize(images_.size());
        in_flight_.resize(images_.size());
        for (std::size_t i = 0; i < images_.size(); ++i) {
            VkSemaphoreCreateInfo semaphore{};
            semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
            vkCreateSemaphore(device_, &semaphore, nullptr, &image_available_[i]);
            vkCreateSemaphore(device_, &semaphore, nullptr, &render_finished_[i]);
            VkFenceCreateInfo fence{};
            fence.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
            fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
            vkCreateFence(device_, &fence, nullptr, &in_flight_[i]);
        }
    }
    frame_index_ = 0;
    return true;
}

void VulkanContext::render() {
    if (!initialized_ || swapchain_ == VK_NULL_HANDLE) return;
    VkFence fence = in_flight_[frame_index_];
    vkWaitForFences(device_, 1, &fence, VK_TRUE, UINT64_MAX);
    vkResetFences(device_, 1, &fence);

    VkResult acquired = vkAcquireNextImageKHR(
        device_, swapchain_, UINT64_MAX, image_available_[frame_index_], VK_NULL_HANDLE, &image_index_);
    if (acquired == VK_ERROR_OUT_OF_DATE_KHR || acquired == VK_SUBOPTIMAL_KHR) {
        recreate_swapchain();
        return;
    }
    if (acquired != VK_SUCCESS) return;

    VkCommandBuffer command = command_buffers_[image_index_];
    vkResetCommandBuffer(command, 0);
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(command, &begin);

    VkImageMemoryBarrier before{};
    before.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    before.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    before.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    before.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    before.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    before.image = images_[image_index_];
    before.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    before.subresourceRange.levelCount = 1;
    before.subresourceRange.layerCount = 1;
    before.srcAccessMask = 0;
    before.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &before);

    const VkClearColorValue color{{0.015f, 0.02f, 0.05f, 1.0f}};
    VkImageSubresourceRange range{};
    range.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    range.levelCount = 1;
    range.layerCount = 1;
    vkCmdClearColorImage(command, images_[image_index_],
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &color, 1, &range);

    VkImageMemoryBarrier after = before;
    after.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    after.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    after.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    after.dstAccessMask = 0;
    vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 1, &after);
    vkEndCommandBuffer(command);

    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &image_available_[frame_index_];
    submit.pWaitDstStageMask = &wait_stage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &command;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &render_finished_[frame_index_];
    vkQueueSubmit(graphics_queue_, 1, &submit, fence);

    VkPresentInfoKHR present{};
    present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &render_finished_[frame_index_];
    present.swapchainCount = 1;
    present.pSwapchains = &swapchain_;
    present.pImageIndices = &image_index_;
    VkResult presented = vkQueuePresentKHR(present_queue_, &present);
    if (presented == VK_ERROR_OUT_OF_DATE_KHR || presented == VK_SUBOPTIMAL_KHR) {
        recreate_swapchain();
    }
    frame_index_ = (frame_index_ + 1) % static_cast<uint32_t>(images_.size());
}

void VulkanContext::shutdown() {
    if (device_ != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(device_);
        for (std::size_t i = 0; i < image_available_.size(); ++i) {
            vkDestroySemaphore(device_, image_available_[i], nullptr);
            vkDestroySemaphore(device_, render_finished_[i], nullptr);
            vkDestroyFence(device_, in_flight_[i], nullptr);
        }
        if (command_pool_ != VK_NULL_HANDLE) vkDestroyCommandPool(device_, command_pool_, nullptr);
        for (VkImageView view : image_views_) vkDestroyImageView(device_, view, nullptr);
        if (swapchain_ != VK_NULL_HANDLE) vkDestroySwapchainKHR(device_, swapchain_, nullptr);
        vkDestroyDevice(device_, nullptr);
    }
    if (surface_ != VK_NULL_HANDLE && instance_ != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(instance_, surface_, nullptr);
    }
    if (instance_ != VK_NULL_HANDLE) vkDestroyInstance(instance_, nullptr);
    instance_ = VK_NULL_HANDLE;
    surface_ = VK_NULL_HANDLE;
    device_ = VK_NULL_HANDLE;
    swapchain_ = VK_NULL_HANDLE;
    initialized_ = false;
}

} // namespace wmp

