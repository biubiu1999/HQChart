// SpscQueue.h
#pragma once
#include <atomic>
#include <vector>

template<typename T>
class SpscQueue
{
public:
    explicit SpscQueue(size_t size)
        : queue_(size), mask_(size - 1)
    {
        // size 必须是 2 的幂
    }

    bool Push(const T& item) {
        size_t head = head_.load(std::memory_order_relaxed);
        size_t next = (head + 1) & mask_;
        if (next == tail_.load(std::memory_order_acquire))
            return false; // full
        queue_[head] = item;
        head_.store(next, std::memory_order_release);
        return true;
    }

    bool Pop(T& item) {
        size_t tail = tail_.load(std::memory_order_relaxed);
        if (tail == head_.load(std::memory_order_acquire))
            return false; // empty
        item = queue_[tail];
        tail_.store((tail + 1) & mask_, std::memory_order_release);
        return true;
    }

private:
    std::vector<T> queue_;
    const size_t mask_;
    std::atomic<size_t> head_{ 0 };
    std::atomic<size_t> tail_{ 0 };

};
