#include "LRU.h"
#include <iostream>
#include <optional>
#include <string>

int passedTests = 0;
int failedTests = 0;

void check(bool condition, const std::string &testName)
{
    if (condition)
    {
        std::cout << "[PASS] " << testName << '\n';
        ++passedTests;
    }
    else
    {
        std::cout << "[FAIL] " << testName << '\n';
        ++failedTests;
    }
}

void testInitialState()
{
    std::cout << "\n--- Initial State Tests ---\n";

    LRU cache(3);

    check(cache.size() == 0,
          "New cache should be empty");

    check(cache.capacity() == 3,
          "Cache capacity should be 3");

    check(cache.policy() == Policy::LRU,
          "Policy should be LRU");

    check(cache.entries().empty(),
          "New cache should have no entries");
}

void testPutAndGet()
{
    std::cout << "\n--- PUT and GET Tests ---\n";

    LRU cache(3);

    cache.put("A", "Apple");
    cache.put("B", "Banana");

    check(cache.size() == 2,
          "PUT should increase cache size");

    std::optional<std::string> result = cache.get("A");

    check(result.has_value() && *result == "Apple",
          "GET should return the correct value");

    check(cache.contains("A"),
          "Contains should find an existing key");

    check(!cache.contains("X"),
          "Contains should reject a missing key");

    check(cache.stats().hits == 1,
          "Successful GET should increase hits");

    std::optional<std::string> missing = cache.get("X");

    check(!missing.has_value(),
          "GET should return nullopt for a missing key");

    check(cache.stats().misses == 1,
          "Failed GET should increase misses");
}

void testUpdateExistingKey()
{
    std::cout << "\n--- Update Existing Key Tests ---\n";

    LRU cache(3);

    cache.put("A", "Apple");
    cache.put("B", "Banana");
    cache.put("C", "Cherry");

    std::optional<std::string> evicted =
        cache.put("A", "Avocado");

    check(!evicted.has_value(),
          "Updating an existing key should not evict");

    check(cache.size() == 3,
          "Updating should not change cache size");

    std::optional<std::string> result = cache.get("A");

    check(result.has_value() && *result == "Avocado",
          "Updated value should be stored");

    Entries currentEntries = cache.entries();

    check(currentEntries.size() == 3 &&
              currentEntries[0].first == "A" &&
              currentEntries[1].first == "C" &&
              currentEntries[2].first == "B",
          "Updating should move the key to the MRU position");
}

void testLRUGetOrder()
{
    std::cout << "\n--- LRU GET Order Tests ---\n";

    LRU cache(3);

    cache.put("A", "Apple");
    cache.put("B", "Banana");
    cache.put("C", "Cherry");
    cache.get("A");

    Entries currentEntries = cache.entries();

    check(currentEntries.size() == 3 &&
              currentEntries[0].first == "A" &&
              currentEntries[1].first == "C" &&
              currentEntries[2].first == "B",
          "Successful GET should move key to MRU position");

    cache.get("X");

    currentEntries = cache.entries();

    check(currentEntries.size() == 3 &&
              currentEntries[0].first == "A" &&
              currentEntries[1].first == "C" &&
              currentEntries[2].first == "B",
          "Failed GET should not change LRU order");
}

void testLRUEviction()
{
    std::cout << "\n--- LRU Eviction Tests ---\n";

    LRU cache(3);

    cache.put("A", "Apple");
    cache.put("B", "Banana");
    cache.put("C", "Cherry");

    cache.get("A");

    std::optional<std::string> evicted =
        cache.put("D", "Date");

    check(evicted.has_value() && *evicted == "Banana",
          "LRU should evict the least recently used value");

    check(!cache.contains("B"),
          "Least recently used key should be removed");

    check(cache.contains("A") &&
              cache.contains("C") &&
              cache.contains("D"),
          "Other entries should remain in cache");

    check(cache.size() == 3,
          "Cache size should remain equal to capacity");

    check(cache.stats().evictions == 1,
          "Eviction counter should increase");
}

void testRemove()
{
    std::cout << "\n--- REMOVE Tests ---\n";

    LRU cache(3);

    cache.put("A", "Apple");
    cache.put("B", "Banana");

    check(cache.remove("A"),
          "REMOVE should succeed for an existing key");

    check(!cache.contains("A"),
          "Removed key should not exist");

    check(cache.size() == 1,
          "REMOVE should decrease cache size");

    check(!cache.remove("X"),
          "REMOVE should fail for a missing key");
}

void testClear()
{
    std::cout << "\n--- CLEAR Tests ---\n";

    LRU cache(3);

    cache.put("A", "Apple");
    cache.put("B", "Banana");

    cache.get("A");
    cache.get("X");

    cache.clear();

    check(cache.size() == 0,
          "CLEAR should remove all entries");

    check(cache.entries().empty(),
          "Entries should be empty after CLEAR");

    check(cache.stats().hits == 0 &&
              cache.stats().misses == 0 &&
              cache.stats().evictions == 0,
          "CLEAR should reset all statistics");
}

void testZeroCapacity()
{
    std::cout << "\n--- Zero Capacity Tests ---\n";

    LRU cache(0);

    std::optional<std::string> result =
        cache.put("A", "Apple");

    check(!result.has_value(),
          "Zero-capacity cache should not evict anything");

    check(cache.size() == 0,
          "Zero-capacity cache should remain empty");

    check(!cache.contains("A"),
          "Zero-capacity cache should not store entries");

    check(cache.capacity() == 0,
          "Capacity should remain zero");
}

void testStatistics()
{
    std::cout << "\n--- Statistics Tests ---\n";

    LRU cache(2);

    cache.put("A", "Apple");
    cache.put("B", "Banana");

    cache.get("A");
    cache.get("X");
    cache.get("B");

    const Stats &stats = cache.stats();

    check(stats.hits == 2,
          "Statistics should report two hits");

    check(stats.misses == 1,
          "Statistics should report one miss");

    check(stats.gets() == 3,
          "GET count should equal hits plus misses");

    check(stats.hitRate() > 66.6 &&
              stats.hitRate() < 66.7,
          "Hit rate should be approximately 66.67 percent");
}


void testLRUFailedGetKeepsOrder()
{
    std::cout << "\n--- LRU Miss Tests ---\n";

    LRU cache(2);

    cache.put("A", "Apple");
    cache.put("B", "Banana");

    cache.get("X");

    std::optional<std::string> evicted = cache.put("C", "Cherry");

    check(evicted.has_value() && *evicted == "Apple",
          "A failed GET should not change the usage order");

    check(cache.stats().misses == 1 && cache.stats().evictions == 1,
          "A miss and an eviction should be counted");
}

void testLRUUsageChain()
{
    std::cout << "\n--- LRU Usage Order Tests ---\n";

    LRU cache(3);

    cache.put("A", "Apple");
    cache.put("B", "Banana");
    cache.put("C", "Cherry");

    cache.get("A");
    cache.get("B");

    Entries currentEntries = cache.entries();

    check(currentEntries.size() == 3 &&
              currentEntries[0].first == "B" &&
              currentEntries[1].first == "A" &&
              currentEntries[2].first == "C",
          "Entries should be listed from most to least recently used");

    std::optional<std::string> evicted = cache.put("D", "Date");

    check(evicted.has_value() && *evicted == "Cherry",
          "The least recently used key should be evicted");

    cache.get("A");
    evicted = cache.put("E", "Elder");

    check(evicted.has_value() && *evicted == "Banana",
          "Eviction should follow the updated usage order");
}

void testLRUUpdateChangesVictim()
{
    std::cout << "\n--- LRU Update and Victim Tests ---\n";

    LRU cache(2);

    cache.put("A", "Apple");
    cache.put("B", "Banana");
    cache.put("A", "Avocado");

    std::optional<std::string> evicted = cache.put("C", "Cherry");

    check(evicted.has_value() && *evicted == "Banana",
          "Updating a key should protect it from eviction");

    check(cache.contains("A") && cache.contains("C") && !cache.contains("B"),
          "The updated key should remain in the cache");
}

void testLRURemoveThenFill()
{
    std::cout << "\n--- LRU Remove Tests ---\n";

    LRU cache(2);

    cache.put("A", "Apple");
    cache.put("B", "Banana");

    cache.remove("A");

    check(!cache.put("C", "Cherry").has_value(),
          "PUT after REMOVE should not evict because there is free space");

    check(cache.size() == 2 && cache.contains("B") && cache.contains("C"),
          "Cache should hold the remaining and the new key");
}

void testLRUCapacityOne()
{
    std::cout << "\n--- LRU Capacity One Tests ---\n";

    LRU cache(1);

    cache.put("A", "Apple");

    std::optional<std::string> evicted = cache.put("B", "Banana");

    check(evicted.has_value() && *evicted == "Apple",
          "A cache of capacity 1 should evict its only entry");

    check(!cache.get("A").has_value() && cache.get("B").has_value() &&
              cache.size() == 1,
          "Only the newest key should remain");
}

int main()
{
    std::cout << "================================\n";
    std::cout << "        LRU AUTOMATED TESTS\n";
    std::cout << "================================\n";

    testInitialState();
    testPutAndGet();
    testUpdateExistingKey();
    testLRUGetOrder();
    testLRUEviction();
    testRemove();
    testClear();
    testZeroCapacity();
    testStatistics();
    testLRUFailedGetKeepsOrder();
    testLRUUsageChain();
    testLRUUpdateChangesVictim();
    testLRURemoveThenFill();
    testLRUCapacityOne();

    std::cout << "\n================================\n";
    std::cout << "           TEST SUMMARY\n";
    std::cout << "================================\n";

    std::cout << "Passed: " << passedTests << '\n';
    std::cout << "Failed: " << failedTests << '\n';

    if (failedTests == 0)
    {
        std::cout << "\nAll LRU tests passed!\n";
        return 0;
    }

    std::cout << "\nSome LRU tests failed.\n";
    return 1;
}