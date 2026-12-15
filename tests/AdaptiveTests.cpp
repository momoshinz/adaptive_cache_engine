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


void access(Adaptive &cache, const std::string &key)
{
      if (!cache.get(key).has_value())
      {
            cache.put(key, key);
      }
}

void accessAll(Adaptive &cache, const std::string &keys)
{
      for (char key : keys)
      {
            access(cache, std::string(1, key));
      }
}

void testDefaultParameters()
{
      std::cout << "\n--- Adaptive Parameter Tests ---\n";

      Adaptive defaults(8);

      check(defaults.windowSize() == 100,
            "Default window size should be 100");

      check(defaults.evaluateEvery() == 25,
            "Default evaluation interval should be 25");

      Adaptive custom(8, 30, 10);

      check(custom.windowSize() == 30 && custom.evaluateEvery() == 10,
            "Custom window size and interval should be kept");

      Adaptive minimum(3, 0, 0);

      check(minimum.windowSize() == 1 && minimum.evaluateEvery() == 1,
            "Window size and interval should never be below 1");
}

void testNoEvaluationBeforeWindowIsFull()
{
      std::cout << "\n--- Adaptive Evaluation Timing Tests ---\n";

      Adaptive cache(2, 6, 2);

      accessAll(cache, "ABACA");

      check(cache.currentPolicy() == Policy::FIFO && cache.switchCount() == 0,
            "No evaluation should happen before W GET requests");

      accessAll(cache, "D");

      check(cache.currentPolicy() == Policy::LRU && cache.switchCount() == 1,
            "The first evaluation should happen after exactly W GET requests");
}

void testTieKeepsCurrentPolicy()
{
      std::cout << "\n--- Adaptive Tie Tests ---\n";

      Adaptive cache(3, 4, 2);

      accessAll(cache, "ABCD");

      check(cache.currentPolicy() == Policy::FIFO && cache.switchCount() == 0,
            "Equal results should keep the current policy");
}

void testFifoBetterKeepsFifo()
{
      std::cout << "\n--- Adaptive FIFO Better Tests ---\n";

      Adaptive cache(3, 6, 6);

      accessAll(cache, "ABACDB");

      check(cache.currentPolicy() == Policy::FIFO && cache.switchCount() == 0,
            "Adaptive should stay FIFO when FIFO has more hits");
}

void testSwitchBackToFifo()
{
      std::cout << "\n--- Adaptive Switch Back Tests ---\n";

      Adaptive cache(2, 6, 6);

      accessAll(cache, "ABACAD");

      check(cache.currentPolicy() == Policy::LRU,
            "First window should switch Adaptive to LRU");

      accessAll(cache, "AABACB");

      check(cache.currentPolicy() == Policy::FIFO,
            "Second window should switch Adaptive back to FIFO");

      check(cache.switchCount() == 2,
            "Switch counter should count both switches");
}

void testSwitchKeepsContentsAndStats()
{
      std::cout << "\n--- Adaptive Switch Contents Tests ---\n";

      Adaptive cache(2, 6, 6);

      accessAll(cache, "ABACA");

      check(cache.contains("C") && cache.contains("A") && cache.size() == 2,
            "Before the switch the cache should hold C and A");

      Stats before = cache.stats();

      cache.get("D");

      check(cache.currentPolicy() == Policy::LRU,
            "The sixth GET should trigger the switch to LRU");

      check(cache.contains("C") && cache.contains("A") && cache.size() == 2,
            "Entries should be kept after the switch");

      check(cache.stats().hits == before.hits &&
                  cache.stats().misses == before.misses + 1 &&
                  cache.stats().evictions == before.evictions,
            "Statistics should continue after the switch and not be reset");

      cache.put("D", "D");

      check(!cache.contains("C") && cache.contains("A") && cache.contains("D"),
            "After the switch the oldest entry should be the next victim");
}

void testPutAndRemoveAreNotRecorded()
{
      std::cout << "\n--- Adaptive Window Content Tests ---\n";

      Adaptive cache(2, 6, 6);

      for (const std::string key : {"A", "B", "A", "C", "A"})
      {
            cache.get(key);

            cache.put("X1", "1");
            cache.put("X2", "2");
            cache.remove("X1");
      }

      check(cache.switchCount() == 0 && cache.stats().gets() == 5,
            "PUT and REMOVE should not count as GET requests");

      cache.get("D");

      check(cache.stats().gets() == 6 && cache.currentPolicy() == Policy::LRU,
            "The window should contain only the six GET keys");
}

void testShadowStatsAreSeparate()
{
      std::cout << "\n--- Adaptive Shadow Cache Tests ---\n";

      Adaptive cache(2, 12, 4);

      accessAll(cache, "ABACADAEAFAG");

      check(cache.stats().gets() == 12,
            "Only real GET requests should appear in the statistics");

      check(cache.stats().hits + cache.stats().misses == 12,
            "Shadow cache results should not change hits or misses");

      check(cache.size() <= 2,
            "Shadow caches should not add entries to the main cache");
}

void testShadowsResetBetweenEvaluations()
{
      std::cout << "\n--- Adaptive Shadow Reset Tests ---\n";

      Adaptive cache(2, 6, 6);

      accessAll(cache, "AABACB");

      check(cache.currentPolicy() == Policy::FIFO && cache.switchCount() == 0,
            "First window should keep FIFO because FIFO has more hits");

      accessAll(cache, "ABACAD");

      check(cache.currentPolicy() == Policy::LRU && cache.switchCount() == 1,
            "Shadow caches should start empty in every evaluation");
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
      testDefaultParameters();
      testNoEvaluationBeforeWindowIsFull();
      testTieKeepsCurrentPolicy();
      testFifoBetterKeepsFifo();
      testSwitchBackToFifo();
      testSwitchKeepsContentsAndStats();
      testPutAndRemoveAreNotRecorded();
      testShadowStatsAreSeparate();
      testShadowsResetBetweenEvaluations();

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
