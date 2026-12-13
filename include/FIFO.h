#pragma once

#include <string>
#include <cstddef>

#include "DoublyLinkedList.h"
#include "HashTable.h"

class FIFO
{
    private:
        std::size_t capacity;

        DoublyLinkedList cacheList;
        HashTable hashTable;

    public:
        explicit FIFO(std::size_t capacity);

        bool put(const std::string& key,
                const std::string& value);

        bool get(const std::string& key,
                std::string& value);

        bool remove(const std::string& key);

        void clear();

        std::size_t size() const;

        bool isFull() const;

        bool isEmpty() const;
};