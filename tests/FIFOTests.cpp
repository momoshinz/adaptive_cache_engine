#include "FIFO.h"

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

    FIFO cache(3);

    check(cache.size() == 0,
          "New cache should be empty");

    check(cache.capacity() == 3,
          "Cache capacity should be 3");

    check(cache.policy() == Policy::FIFO,
          "Policy should be FIFO");

    check(cache.entries().empty(),
          "New cache should have no entries");
}

void testPutAndGet()
{
    std::cout << "\n--- PUT and GET Tests ---\n";

    FIFO cache(3);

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

    FIFO cache(3);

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
              currentEntries[1].first == "B" &&
              currentEntries[2].first == "C",
          "Updating should not change FIFO order");
}

void testFIFOEviction()
{
    std::cout << "\n--- FIFO Eviction Tests ---\n";

    FIFO cache(3);

    cache.put("A", "Apple");
    cache.put("B", "Banana");
    cache.put("C", "Cherry");

    // Reading A must not change its position in FIFO.
    cache.get("A");

    // The oldest inserted entry, A, should be evicted.
    std::optional<std::string> evicted =
        cache.put("D", "Date");

    check(evicted.has_value() && *evicted == "Apple",
          "FIFO should evict the oldest inserted value");

    check(!cache.contains("A"),
          "Oldest key should no longer exist");

    check(cache.contains("B") &&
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

    FIFO cache(3);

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

    FIFO cache(3);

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

    FIFO cache(0);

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

    FIFO cache(2);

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


void testFIFOExtraEviction()
{
    std::cout << "\n--- FIFO Extra Eviction Tests ---\n";

    FIFO cache(3);

    check(!cache.put("A", "Apple").has_value() &&
              !cache.put("B", "Banana").has_value() &&
              !cache.put("C", "Cherry").has_value(),
          "PUT should not evict while the cache has free space");

    std::optional<std::string> first = cache.put("D", "Date");
    std::optional<std::string> second = cache.put("E", "Elder");

    check(first.has_value() && *first == "Apple" &&
              second.has_value() && *second == "Banana",
          "Evictions should follow insertion order");

    Entries currentEntries = cache.entries();

    check(currentEntries.size() == 3 &&
              currentEntries[0].first == "C" &&
              currentEntries[1].first == "D" &&
              currentEntries[2].first == "E",
          "Entries should be listed from oldest to newest");

    check(cache.stats().evictions == 2,
          "Eviction counter should count both evictions");
}

void testFIFOUpdateKeepsVictim()
{
    std::cout << "\n--- FIFO Update and Victim Tests ---\n";

    FIFO cache(2);

    cache.put("A", "Apple");
    cache.put("B", "Banana");
    cache.put("A", "Avocado");

    std::optional<std::string> evicted = cache.put("C", "Cherry");

    check(evicted.has_value() && *evicted == "Avocado",
          "Updating a key should not make it newer in FIFO");

    check(!cache.contains("A") && cache.contains("B") && cache.contains("C"),
          "The updated key should still be the first one evicted");
}

void testFIFOReinsertAfterRemove()
{
    std::cout << "\n--- FIFO Remove and Reinsert Tests ---\n";

    FIFO cache(3);

    cache.put("A", "Apple");
    cache.put("B", "Banana");
    cache.put("C", "Cherry");

    cache.remove("A");
    cache.put("A", "Apple");

    Entries currentEntries = cache.entries();

    check(currentEntries.size() == 3 &&
              currentEntries[0].first == "B" &&
              currentEntries[1].first == "C" &&
              currentEntries[2].first == "A",
          "A reinserted key should become the newest entry");

    std::optional<std::string> evicted = cache.put("D", "Date");

    check(evicted.has_value() && *evicted == "Banana",
          "The next eviction should remove the oldest remaining key");
}

void testFIFOCapacityOne()
{
    std::cout << "\n--- FIFO Capacity One Tests ---\n";

    FIFO cache(1);

    cache.put("A", "Apple");

    std::optional<std::string> evicted = cache.put("B", "Banana");

    check(evicted.has_value() && *evicted == "Apple",
          "A cache of capacity 1 should evict its only entry");

    check(!cache.contains("A") && cache.contains("B") && cache.size() == 1,
          "Only the newest key should remain");

    check(!cache.get("A").has_value() && cache.get("B").has_value(),
          "GET should miss the evicted key and hit the new one");
}

void testFIFOMissDoesNotChangeCache()
{
    std::cout << "\n--- FIFO Miss Tests ---\n";

    FIFO cache(2);

    cache.put("A", "Apple");
    cache.put("B", "Banana");

    cache.get("X");
    cache.remove("X");

    Entries currentEntries = cache.entries();

    check(cache.size() == 2 &&
              currentEntries[0].first == "A" &&
              currentEntries[1].first == "B",
          "A missing key should leave the cache unchanged");

    check(cache.stats().misses == 1 && cache.stats().evictions == 0,
          "A miss should only count as a miss");
}

int main()
{
    std::cout << "================================\n";
    std::cout << "       FIFO AUTOMATED TESTS\n";
    std::cout << "================================\n";

    testInitialState();
    testPutAndGet();
    testUpdateExistingKey();
    testFIFOEviction();
    testRemove();
    testClear();
    testZeroCapacity();
    testStatistics();
    testFIFOExtraEviction();
    testFIFOUpdateKeepsVictim();
    testFIFOReinsertAfterRemove();
    testFIFOCapacityOne();
    testFIFOMissDoesNotChangeCache();

    std::cout << "\n================================\n";
    std::cout << "           TEST SUMMARY\n";
    std::cout << "================================\n";

    std::cout << "Passed: " << passedTests << '\n';
    std::cout << "Failed: " << failedTests << '\n';

    if (failedTests == 0)
    {
        std::cout << "\nAll FIFO tests passed!\n";
        return 0;
    }

    std::cout << "\nSome FIFO tests failed.\n";
    return 1;
}
