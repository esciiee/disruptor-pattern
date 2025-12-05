#include <disruptor/ring_buffer.h>
#include <stdexcept>

template class RingBuffer<int>;

template<typename T>
RingBuffer<T>::RingBuffer(size_t size): _size(static_cast<int64_t>(size)),
          _mask(static_cast<int64_t>(size - 1)),
          _buffer(size)
{
    if ((size & (size - 1)) != 0) {
        throw std::runtime_error("Size must be power of 2");
    }
}

template<typename T>
T& RingBuffer<T>::get(int64_t sequence) {
    return _buffer[static_cast<size_t>(sequence & _mask)];
}

