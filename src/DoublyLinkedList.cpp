#include "DoublyLinkedList.h"

DoublyLinkedList::DoublyLinkedList()
    : head(new Node("", "")),
      tail(new Node("", "")),
      count(0)
{
    head->next = tail;
    tail->prev = head;
}

DoublyLinkedList::~DoublyLinkedList()
{
    clear();

    delete head;
    delete tail;
}

void DoublyLinkedList::insertBetween(Node *node, Node *previous, Node *next)
{
    node->prev = previous;
    node->next = next;

    previous->next = node;
    next->prev = node;
}

Node *DoublyLinkedList::pushFront(const std::string &key,
                                  const std::string &value)
{
    Node *node = new Node(key, value);
    insertBetween(node, head, head->next);
    ++count;

    return node;
}

Node *DoublyLinkedList::pushBack(const std::string &key,
                                 const std::string &value)
{
    Node *node = new Node(key, value);
    insertBetween(node, tail->prev, tail);
    ++count;

    return node;
}

void DoublyLinkedList::remove(Node *node)
{
    if (node == nullptr || node == head || node == tail)
    {
        return;
    }

    node->prev->next = node->next;
    node->next->prev = node->prev;

    delete node;

    --count;
}

void DoublyLinkedList::moveToFront(Node *node)
{
    if (node == nullptr || node == head || node == tail)
    {
        return;
    }

    if (head->next == node)
    {
        return;
    }

    node->prev->next = node->next;
    node->next->prev = node->prev;

    insertBetween(node, head, head->next);
}

Node *DoublyLinkedList::front() const
{
    if (empty())
    {
        return nullptr;
    }

    return head->next;
}

Node *DoublyLinkedList::back() const
{
    if (empty())
    {
        return nullptr;
    }

    return tail->prev;
}

bool DoublyLinkedList::empty() const
{
    return count == 0;
}

std::size_t DoublyLinkedList::size() const
{
    return count;
}

std::vector<std::pair<std::string, std::string>>
DoublyLinkedList::entries() const
{
    std::vector<std::pair<std::string, std::string>> result;

    result.reserve(count);

    Node *current = head->next;

    while (current != tail)
    {
        result.emplace_back(current->getKey(), current->getValue());
        current = current->next;
    }

    return result;
}

void DoublyLinkedList::clear()
{
    Node *current = head->next;

    while (current != tail)
    {
        Node *nextNode = current->next;
        delete current;
        current = nextNode;
    }

    head->next = tail;
    tail->prev = head;

    count = 0;
}
