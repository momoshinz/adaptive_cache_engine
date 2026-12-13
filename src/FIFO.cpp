#include "include/FIFO.h"

FIFO::FIFO(std::size_t capacity)
    : capacity(capacity)
{
}

bool FIFO::put(const std::string& key,
               const std::string& value)
{
    // Check whether the key already exists
    Node* existingNode = hashTable.find(key);

    if (existingNode != nullptr)
    {
        existingNode->setValue(value);
        return true;
    }

    // A cache with zero capacity cannot store data
    if (capacity == 0)
    {
        return false;
    }

    // If the cache is full, remove the oldest entry
    if (isFull())
    {
        Node* oldestNode = cacheList.front();

        std::string oldestKey = oldestNode->getKey();

        hashTable.remove(oldestKey);

        cacheList.remove(oldestNode);
    }

    // Add the new entry to the end of the list
    Node* newNode = cacheList.pushBack(key, value);

    // Store the address of the new node in Hash Table
    hashTable.insert(key, newNode);

    return true;
}

bool FIFO::get(const std::string& key,
               std::string& value)
{
    Node* node = hashTable.find(key);

    if (node == nullptr)
    {
        return false;
    }

    value = node->getValue();

    // FIFO does not change the order after GET

    return true;
}

bool FIFO::remove(const std::string& key)
{
    Node* node = hashTable.find(key);

    if (node == nullptr)
    {
        return false;
    }

    hashTable.remove(key);

    cacheList.remove(node);

    return true;
}

void FIFO::clear()
{
    cacheList.clear();

    hashTable.clear();
}

std::size_t FIFO::size() const
{
    return cacheList.size();
}

bool FIFO::isFull() const
{
    return cacheList.size() >= capacity;
}

bool FIFO::isEmpty() const
{
    return cacheList.empty();
}