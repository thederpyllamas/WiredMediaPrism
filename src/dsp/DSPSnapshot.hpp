#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace wmp {

struct DSPSnapshot {
    float sub_bass = 0.0f;
    float bass = 0.0f;
    float mid = 0.0f;
    float treble = 0.0f;
    float energy = 0.0f;
    float beat = 0.0f;
    float transient = 0.0f;
    std::array<float, 256> spectrum{};
    std::uint64_t sequence = 0;
};

} // namespace wmp
