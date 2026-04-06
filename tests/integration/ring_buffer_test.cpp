#include "sdr/dsp/buffers/lock_free_ring_buffer.hpp"

#include <cassert>

int main() {
    sdr::dsp::buffers::LockFreeRingBuffer<int> buffer(4);
    assert(buffer.push(1));
    assert(buffer.push(2));
    assert(buffer.push(3));
    assert(buffer.push(4));
    assert(!buffer.push(5));
    assert(buffer.size() == 4);

    const auto first = buffer.pop();
    const auto second = buffer.pop();
    assert(first.has_value() && *first == 1);
    assert(second.has_value() && *second == 2);
    assert(buffer.size() == 2);
    return 0;
}
