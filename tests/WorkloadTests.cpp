#include "Workload.h"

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

bool sameRequests(const std::vector<Request> &a,
                  const std::vector<Request> &b)
{
    if (a.size() != b.size())
        return false;

    for (std::size_t i = 0; i < a.size(); ++i)
    {
        if (a[i].type != b[i].type ||
            a[i].key != b[i].key ||
            a[i].value != b[i].value)
            return false;
    }

    return true;
}

void testWorkloadGeneration()
{
    std::cout << "\n--- Workload Generation Tests ---\n";

    auto hot = generateWorkload(
        WorkloadType::RepeatedHotSet, 3, 100, 42);

    auto scan = generateWorkload(
        WorkloadType::SequentialScan, 3, 100, 42);

    auto changing = generateWorkload(
        WorkloadType::ChangingHotSet, 3, 100, 42);

    auto random = generateWorkload(
        WorkloadType::Random, 3, 100, 42);

    check(!hot.empty(), "Hot set workload should not be empty");
    check(!scan.empty(), "Sequential scan should not be empty");
    check(!changing.empty(), "Changing hot set should not be empty");
    check(!random.empty(), "Random workload should not be empty");

    check(scan.size() >= 100,
          "Sequential scan should generate at least requested length");

    auto randomAgain = generateWorkload(
        WorkloadType::Random, 3, 100, 42);

    check(sameRequests(random, randomAgain),
          "Same seed should generate identical random workload");
}

void testWorkloadParsing()
{
    std::cout << "\n--- Workload Parsing Tests ---\n";

    check(parseWorkload("hot").has_value(),
          "Should recognize hot workload");

    check(parseWorkload("scan").has_value(),
          "Should recognize scan workload");

    check(parseWorkload("changing").has_value(),
          "Should recognize changing workload");

    check(parseWorkload("random").has_value(),
          "Should recognize random workload");

    check(!parseWorkload("unknown").has_value(),
          "Should reject unknown workload");
}

int main()
{
    std::cout << "================================\n";
    std::cout << "     WORKLOAD AUTOMATED TESTS\n";
    std::cout << "================================\n";

    testWorkloadGeneration();
    testWorkloadParsing();

    std::cout << "\n================================\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';
    std::cout << "================================\n";

    return failed == 0 ? 0 : 1;
}
