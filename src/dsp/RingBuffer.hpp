#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace wmp {

template <typename T, std::size_t Capacity>
class SpscRingBuffer {
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");

public:
    bool try_push(const T& value) {
        const std::size_t write = write_.load(std::memory_order_relaxed);
        const std::size_t next = (write + 1) & mask_;
        if (next == read_.load(std::memory_order_acquire)) {
            ++dropped_;
            return false;
        }
        storage_[write] = value;
        write_.store(next, std::memory_order_release);
        return true;
    }

    std::optional<T> try_pop() {
        const std::size_t read = read_.load(std::memory_order_relaxed);
        if (read == write_.load(std::memory_order_acquire)) {
            return std::nullopt;
        }
        T value = storage_[read];
        read_.store((read + 1) & mask_, std::memory_order_release);
        return value;
    }

    std::size_t size() const {
        const std::size_t write = write_.load(std::memory_order_acquire);
        const std::size_t read = read_.load(std::memory_order_acquire);
        return (write - read) & mask_;
    }

    std::uint64_t dropped_samples() const {
        return dropped_.load(std::memory_order_relaxed);
    }

private:
    static constexpr std::size_t mask_ = Capacity - 1;
    alignas(64) std::array<T, Capacity> storage_{};
    alignas(64) std::atomic<std::size_t> read_{0};
    alignas(64) std::atomic<std::size_t> write_{0};
    alignas(64) std::atomic<std::uint64_t> dropped_{0};
};

} // namespace wmp

