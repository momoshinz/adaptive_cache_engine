#include "FIFO.h"

FIFO::FIFO(std::size_t capacity)
    : ICache(capacity)
{
}

std::optional<std::string> FIFO::get(const std::string &key)
{
    Node *node = hashTable.find(key);

    if (node == nullptr)
    {
        ++statistics.misses;
        return std::nullopt;
    }

    ++statistics.hits;
    return node->getValue();
}

std::optional<std::string> FIFO::put(const std::string &key,
                                     const std::string &value)
{
    Node *existingNode = hashTable.find(key);

    if (existingNode != nullptr)
    {
        existingNode->setValue(value);
        return std::nullopt;
    }
    if (maxSize == 0)
    {
        return std::nullopt;
    }

    std::optional<std::string> evictedValue = std::nullopt;
    if (cacheList.size() >= maxSize)
    {
        Node *oldestNode = cacheList.front();

        if (oldestNode != nullptr)
        {
            evictedValue = oldestNode->getValue();
            std::string oldestKey = oldestNode->getKey();
            hashTable.remove(oldestKey);
            cacheList.remove(oldestNode);

            ++statistics.evictions;
        }
    }

    Node *newNode = cacheList.pushBack(key, value);
    hashTable.insert(key, newNode);
    return evictedValue;
}

bool FIFO::remove(const std::string &key)
{
    Node *node = hashTable.find(key);

    if (node == nullptr)
    {
        return false;
    }

    hashTable.remove(key);
    cacheList.remove(node);

    return true;
}

bool FIFO::contains(const std::string &key) const
{
    return hashTable.find(key) != nullptr;
}

Entries FIFO::entries() const
{
    return cacheList.entries();
}

std::size_t FIFO::size() const
{
    return cacheList.size();
}

void FIFO::clear()
{
    cacheList.clear();

    hashTable.clear();

    statistics = Stats{};
}

Policy FIFO::policy() const
{
    return Policy::FIFO;
}
