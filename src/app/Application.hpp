#pragma once

#include "render/VulkanContext.hpp"
#include "dsp/DSPPipeline.hpp"
#include "dsp/RingBuffer.hpp"

#include <SDL.h>

#include <atomic>
#include <string>
#include <array>

namespace wmp {

class Application {
public:
    bool initialize();
    int run();
    void shutdown();

private:
    static void audio_callback(void* userdata, Uint8* stream, int length);

    SDL_Window* window_ = nullptr;
    VulkanContext vulkan_;
    SpscRingBuffer<float, 8192> audio_ring_;
    DSPPipeline dsp_{2048};
    std::array<float, 2048> dsp_input_{};
    SDL_AudioDeviceID capture_device_ = 0;
    bool running_ = false;
};

} // namespace wmp

