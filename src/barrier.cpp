#include "disruptor/barrier.h"
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

SingleSequenceBarrier::SingleSequenceBarrier(Sequence& cursor) : _cursor(cursor) {}

int64_t SingleSequenceBarrier::wait_for(std::int64_t next_sequence, const std::atomic<bool>& running) {
    int64_t current = _cursor.load_acquire();
    while (current < next_sequence) {
        if (!running.load(std::memory_order_relaxed)) {
            return _cursor.load_acquire();
        }
        std::this_thread::yield();
        current = _cursor.load_acquire();
    }
    return current;
}

CompositeSequenceBarrier::CompositeSequenceBarrier(const std::vector<Sequence*>& sequences) : _sequences(sequences) {}

int64_t CompositeSequenceBarrier::get_min_sequence() const {
    int64_t min_seq = INT64_MAX;
    for (Sequence* seq: _sequences) {
        int64_t val = seq->load_acquire();
        if (val < min_seq) min_seq = val;
    }
    return min_seq;
}

int64_t CompositeSequenceBarrier::wait_for(int64_t next_sequence, const std::atomic<bool>& running) {
    int64_t current = get_min_sequence();
    while (current < next_sequence) {
        while (!running.load(std::memory_order_relaxed)) {
            return get_min_sequence();
        }
        std::this_thread::yield();
        current = get_min_sequence();
    }
    return current;
}

