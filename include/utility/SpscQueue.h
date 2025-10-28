// SpscQueue.h
#pragma once
#include <atomic>
#include <vector>

template<typename T>
class SpscQueue
{
public:
    explicit SpscQueue(size_t size)
        : m_queue(size), m_mask(size - 1)
    {
        // size 必须是 2 的幂
    }

    bool Push(const T& item)
    {
        size_t head = m_head.load(std::memory_order_relaxed);
        size_t next = (head + 1) & m_mask;

        if (next == m_tail.load(std::memory_order_acquire))
            return false; // full

        m_queue[head] = item;
        m_head.store(next, std::memory_order_release);

        return true;
    }

    bool Pop(T& item)
    {
        size_t tail = m_tail.load(std::memory_order_relaxed);

        if (tail == m_head.load(std::memory_order_acquire))
            return false; // empty

        item = m_queue[tail];
        m_tail.store((tail + 1) & m_mask, std::memory_order_release);

        return true;
    }

private:
    std::vector<T> m_queue;
    const size_t m_mask;
    std::atomic<size_t> m_head{ 0 };
    std::atomic<size_t> m_tail{ 0 };

};
