#include "Adaptive.h"

#include <iostream>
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

      Adaptive cache(3, 5, 2);

      check(cache.size() == 0,
            "New adaptive cache should be empty");

      check(cache.capacity() == 3,
            "Capacity should be 3");

      check(cache.policy() == Policy::ADAPTIVE,
            "Policy should be ADAPTIVE");

      check(cache.currentPolicy() == Policy::FIFO,
            "Initial active policy should be FIFO");

      check(cache.windowSize() == 5,
            "Window size should be 5");

      check(cache.evaluateEvery() == 2,
            "Evaluation interval should be 2");
}

void testPutAndGet()
{
      std::cout << "\n--- PUT and GET Tests ---\n";

      Adaptive cache(3, 10, 5);

      cache.put("A", "Apple");
      cache.put("B", "Banana");

      check(cache.size() == 2,
            "PUT should increase cache size");

      auto result = cache.get("A");

      check(result.has_value() && *result == "Apple",
            "GET should return the correct value");

      check(cache.contains("A"),
            "Contains should find existing key");

      check(cache.stats().hits == 1,
            "Successful GET should increase hits");
}

void testMissingKey()
{
      std::cout << "\n--- Missing Key Tests ---\n";

      Adaptive cache(3, 10, 5);

      auto result = cache.get("X");

      check(!result.has_value(),
            "Missing key should return nullopt");

      check(cache.stats().misses == 1,
            "Missing GET should increase misses");
}

void testRemove()
{
      std::cout << "\n--- REMOVE Tests ---\n";

      Adaptive cache(3, 10, 5);

      cache.put("A", "Apple");
      cache.put("B", "Banana");

      check(cache.remove("A"),
            "REMOVE should succeed");

      check(!cache.contains("A"),
            "Removed key should not exist");

      check(cache.size() == 1,
            "REMOVE should decrease size");
}

void testClear()
{
      std::cout << "\n--- CLEAR Tests ---\n";

      Adaptive cache(3, 10, 5);

      cache.put("A", "Apple");
      cache.put("B", "Banana");
      cache.get("A");

      cache.clear();

      check(cache.size() == 0,
            "CLEAR should empty the cache");

      check(cache.stats().hits == 0 &&
                cache.stats().misses == 0,
            "CLEAR should reset statistics");

      check(cache.currentPolicy() == Policy::FIFO,
            "CLEAR should reset active policy to FIFO");

      check(cache.switchCount() == 0,
            "CLEAR should reset switch count");
}

void testPolicySwitching()
{
      std::cout << "\n--- Policy Switching Tests ---\n";

      Adaptive cache(3, 6, 1);

      cache.put("A", "Apple");
      cache.put("B", "Banana");
      cache.put("C", "Cherry");

      cache.get("A");
      cache.get("B");
      cache.get("C");
      cache.get("A");
      cache.get("D");
      cache.get("A");

      check(cache.currentPolicy() == Policy::LRU,
            "Adaptive should switch to LRU when LRU performs better");

      check(cache.switchCount() == 1,
            "Switch counter should increase after policy change");
}

void testEviction()
{
      std::cout << "\n--- Eviction Tests ---\n";

      Adaptive cache(2, 10, 5);

      cache.put("A", "Apple");
      cache.put("B", "Banana");
      cache.put("C", "Cherry");

      check(cache.size() == 2,
            "Cache size should not exceed capacity");

      check(!cache.contains("A"),
            "Oldest FIFO entry should be evicted");

      check(cache.contains("B") && cache.contains("C"),
            "New entries should remain in cache");

      check(cache.stats().evictions == 1,
            "Eviction counter should increase");
}

int main()
{
      std::cout << "================================\n";
      std::cout << "      ADAPTIVE AUTOMATED TESTS\n";
      std::cout << "================================\n";

      testInitialState();
      testPutAndGet();
      testMissingKey();
      testRemove();
      testClear();
      testPolicySwitching();
      testEviction();

      std::cout << "\n================================\n";
      std::cout << "           TEST SUMMARY\n";
      std::cout << "================================\n";

      std::cout << "Passed: " << passedTests << '\n';
      std::cout << "Failed: " << failedTests << '\n';

      if (failedTests == 0)
      {
            std::cout << "\nAll Adaptive tests passed!\n";
            return 0;
      }

      std::cout << "\nSome Adaptive tests failed.\n";
      return 1;
}
