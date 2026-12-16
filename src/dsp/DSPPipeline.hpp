#pragma once

#include "dsp/DSPSnapshot.hpp"

#include <array>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace wmp {

class DSPPipeline {
public:
    explicit DSPPipeline(std::size_t fft_size = 2048);

    DSPSnapshot process(const float* samples, std::size_t sample_count);

private:
    void fft(std::vector<std::complex<float>>& values);
    float attack_decay(float value, float previous, float attack, float decay);

    std::size_t fft_size_;
    std::size_t cursor_ = 0;
    std::vector<float> window_;
    std::vector<float> history_;
    std::vector<std::complex<float>> complex_;
    DSPSnapshot snapshot_;
    float previous_bass_energy_ = 0.0f;
};

} // namespace wmp
