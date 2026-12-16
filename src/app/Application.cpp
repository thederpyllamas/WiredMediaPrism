#include "app/Application.hpp"

#include <iostream>

namespace wmp {

bool Application::initialize() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
        return false;
    }

    window_ = SDL_CreateWindow(
        "WiredMediaPrism",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1280,
        720,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN);
    if (!window_) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << '\n';
        return false;
    }

    if (!vulkan_.initialize(window_)) {
        std::cerr << "Vulkan initialization failed\n";
        return false;
    }

    SDL_AudioSpec wanted{};
    SDL_AudioSpec obtained{};
    wanted.freq = 48000;
    wanted.format = AUDIO_F32SYS;
    wanted.channels = 2;
    wanted.samples = 1024;
    wanted.callback = &Application::audio_callback;
    wanted.userdata = this;
    capture_device_ = SDL_OpenAudioDevice(
        nullptr, 1, &wanted, &obtained, 0);
    if (capture_device_ == 0) {
        std::cerr << "SDL capture unavailable: " << SDL_GetError() << '\n';
    } else {
        SDL_PauseAudioDevice(capture_device_, 0);
        std::cout << "SDL capture active: " << obtained.freq
            << " Hz, " << static_cast<int>(obtained.channels)
            << " channels\n";
    }
    running_ = true;
    return true;
}

void Application::audio_callback(void* userdata, Uint8* stream, int length) {
    auto* application = static_cast<Application*>(userdata);
    const float* floats = reinterpret_cast<const float*>(stream);
    const std::size_t float_count = static_cast<std::size_t>(length)
        / sizeof(float);
    for (std::size_t i = 0; i + 1 < float_count; i += 2) {
        application->audio_ring_.try_push((floats[i] + floats[i + 1]) * 0.5f);
    }
}

int Application::run() {
    SDL_Event event{};
    while (running_) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running_ = false;
            } else if (event.type == SDL_WINDOWEVENT
                && event.window.event == SDL_WINDOWEVENT_RESIZED) {
                vulkan_.recreate_swapchain();
            } else if (event.type == SDL_KEYDOWN && event.key.repeat == 0
                && SDL_GetWindowFlags(window_) & SDL_WINDOW_INPUT_FOCUS) {
                switch (event.key.keysym.sym) {
                case SDLK_ESCAPE:
                    running_ = false;
                    break;
                case SDLK_g:
                    std::cout << "Gamepad Mode toggle requested\n";
                    break;
                case SDLK_r:
                    std::cout << "Shader/preset hot reload requested\n";
                    break;
                case SDLK_n:
                    std::cout << "Next preset requested\n";
                    break;
                case SDLK_p:
                    std::cout << "Previous preset requested\n";
                    break;
                case SDLK_a:
                    std::cout << "Cycle audio source requested\n";
                    break;
                case SDLK_f:
                    std::cout << "Toggle OSD requested\n";
                    break;
                default:
                    break;
                }
            }
        }
        std::size_t index = 0;
        while (index < dsp_input_.size()) {
            const auto sample = audio_ring_.try_pop();
            if (!sample) break;
            dsp_input_[index++] = *sample;
        }
        if (index == dsp_input_.size()) {
            dsp_.process(dsp_input_.data(), dsp_input_.size());
        }
        vulkan_.render();
    }
    return 0;
}

void Application::shutdown() {
    if (capture_device_ != 0) {
        SDL_PauseAudioDevice(capture_device_, 1);
        SDL_CloseAudioDevice(capture_device_);
        capture_device_ = 0;
    }
    vulkan_.shutdown();
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    SDL_Quit();
}

} // namespace wmp

