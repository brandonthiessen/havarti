#pragma once

#include <atomic>
#include <cassert>
#include <cstddef>

namespace havarti {

// A single-producer, single-consumer ring buffer
// The buffer has Capacity slots, of which Capacity - 1 are usable.
template <typename T, size_t Capacity>
class SpscRingBuffer {
    // Queue capacity must be a power of 2.
    static_assert(Capacity > 0);
    static_assert((Capacity & (Capacity - 1)) == 0);

public:
    SpscRingBuffer() : buffer_(new T[Capacity]) {
    }
    ~SpscRingBuffer() {
        delete[] buffer_;
    }

    // SPSC ring buffer represents a communication channel and cannot be copied or moved.
    SpscRingBuffer(const SpscRingBuffer&) = delete;
    SpscRingBuffer& operator=(const SpscRingBuffer&) = delete;
    SpscRingBuffer(SpscRingBuffer&&) = delete;
    SpscRingBuffer& operator=(SpscRingBuffer&&) = delete;

    // Producer thread only
    [[nodiscard]] T* try_claim() {
        const size_t head = head_.load(std::memory_order_relaxed);
        const size_t next = (head + 1) & (Capacity - 1);

        if (next == cached_tail_) {
            cached_tail_ = tail_.load(std::memory_order_acquire);
            if (next == cached_tail_)
                return nullptr;  // really full
        }

        return &buffer_[head];
    }

    void commit() {
        const size_t head = head_.load(std::memory_order_relaxed);
        head_.store((head + 1) & (Capacity - 1), std::memory_order_release);
    }

    // Consumer thread only
    [[nodiscard]] const T* try_peek() {
        size_t tail = tail_.load(std::memory_order_relaxed);

        // Check if buffer is empty
        if (tail == cached_head_) {
            cached_head_ = head_.load(std::memory_order_acquire);
            if (tail == cached_head_)
                return nullptr;  // really empty
        }

        return &buffer_[tail];
    }

    void pop() {
        size_t tail = tail_.load(std::memory_order_relaxed);
        tail_.store((tail + 1) & (Capacity - 1), std::memory_order_release);
    }

private:
    T* buffer_{nullptr};
    alignas(64) std::atomic<size_t> head_{0};
    size_t cached_tail_{0};
    alignas(64) std::atomic<size_t> tail_{0};
    size_t cached_head_{0};
};

}  // namespace havarti
