#pragma once

#include <cstddef>
#include <atomic>
#include <cstdint>
#include <vector>

#ifdef __cpp_lib_hardare_destructive_interface_size
    using std::hardware_destructive_interface_size;
#else
    constexpr std::size_t hardware_destructive_interference_size = 64;
#endif // __cpp_lib_hardware

class Sequence {
public:
    Sequence(int64_t initial_value = -1);
    int64_t load_relaxed() const;
    int64_t load_acquire() const;
    void store_relaxed(int64_t value);
    void store_release(int64_t value);

private:
    char _pad_left[hardware_destructive_interference_size];
    std::atomic<std::int64_t> _value;
    char _pad_right[hardware_destructive_interference_size - sizeof(std::atomic<std::int64_t>)];
};

class SingleProducerSequencer {
public:
    SingleProducerSequencer(int64_t buffer_size);

    // This will contain the slowest of the conumer in the final pahse;
    // Ex: consider Event -> Serailzation -> Bussiness Logics -> (Event) + (Logging)
    // in the above case the prodcuer waits for the slowerst of the event and logger
    // to publish an event, both of them must be  tracked
    void add_gating_sequence(Sequence* seq);

    // the next sequence, that is a consumed slot
    // if the slot is occupied, it waits for the slowest of the gating sequences to move
    int64_t next();

    // commit the slots, making it available for the conumers
    void publish(int64_t sequence);

    Sequence& get_cursor();

private:
    int64_t get_minimum_sequence();
    const int64_t _buffer_size;
    Sequence _producer_cursor; 
    std::vector<Sequence*> _gating_sequences;
    int64_t _cached_gating_seq;
};
