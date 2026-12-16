#include "dsp/DSPPipeline.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace wmp {

DSPPipeline::DSPPipeline(std::size_t fft_size)
    : fft_size_(fft_size),
      window_(fft_size),
      history_(fft_size),
      complex_(fft_size) {
    for (std::size_t i = 0; i < fft_size_; ++i) {
        window_[i] = 0.5f * (1.0f - std::cos(
            2.0f * std::numbers::pi_v<float> * static_cast<float>(i)
            / static_cast<float>(fft_size_ - 1)));
    }
}

void DSPPipeline::fft(std::vector<std::complex<float>>& values) {
    const std::size_t n = values.size();
    for (std::size_t i = 1, j = 0; i < n; ++i) {
        std::size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(values[i], values[j]);
    }

    for (std::size_t length = 2; length <= n; length <<= 1) {
        const float angle = -2.0f * std::numbers::pi_v<float>
            / static_cast<float>(length);
        const std::complex<float> wlen(std::cos(angle), std::sin(angle));
        for (std::size_t i = 0; i < n; i += length) {
            std::complex<float> w(1.0f, 0.0f);
            for (std::size_t j = 0; j < length / 2; ++j) {
                const std::complex<float> u = values[i + j];
                const std::complex<float> v = values[i + j + length / 2] * w;
                values[i + j] = u + v;
                values[i + j + length / 2] = u - v;
                w *= wlen;
            }
        }
    }
}

float DSPPipeline::attack_decay(float value, float previous, float attack, float decay) {
    return value > previous
        ? previous + (value - previous) * attack
        : previous + (value - previous) * decay;
}

DSPSnapshot DSPPipeline::process(const float* samples, std::size_t sample_count) {
    const std::size_t count = std::min(sample_count, fft_size_);
    for (std::size_t i = 0; i < fft_size_; ++i) {
        const std::size_t source = i < count ? i : 0;
        history_[i] = samples[source];
        complex_[i] = std::complex<float>(history_[i] * window_[i], 0.0f);
    }
    fft(complex_);

    float sub_bass = 0.0f;
    float bass = 0.0f;
    float mid = 0.0f;
    float treble = 0.0f;
    float energy = 0.0f;

    constexpr float sample_rate = 48000.0f;
    for (std::size_t bin = 1; bin < fft_size_ / 2; ++bin) {
        const float hz = static_cast<float>(bin) * sample_rate
            / static_cast<float>(fft_size_);
        const float magnitude = std::min(
            1.0f,
            std::abs(complex_[bin]) / static_cast<float>(fft_size_) * 2.0f);
        energy += magnitude * magnitude;
        if (hz >= 20.0f && hz < 60.0f) sub_bass += magnitude;
        else if (hz >= 60.0f && hz < 250.0f) bass += magnitude;
        else if (hz >= 250.0f && hz < 2000.0f) mid += magnitude;
        else if (hz >= 2000.0f && hz < 16000.0f) treble += magnitude;

        const float log_position = (std::log2(hz / 20.0f)
            / std::log2(16000.0f / 20.0f));
        if (hz >= 20.0f && hz <= 16000.0f) {
            const std::size_t output = std::min<std::size_t>(
                snapshot_.spectrum.size() - 1,
                static_cast<std::size_t>(log_position * snapshot_.spectrum.size()));
            snapshot_.spectrum[output] = std::max(
                snapshot_.spectrum[output], magnitude);
        }
    }

    for (float& magnitude : snapshot_.spectrum) {
        magnitude *= 0.82f;
    }

    energy = std::sqrt(energy / static_cast<float>(fft_size_ / 2));
    snapshot_.sub_bass = attack_decay(sub_bass * 0.08f, snapshot_.sub_bass, 0.28f, 0.055f);
    snapshot_.bass = attack_decay(bass * 0.035f, snapshot_.bass, 0.32f, 0.060f);
    snapshot_.mid = attack_decay(mid * 0.012f, snapshot_.mid, 0.20f, 0.075f);
    snapshot_.treble = attack_decay(treble * 0.006f, snapshot_.treble, 0.18f, 0.090f);
    snapshot_.energy = attack_decay(std::min(1.0f, energy), snapshot_.energy, 0.22f, 0.070f);

    snapshot_.transient = snapshot_.bass > previous_bass_energy_ * 1.25f
        ? std::clamp(snapshot_.bass - previous_bass_energy_, 0.0f, 1.0f)
        : 0.0f;
    snapshot_.beat = attack_decay(snapshot_.transient > 0.12f ? 1.0f : 0.0f,
        snapshot_.beat, 0.65f, 0.12f);
    previous_bass_energy_ = snapshot_.bass;
    ++snapshot_.sequence;
    return snapshot_;
}

} // namespace wmp
