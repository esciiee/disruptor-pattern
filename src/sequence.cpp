#include "disruptor/sequence.h"
#include <atomic>
#include <cstdint>
#include <thread>

Sequence::Sequence(int64_t initial_value) : _value(initial_value) {};

int64_t Sequence::load_relaxed() const {
    return _value.load(std::memory_order_relaxed);
}

int64_t Sequence::load_acquire() const {
    return _value.load(std::memory_order_acquire);
}

void Sequence::store_relaxed(int64_t value) {
    return _value.store(value, std::memory_order_relaxed);
}

void Sequence::store_release(int64_t value) {
    return _value.store(value, std::memory_order_release);
}


SingleProducerSequencer::SingleProducerSequencer(int64_t buffer_size) 
        : _buffer_size(buffer_size),
          _producer_cursor(-1),
          _cached_gating_seq(-1) 
    {}

// This will contain the slowest of the conumer in the final pahse;
// Ex: consider Event -> Serailzation -> Bussiness Logics -> (Event) + (Logging)
// in the above case the prodcuer waits for the slowerst of the event and logger
// to publish an event, both of them must be  tracked
void SingleProducerSequencer::add_gating_sequence(Sequence* seq) {
    _gating_sequences.push_back(seq);
}

int64_t SingleProducerSequencer::next() {
    int64_t current = _producer_cursor.load_relaxed();
    int64_t next_seq = current + 1;
    int64_t wrap_point = next_seq - _buffer_size;
 
    // caching here is safe
    // suppose the cached sequence is lesser comparer to min_seq,
    // that means fi we have free slots until cached, we can always publish in them
    // as they in total order the consumer seq will only move ahead,
    // with an upper bpund of the slowest all producer enfirced though single sequence barrier or 
    // composite barrier depedning on single or multi producer
    if (wrap_point > _cached_gating_seq) {
        int64_t min_gate = get_minimum_sequence();
        while (wrap_point > min_gate) {
            std::this_thread::yield();
            min_gate = get_minimum_sequence();
        }
        _cached_gating_seq = min_gate;
    }

    return next_seq;
}

void SingleProducerSequencer::publish(int64_t sequence) {
    _producer_cursor.store_release(sequence);
}

Sequence& SingleProducerSequencer::get_cursor() { return _producer_cursor; }

int64_t SingleProducerSequencer::get_minimum_sequence() {
    // If no consumers, we can theoretically overwrite everything.
    // But for safety, usually we return 'current' (doesn't overwrite unpublished).
    // For this SPSC/SPMC implementation, if no consumers, assume -1 (free to go).
    if (_gating_sequences.empty()) return _producer_cursor.load_relaxed();

    int64_t min_seq = INT64_MAX;
    // Scan all consumers
    for (Sequence* seq : _gating_sequences) {
        int64_t val = seq->load_acquire();
        if (val < min_seq) min_seq = val;
    }
    return min_seq;
}

