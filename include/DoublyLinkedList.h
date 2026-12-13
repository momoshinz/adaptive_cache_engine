#pragma once
#include "Node.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

class DoublyLinkedList
{
private:
    Node *head;
    Node *tail;
    std::size_t count;

    void insertBetween(
        Node *node,
        Node *previous,
        Node *next);

public:
    DoublyLinkedList();

    ~DoublyLinkedList();

    DoublyLinkedList(const DoublyLinkedList &) = delete;
    DoublyLinkedList &operator=(const DoublyLinkedList &) = delete;

    Node *pushFront(
        const std::string &key,
        const std::string &value);

    Node *pushBack(
        const std::string &key,
        const std::string &value);

    void remove(Node *node);

    void moveToFront(Node *node);

    Node *front() const;

    Node *back() const;

    bool empty() const;

    std::size_t size() const;

    std::vector<std::pair<std::string, std::string>>
    entries() const;

    void clear();
};
