#include "LRU.h"

LRU::LRU(std::size_t capacity)
    : ICache(capacity)
{
}

std::optional<std::string> LRU::get(const std::string &key)
{
    Node *node = hashTable.find(key);

    if (node == nullptr)
    {
        ++statistics.misses;
        return std::nullopt;
    }

    ++statistics.hits;
    cacheList.moveToFront(node);
    return node->getValue();
}

std::optional<std::string> LRU::put(const std::string &key,
                                    const std::string &value)
{
    Node *existingNode = hashTable.find(key);

    if (existingNode != nullptr)
    {
        existingNode->setValue(value);
        cacheList.moveToFront(existingNode);
        return std::nullopt;
    }

    if (maxSize == 0)
    {
        return std::nullopt;
    }

    std::optional<std::string> evictedValue = std::nullopt;

    if (cacheList.size() >= maxSize)
    {
        Node *oldestNode = cacheList.back();

        if (oldestNode != nullptr)
        {
            evictedValue = oldestNode->getValue();
            std::string oldestKey = oldestNode->getKey();
            hashTable.remove(oldestKey);
            cacheList.remove(oldestNode);

            ++statistics.evictions;
        }
    }

    Node *newNode = cacheList.pushFront(key, value);

    hashTable.insert(key, newNode);

    return evictedValue;
}

bool LRU::remove(const std::string &key)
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

bool LRU::contains(const std::string &key) const
{
    return hashTable.find(key) != nullptr;
}

Entries LRU::entries() const
{
    return cacheList.entries();
}

std::size_t LRU::size() const
{
    return cacheList.size();
}

void LRU::clear()
{
    cacheList.clear();
    hashTable.clear();
    statistics = Stats{};
}

Policy LRU::policy() const
{
    return Policy::LRU;
}
