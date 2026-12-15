#include "WorkLoad.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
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


bool onlyGets(const std::vector<Request> &requests)
{
    for (const Request &request : requests)
    {
        if (request.type != RequestType::Get)
            return false;
    }

    return true;
}

void testSequentialScanContent()
{
    std::cout << "\n--- Sequential Scan Content Tests ---\n";

    std::vector<Request> requests =
        generateWorkload(WorkloadType::SequentialScan, 5, 20, 1);

    std::set<std::string> keys;

    for (const Request &request : requests)
    {
        keys.insert(request.key);
    }

    check(onlyGets(requests), "Sequential scan should contain only GET requests");

    check(keys.size() == requests.size(),
          "Sequential scan should request every key only once");

    std::vector<Request> small =
        generateWorkload(WorkloadType::SequentialScan, 10, 3, 1);

    check(small.size() > 10,
          "Sequential scan should have more requests than the capacity");
}

void testHotSetContent()
{
    std::cout << "\n--- Repeated Hot Set Content Tests ---\n";

    std::vector<Request> requests =
        generateWorkload(WorkloadType::RepeatedHotSet, 8, 500, 3);

    std::set<std::string> keys;

    for (const Request &request : requests)
    {
        keys.insert(request.key);
    }

    check(requests.size() == 500, "Hot set should have the requested length");
    check(onlyGets(requests), "Hot set should contain only GET requests");

    check(keys.size() > 1 && keys.size() <= 9,
          "Hot set should repeatedly use a small set of keys");

    check(keys.size() < requests.size(),
          "Hot set keys should be requested more than once");
}

void testChangingHotSetContent()
{
    std::cout << "\n--- Changing Hot Set Content Tests ---\n";

    std::vector<Request> requests =
        generateWorkload(WorkloadType::ChangingHotSet, 4, 100, 5);

    std::set<std::string> firstKeys;
    std::set<std::string> secondKeys;

    for (std::size_t i = 0; i < requests.size(); ++i)
    {
        if (i < requests.size() / 2)
            firstKeys.insert(requests[i].key);
        else
            secondKeys.insert(requests[i].key);
    }

    bool disjoint = true;

    for (const std::string &key : firstKeys)
    {
        if (secondKeys.count(key) > 0)
            disjoint = false;
    }

    check(requests.size() == 100, "Changing hot set should have the requested length");
    check(onlyGets(requests), "Changing hot set should contain only GET requests");

    check(disjoint && !firstKeys.empty() && !secondKeys.empty(),
          "The two halves should use two different sets of keys");
}

void testRandomContent()
{
    std::cout << "\n--- Random Workload Content Tests ---\n";

    std::vector<Request> requests =
        generateWorkload(WorkloadType::Random, 4, 500, 9);

    bool hasGet = false;
    bool hasPut = false;
    bool hasRemove = false;
    bool putsHaveValues = true;

    for (const Request &request : requests)
    {
        if (request.type == RequestType::Get)
            hasGet = true;

        if (request.type == RequestType::Remove)
            hasRemove = true;

        if (request.type == RequestType::Put)
        {
            hasPut = true;

            if (request.value.empty())
                putsHaveValues = false;
        }
    }

    check(requests.size() == 500, "Random workload should have the requested length");
    check(hasGet && hasPut && hasRemove,
          "Random workload should contain GET, PUT and REMOVE requests");
    check(putsHaveValues, "Every PUT request should have a value");
}

void testSeedBehavior()
{
    std::cout << "\n--- Seed Tests ---\n";

    std::vector<Request> first =
        generateWorkload(WorkloadType::RepeatedHotSet, 8, 200, 1);

    std::vector<Request> same =
        generateWorkload(WorkloadType::RepeatedHotSet, 8, 200, 1);

    std::vector<Request> other =
        generateWorkload(WorkloadType::RepeatedHotSet, 8, 200, 2);

    check(sameRequests(first, same),
          "The same seed should generate the same hot set workload");

    check(!sameRequests(first, other),
          "A different seed should generate a different workload");

    check(sameRequests(generateWorkload(WorkloadType::ChangingHotSet, 4, 100, 7),
                       generateWorkload(WorkloadType::ChangingHotSet, 4, 100, 7)),
          "The same seed should generate the same changing hot set workload");
}

void writeFile(const std::string &path, const std::string &text)
{
    std::ofstream file(path);
    file << text;
}

void testLoadRequestsFile()
{
    std::cout << "\n--- Load Requests File Tests ---\n";

    const std::string path = "workload_test_requests.tmp";

    std::vector<Request> requests;
    std::string error;

    writeFile(path, "PUT A hello world\n\nGET A\nremove A\nGET B\n");

    bool loaded = loadRequestsFile(path, requests, error);

    check(loaded && requests.size() == 4,
          "A valid file should be loaded and blank lines ignored");

    check(loaded && requests[0].type == RequestType::Put &&
              requests[0].key == "A" && requests[0].value == "hello world",
          "PUT lines should keep the full value");

    check(loaded && requests[1].type == RequestType::Get &&
              requests[2].type == RequestType::Remove &&
              requests[3].key == "B",
          "GET and REMOVE lines should be read in order");

    writeFile(path, "GET A\nFLY B\n");

    requests.clear();
    loaded = loadRequestsFile(path, requests, error);

    check(!loaded && error.find("line 2") != std::string::npos,
          "An invalid line should fail and report its line number");

    writeFile(path, "PUT A\n");

    check(!loadRequestsFile(path, requests, error),
          "A PUT line without a value should fail");

    writeFile(path, "\n\n");

    check(!loadRequestsFile(path, requests, error),
          "A file without requests should fail");

    std::remove(path.c_str());

    check(!loadRequestsFile("workload_missing_file.tmp", requests, error),
          "A missing file should fail");
}

int main()
{
    std::cout << "================================\n";
    std::cout << "     WORKLOAD AUTOMATED TESTS\n";
    std::cout << "================================\n";

    testWorkloadGeneration();
    testWorkloadParsing();
    testSequentialScanContent();
    testHotSetContent();
    testChangingHotSetContent();
    testRandomContent();
    testSeedBehavior();
    testLoadRequestsFile();

    std::cout << "\n================================\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';
    std::cout << "================================\n";

    return failed == 0 ? 0 : 1;
}
