#pragma once
#include <string>

class DoublyLinkedList;

class Node
{
private:
    std::string key;
    std::string value;

    Node *prev;
    Node *next;

    friend class DoublyLinkedList;

public:
    Node(const std::string &key, const std::string &value)
        : key(key), value(value), prev(nullptr), next(nullptr)
    {
    }

    const std::string &getKey() const
    {
        return key;
    }

    const std::string &getValue() const
    {
        return value;
    }

    void setValue(const std::string &newValue)
    {
        value = newValue;
    }
};
