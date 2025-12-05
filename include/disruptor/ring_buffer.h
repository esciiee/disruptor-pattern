#pragma once

#include <vector>
#include <cstdint>
#include <cassert>
#include <cstddef>
#include <cstdint>

template <typename T>
class RingBuffer {
public:
    explicit RingBuffer(std::size_t size);

    // get non_const reference to the slot that needs to be updates
    T& get(std::int64_t sequence);

private:
    const std::int64_t _size;
    const std::int64_t _mask;
    std::vector<T> _buffer;
};

