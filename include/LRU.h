#pragma once

#include "CacheBase.h"
#include "DoublyLinkedList.h"
#include "HashTable.h"

class LRU : public ICache
{
private:
    DoublyLinkedList cacheList;
    HashTable hashTable;

public:
    explicit LRU(std::size_t capacity);

    std::optional<std::string> get(const std::string &key) override;
    std::optional<std::string> put(const std::string &key,
                                   const std::string &value) override;

    bool remove(const std::string &key) override;
    bool contains(const std::string &key) const override;

    Entries entries() const override;

    std::size_t size() const override;

    void clear() override;

    Policy policy() const override;
};
