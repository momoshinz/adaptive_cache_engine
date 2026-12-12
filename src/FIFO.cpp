#include "include/FIFO.h"

FIFO::FIFO(std::size_t capacity)
    : capacity(capacity)
{
}

bool FIFO::put(const std::string& key,
               const std::string& value)
{
    Node* existingNode = hashTable.find(key);

    if (existingNode != nullptr)
    {
        existingNode->setValue(value);
        return true;
    }

    if (capacity == 0)
    {
        return false;
    }

    if (isFull())
    {
        Node* oldestNode = cacheList.front();

        std::string oldestKey = oldestNode->getKey();

        hashTable.remove(oldestKey);

        cacheList.remove(oldestNode);
    }

    Node* newNode = cacheList.pushBack(key, value);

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