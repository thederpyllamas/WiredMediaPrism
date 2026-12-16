#pragma once

#include <vulkan/vulkan.h>
#include <SDL.h>

#include <cstdint>
#include <vector>

namespace wmp {

class VulkanContext {
public:
    bool initialize(SDL_Window* window);
    bool recreate_swapchain();
    void render();
    void shutdown();

    bool is_initialized() const { return initialized_; }

private:
    VkInstance instance_ = VK_NULL_HANDLE;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkPhysicalDevice physical_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue graphics_queue_ = VK_NULL_HANDLE;
    VkQueue present_queue_ = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    std::vector<VkImage> images_;
    std::vector<VkImageView> image_views_;
    VkCommandPool command_pool_ = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> command_buffers_;
    std::vector<VkSemaphore> image_available_;
    std::vector<VkSemaphore> render_finished_;
    std::vector<VkFence> in_flight_;
    std::uint32_t image_index_ = 0;
    std::uint32_t frame_index_ = 0;
    std::uint32_t graphics_family_ = 0;
    std::uint32_t present_family_ = 0;
    VkFormat format_ = VK_FORMAT_B8G8R8A8_SRGB;
    VkExtent2D extent_{};
    bool initialized_ = false;
};

} // namespace wmp

