#pragma once

#include <cstddef>
#include <vector>

template <typename T>
class RingBuffer
{
private:
    std::vector<T> data;

    std::size_t cap;
    std::size_t start;
    std::size_t count;

public:
    explicit RingBuffer(std::size_t capacity)
        : data(capacity),
          cap(capacity),
          start(0),
          count(0)
    {
    }

    void push(const T &value)
    {
        if (cap == 0)
        {
            return;
        }

        if (count < cap)
        {
            data[(start + count) % cap] = value;
            ++count;
        }
        else
        {
            data[start] = value;
            start = (start + 1) % cap;
        }
    }

    std::size_t size() const
    {
        return count;
    }

    std::size_t capacity() const
    {
        return cap;
    }

    void clear()
    {
        start = 0;
        count = 0;
    }

    std::vector<T> snapshot() const
    {
        std::vector<T> result;
        result.reserve(count);

        if (cap == 0)
        {
            return result;
        }

        for (std::size_t i = 0; i < count; ++i)
        {
            result.push_back(data[(start + i) % cap]);
        }

        return result;
    }
};
