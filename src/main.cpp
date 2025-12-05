#include <cstdint>
#include <iostream>
#include <disruptor/barrier.h>
#include <disruptor/batch_processor.h>
#include <disruptor/sequence.h>
#include <disruptor/ring_buffer.h>
#include <thread>

void producer(RingBuffer<int>& ring_buffer, SingleProducerSequencer& sps) {
    std::cout << "[producer] starting..." << std::endl;
    for (int i = 0; i < 1000; i++) {
        int64_t slot = sps.next();
        int& x = ring_buffer.get(slot);
        x = i; 
        sps.publish(slot);
        // Simulate some latency
        if (i % 10 == 0) std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
    std::cout << "[producer] done." << std::endl;
}

void h11(int& in, [[maybe_unused]] int64_t seq) {
    std::printf("%d: Processing in handler 1.1\n", in);
}

void h12(int& in, [[maybe_unused]] int64_t seq) {
    std::printf("%d: Processing in handler 1.2\n", in);
}

void h2(int& in, [[maybe_unused]] int64_t seq) {
    std::printf("%d: Processing in handler 2\n", in);
}

int main() {
    std::cout << "C++ Disruptor Diamond Graph Demo" << std::endl;
    RingBuffer<int> ring_buffer(1024);
    SingleProducerSequencer sequencer(1024);

    // Barrier for first phase, waits for the producer
    SingleSequenceBarrier barrier_producer(sequencer.get_cursor());

    // Phase 1 Processors
    // Events are processed in paralled by both of these processors
    BatchEventProcessor phase11(ring_buffer, barrier_producer, h11);
    BatchEventProcessor phase12(ring_buffer, barrier_producer, h12);

    // Barrier for second Phase (Join)
    // The events cannot be processed untill both of the above are finished
    std::vector<Sequence*> upstream_sequences;
    upstream_sequences.push_back(phase11.get_sequence());
    upstream_sequences.push_back(phase12.get_sequence());
    CompositeSequenceBarrier barrier_phase1end(upstream_sequences);

    // Phase 2 Processor
    BatchEventProcessor phase2(ring_buffer, barrier_phase1end, h2);

    // Producer must not overwrite the slowest among the last consumer
    // in this case the last phase is a single sequence barrier
    sequencer.add_gating_sequence(phase2.get_sequence());

    std::thread t3([&](){ phase2.run(); });
    std::thread t2([&](){ phase12.run(); });
    std::thread t1([&](){ phase11.run(); });

    producer(ring_buffer, sequencer);

    int64_t expected_sequence = 999;
 
    std::cout << "[main] waiting for drain..." << std::endl;
    while (phase2.get_sequence()->load_acquire() < expected_sequence) {
        std::this_thread::yield();
    }
 
    std::cout << "[main] processed all events" << std::endl;

    phase11.halt();
    phase12.halt();
    phase2.halt();

    t1.join();
    t2.join();
    t3.join();

    std::cout << "Finished" << std::endl;
    return 0;
}

