#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <vector>

namespace gb {

/// Wait-free single-producer / single-consumer ring buffer for audio samples.
template<typename T>
class SpscRingBuffer
{
public:
    explicit SpscRingBuffer(size_t capacityPowerOfTwo = 1u << 15)
    {
        size_t cap = 1;
        while (cap < capacityPowerOfTwo)
            cap <<= 1;
        m_buffer.resize(cap);
        m_mask = cap - 1;
    }

    size_t capacity() const { return m_buffer.size(); }

    size_t available() const
    {
        return m_write.load(std::memory_order_acquire) - m_read.load(std::memory_order_acquire);
    }

    /// Producer side. Returns the number of items actually written.
    size_t write(const T *data, size_t count)
    {
        const size_t w = m_write.load(std::memory_order_relaxed);
        const size_t r = m_read.load(std::memory_order_acquire);
        const size_t free = capacity() - (w - r);
        count = std::min(count, free);
        for (size_t i = 0; i < count; ++i)
            m_buffer[(w + i) & m_mask] = data[i];
        m_write.store(w + count, std::memory_order_release);
        return count;
    }

    /// Consumer side. Returns the number of items actually read.
    size_t read(T *data, size_t count)
    {
        const size_t r = m_read.load(std::memory_order_relaxed);
        const size_t w = m_write.load(std::memory_order_acquire);
        count = std::min(count, w - r);
        for (size_t i = 0; i < count; ++i)
            data[i] = m_buffer[(r + i) & m_mask];
        m_read.store(r + count, std::memory_order_release);
        return count;
    }

    /// Consumer side: drops items so that at most @p keep remain.
    void discardDownTo(size_t keep)
    {
        const size_t r = m_read.load(std::memory_order_relaxed);
        const size_t w = m_write.load(std::memory_order_acquire);
        if (w - r > keep)
            m_read.store(w - keep, std::memory_order_release);
    }

private:
    std::vector<T> m_buffer;
    size_t m_mask = 0;
    std::atomic<size_t> m_write{0};
    std::atomic<size_t> m_read{0};
};

} // namespace gb
