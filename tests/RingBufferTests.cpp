#include "dsp/RingBuffer.hpp"

#include <cassert>
#include <cstdint>

int ring_buffer_tests() {
    wmp::SpscRingBuffer<float, 8> ring;
    for (int i = 0; i < 7; ++i) {
        assert(ring.try_push(static_cast<float>(i)));
    }
    assert(!ring.try_push(99.0f));
    assert(ring.dropped_samples() == 1);
    for (int i = 0; i < 7; ++i) {
        const auto value = ring.try_pop();
        assert(value && static_cast<int>(*value) == i);
    }
    assert(ring.try_pop() == std::nullopt);
    return 0;
}

