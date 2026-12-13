#pragma once

#include <string>
#include <cstddef>
#include "Node.h"

class HashTable
{
    private:
        struct HashNode
        {
            std::string key;
            Node* value;
            HashNode* next;

            HashNode(const std::string& k, Node* v)
                : key(k), value(v), next(nullptr)
            {
            }
        };

        HashNode** buckets;
        std::size_t bucketCount;
        std::size_t elementCount;

        std::size_t hashFunction(const std::string& key) const;

    public:
        explicit HashTable(std::size_t size = 101);

        ~HashTable();

        HashTable(const HashTable&) = delete;
        HashTable& operator=(const HashTable&) = delete;

        void insert(const std::string& key, Node* value);

        Node* find(const std::string& key) const;

        bool remove(const std::string& key);

        void clear();

        std::size_t size() const;
};