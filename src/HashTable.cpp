#include "include/HashTable.h"
#include <iostream>
#include <functional>

HashTable::HashTable(std::size_t size)
    : bucketCount(size == 0 ? 101 : size),
      elementCount(0)
{
    buckets = new HashNode*[bucketCount];

    for (std::size_t i = 0; i < bucketCount; i++)
    {
        buckets[i] = nullptr;
    }
}

HashTable::~HashTable()
{
    clear();
    delete[] buckets;
}

std::size_t HashTable::hashFunction(const std::string& key) const
{
    return std::hash<std::string>{}(key) % bucketCount;
}

void HashTable::insert(const std::string& key, Node* value)
{
    std::size_t index = hashFunction(key);

    HashNode* current = buckets[index];

    while (current != nullptr)
    {
        if (current->key == key)
        {
            current->value = value;
            return;
        }

        current = current->next;
    }

    HashNode* newNode = new HashNode(key, value);

    newNode->next = buckets[index];
    buckets[index] = newNode;

    ++elementCount;
}

Node* HashTable::find(const std::string& key) const
{
    std::size_t index = hashFunction(key);

    HashNode* current = buckets[index];

    while (current != nullptr)
    {
        if (current->key == key)
        {
            return current->value;
        }

        current = current->next;
    }

    return nullptr;
}

bool HashTable::remove(const std::string& key)
{
    std::size_t index = hashFunction(key);

    HashNode* current = buckets[index];
    HashNode* previous = nullptr;

    while (current != nullptr)
    {
        if (current->key == key)
        {
            if (previous == nullptr)
            {
                buckets[index] = current->next;
            }
            else
            {
                previous->next = current->next;
            }

            delete current;
            --elementCount;

            return true;
        }

        previous = current;
        current = current->next;
    }

    return false;
}

void HashTable::clear()
{
    for (std::size_t i = 0; i < bucketCount; i++)
    {
        HashNode* current = buckets[i];

        while (current != nullptr)
        {
            HashNode* nextNode = current->next;

            delete current;

            current = nextNode;
        }

        buckets[i] = nullptr;
    }

    elementCount = 0;
}

std::size_t HashTable::size() const
{
    return elementCount;
}