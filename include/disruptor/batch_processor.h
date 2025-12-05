#pragma once

#include "disruptor/ring_buffer.h"
#include "disruptor/sequence.h"
#include <atomic>

template <typename T, typename Barrier, typename EventHandler>
class BatchEventProcessor {
public:
    BatchEventProcessor(RingBuffer<T>& ring_buffer,
                        Barrier& barrier,
                        EventHandler& handler)
        : _ring_buffer(ring_buffer),
          _barrier(barrier),
          _sequence(-1),
          _handler(handler),
          _running(false)
    {}

    void run() {
        _running.store(true, std::memory_order_relaxed);
        int64_t next_sequence = _sequence.load_relaxed() + 1;
        while (true) {
            int64_t available_sequence = _barrier.wait_for(next_sequence, _running);
            if (available_sequence >= next_sequence) {
            while (next_sequence <= available_sequence) {
                T& data = _ring_buffer.get(next_sequence);
                _handler(data, next_sequence);
                next_sequence++;
            }
            _sequence.store_release(next_sequence - 1);
            } else {
                // the reason for wake up might be running halt or spurious
                if (!_running.load(std::memory_order_acquire)) {
                    // halt
                    break;
                }
            }
        }
    }

    Sequence* get_sequence() {
        return &_sequence;
    }

    void halt() {
        _running.store(false, std::memory_order_release);
    }

private:
    RingBuffer<T>& _ring_buffer;
    Barrier& _barrier;
    Sequence _sequence;
    EventHandler& _handler;
    std::atomic<bool> _running;
};

