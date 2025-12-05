#pragma once

#include "sequence.h"
#include <cstdint>
#include <vector>

class SingleSequenceBarrier {
public:
    SingleSequenceBarrier(Sequence& cursor);
    // waiting on a barrier, 
    // while waiting it is possible that in case of multi producer
    // the slot is booked by another producer, although this will 
    // only happen in case of producer barrier, not in consumer
    // if the thread is halted, there must be a way to exit the wait loop
    // in this case we return the latest cursor available
    // it must be ensured on the caller side that the case is handled
    std::int64_t wait_for(std::int64_t next_sequence, const std::atomic<bool>& running);
private:
    Sequence& _cursor;
};

// a single consumer waiting on multiple concumers to finish
class CompositeSequenceBarrier {
public:
    CompositeSequenceBarrier(const std::vector<Sequence*>& sequence);
    // works just like single sequence, but instead waits for min sequnce among all
    // gets the min sequence as all the slots above the min sequence are already processed by other sequneces
    // as the min sequence completes, furthoer prooducer or consumers are free to process this
    std::int64_t wait_for(std::int64_t next_sequence, const std::atomic<bool>& running);
private:
    std::int64_t get_min_sequence() const;
    std::vector<Sequence*> _sequences;
};

