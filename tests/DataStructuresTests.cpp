#include "DoublyLinkedList.h"
#include "include/HashTable.h"
#include "Node.h"
#include "RingBuffer.h"

#include <iostream>
#include <string>
#include <vector>

int passed = 0;
int failed = 0;

void check(bool condition, const std::string &message)
{
    if (condition)
    {
        std::cout << "[PASS] " << message << '\n';
        ++passed;
    }
    else
    {
        std::cout << "[FAIL] " << message << '\n';
        ++failed;
    }
}

std::string keysOf(const DoublyLinkedList &list)
{
    std::string result;

    for (const auto &entry : list.entries())
    {
        result += entry.first;
    }

    return result;
}

std::string joinValues(const std::vector<std::string> &values)
{
    std::string result;

    for (const std::string &value : values)
    {
        result += value;
    }

    return result;
}

void testHashTableBasics()
{
    std::cout << "\n===* HashTable Basic Tests *===\n";

    HashTable table;

    Node a("A", "1");
    Node b("B", "2");

    check(table.size() == 0, "New hash table should be empty");
    check(table.find("A") == nullptr, "Missing key should return nullptr");

    table.insert("A", &a);
    table.insert("B", &b);

    check(table.size() == 2, "Insert should increase size");
    check(table.find("A") == &a, "Find should return the stored node for A");
    check(table.find("B") == &b, "Find should return the stored node for B");

    Node a2("A", "new");
    table.insert("A", &a2);

    check(table.size() == 2, "Inserting an existing key should not increase size");
    check(table.find("A") == &a2, "Inserting an existing key should replace its node");

    check(table.remove("A"), "Remove should succeed for an existing key");
    check(table.find("A") == nullptr, "Removed key should not be found");
    check(table.size() == 1, "Remove should decrease size");
    check(!table.remove("A"), "Remove should fail for a missing key");
    check(table.find("B") == &b, "Other keys should stay after a remove");
}

void testHashTableCollisions()
{
    std::cout << "\n===* HashTable Collision Tests *===\n";

    HashTable table(1);

    Node n1("K1", "1");
    Node n2("K2", "2");
    Node n3("K3", "3");
    Node n4("K4", "4");
    Node n5("K5", "5");

    table.insert("K1", &n1);
    table.insert("K2", &n2);
    table.insert("K3", &n3);
    table.insert("K4", &n4);
    table.insert("K5", &n5);

    check(table.size() == 5, "All colliding keys should be stored");

    check(table.find("K1") == &n1 && table.find("K2") == &n2 &&
              table.find("K3") == &n3 && table.find("K4") == &n4 &&
              table.find("K5") == &n5,
          "All colliding keys should be found");

    check(table.remove("K3"), "Removing a key from the middle of a chain should work");
    check(table.find("K3") == nullptr, "Middle key should be gone");

    check(table.find("K1") == &n1 && table.find("K2") == &n2 &&
              table.find("K4") == &n4 && table.find("K5") == &n5,
          "Other chained keys should stay reachable");

    check(table.remove("K5"), "Removing the first node of a chain should work");
    check(table.remove("K1"), "Removing the last node of a chain should work");

    check(table.size() == 2, "Size should match after chain removals");
    check(table.find("K2") == &n2 && table.find("K4") == &n4,
          "Remaining chained keys should be found");
}

void testHashTableClearAndZeroSize()
{
    std::cout << "\n===* HashTable CLEAR and Size Tests *===\n";

    HashTable table;

    Node a("A", "1");
    Node b("B", "2");

    table.insert("A", &a);
    table.insert("B", &b);
    table.clear();

    check(table.size() == 0, "Clear should empty the table");
    check(table.find("A") == nullptr && table.find("B") == nullptr,
          "Cleared keys should not be found");

    table.insert("A", &a);

    check(table.find("A") == &a && table.size() == 1,
          "Table should be usable after clear");

    HashTable zeroSized(0);

    zeroSized.insert("A", &a);

    check(zeroSized.find("A") == &a,
          "Table created with size 0 should still work");
}

void testHashTableManyKeys()
{
    std::cout << "\n===* HashTable Many Keys Tests *===\n";

    const int count = 1000;

    HashTable table;
    std::vector<Node *> nodes;

    for (int i = 0; i < count; ++i)
    {
        nodes.push_back(new Node("key" + std::to_string(i), "v"));
        table.insert(nodes.back()->getKey(), nodes.back());
    }

    check(table.size() == static_cast<std::size_t>(count),
          "Table should hold 1000 keys");

    bool allFound = true;

    for (int i = 0; i < count; ++i)
    {
        if (table.find("key" + std::to_string(i)) != nodes[i])
            allFound = false;
    }

    check(allFound, "All 1000 keys should be found");

    for (int i = 0; i < count; i += 2)
    {
        table.remove("key" + std::to_string(i));
    }

    bool correct = table.size() == static_cast<std::size_t>(count / 2);

    for (int i = 0; i < count; ++i)
    {
        const bool found = table.find("key" + std::to_string(i)) != nullptr;

        if (found != (i % 2 == 1))
            correct = false;
    }

    check(correct, "Only the odd keys should remain after removing the even ones");

    for (Node *node : nodes)
    {
        delete node;
    }
}

void testListBasics()
{
    std::cout << "\n===* DoublyLinkedList Basic Tests *===\n";

    DoublyLinkedList list;

    check(list.empty() && list.size() == 0, "New list should be empty");
    check(list.front() == nullptr && list.back() == nullptr,
          "Front and back of an empty list should be nullptr");
    check(list.entries().empty(), "Entries of an empty list should be empty");

    list.pushBack("B", "2");
    list.pushBack("C", "3");
    list.pushFront("A", "1");

    check(list.size() == 3 && !list.empty(), "Size should be 3 after three pushes");
    check(keysOf(list) == "ABC", "Entries should be in list order A, B, C");
    check(list.front()->getKey() == "A", "Front should be A");
    check(list.back()->getKey() == "C", "Back should be C");

    DoublyLinkedList single;

    single.pushBack("X", "1");

    check(single.front() == single.back(),
          "Front and back should be the same node in a one-element list");
}

void testListMoveToFront()
{
    std::cout << "\n===* DoublyLinkedList moveToFront Tests *===\n";

    DoublyLinkedList list;

    Node *a = list.pushBack("A", "1");
    Node *b = list.pushBack("B", "2");
    Node *c = list.pushBack("C", "3");

    list.moveToFront(b);
    check(keysOf(list) == "BAC", "Moving the middle node should put it first");

    list.moveToFront(c);
    check(keysOf(list) == "CBA", "Moving the last node should put it first");
    check(list.back() == a, "Back should update after moving the last node");

    list.moveToFront(c);
    check(keysOf(list) == "CBA", "Moving the first node should change nothing");

    list.moveToFront(nullptr);
    check(keysOf(list) == "CBA" && list.size() == 3,
          "Moving nullptr should change nothing");
}

void testListRemove()
{
    std::cout << "\n===* DoublyLinkedList remove Tests *===\n";

    DoublyLinkedList list;

    Node *a = list.pushBack("A", "1");
    Node *b = list.pushBack("B", "2");
    Node *c = list.pushBack("C", "3");
    Node *d = list.pushBack("D", "4");

    list.remove(b);
    check(keysOf(list) == "ACD" && list.size() == 3,
          "Removing a middle node should work");

    list.remove(a);
    check(keysOf(list) == "CD" && list.front() == c,
          "Removing the first node should update front");

    list.remove(d);
    check(keysOf(list) == "C" && list.back() == c,
          "Removing the last node should update back");

    list.remove(nullptr);
    check(list.size() == 1, "Removing nullptr should change nothing");

    list.remove(c);
    check(list.empty() && list.front() == nullptr && list.back() == nullptr,
          "Removing every node should leave an empty list");

    list.pushBack("Z", "26");
    check(keysOf(list) == "Z", "List should be usable after becoming empty");
}

void testListClear()
{
    std::cout << "\n===* DoublyLinkedList clear Tests *===\n";

    DoublyLinkedList list;

    list.pushBack("A", "1");
    list.pushBack("B", "2");
    list.clear();

    check(list.empty() && list.size() == 0 && list.front() == nullptr,
          "Clear should empty the list");

    list.pushFront("C", "3");

    check(keysOf(list) == "C", "List should be usable after clear");
}

void testRingBuffer()
{
    std::cout << "\n===* RingBuffer Tests *===\n";

    RingBuffer<std::string> buffer(3);

    check(buffer.size() == 0 && buffer.capacity() == 3,
          "New ring buffer should be empty with capacity 3");
    check(buffer.snapshot().empty(), "Snapshot of an empty buffer should be empty");

    buffer.push("a");
    buffer.push("b");

    check(buffer.size() == 2 && joinValues(buffer.snapshot()) == "ab",
          "Snapshot should keep insertion order before the buffer is full");

    buffer.push("c");
    buffer.push("d");

    check(buffer.size() == 3, "Size should not exceed capacity");
    check(joinValues(buffer.snapshot()) == "bcd",
          "Full buffer should overwrite the oldest value");

    for (int i = 0; i < 10; ++i)
    {
        buffer.push(std::to_string(i));
    }

    check(joinValues(buffer.snapshot()) == "789",
          "Snapshot should stay oldest to newest after many wrap-arounds");

    buffer.clear();

    check(buffer.size() == 0 && buffer.snapshot().empty(),
          "Clear should empty the buffer");

    buffer.push("x");

    check(joinValues(buffer.snapshot()) == "x",
          "Buffer should be usable after clear");

    RingBuffer<std::string> one(1);

    one.push("a");
    one.push("b");

    check(one.size() == 1 && joinValues(one.snapshot()) == "b",
          "Buffer of capacity 1 should keep only the newest value");

    RingBuffer<std::string> zero(0);

    zero.push("a");

    check(zero.size() == 0 && zero.snapshot().empty(),
          "Buffer of capacity 0 should stay empty");
}

int main()
{
    std::cout << "================================\n";
    std::cout << "   DATA STRUCTURE AUTOMATED TESTS\n";
    std::cout << "================================\n";

    testHashTableBasics();
    testHashTableCollisions();
    testHashTableClearAndZeroSize();
    testHashTableManyKeys();
    testListBasics();
    testListMoveToFront();
    testListRemove();
    testListClear();
    testRingBuffer();

    std::cout << "\n================================\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';
    std::cout << "================================\n";

    return failed == 0 ? 0 : 1;
}
