#include "CacheBase.h"
#include "FIFO.h"
#include "LRU.h"
#include "Adaptive.h"
#include "WorkLoad.h"

#include <iostream>
#include <sstream>
#include <memory>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <limits>

using namespace std;

// Convert command to uppercase
string toUpper(string text)
{
    transform(text.begin(), text.end(), text.begin(),
              [](unsigned char c)
              {
                  return static_cast<char>(toupper(c));
              });

    return text;
}

// Remove spaces from the beginning and end
string trim(const string &text)
{
    const size_t first = text.find_first_not_of(" \t\r\n");

    if (first == string::npos)
        return "";

    const size_t last = text.find_last_not_of(" \t\r\n");

    return text.substr(first, last - first + 1);
}

// Read a non-negative size value
bool parseSize(const string &text, size_t &result)
{
    if (text.empty() || text[0] == '-')
        return false;

    try
    {
        size_t position = 0;
        unsigned long long value = stoull(text, &position);

        if (position != text.size() ||
            value > numeric_limits<size_t>::max())
        {
            return false;
        }

        result = static_cast<size_t>(value);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

// Read an unsigned seed
bool parseSeed(const string &text, unsigned &result)
{
    size_t value;

    if (!parseSize(text, value) ||
        value > numeric_limits<unsigned>::max())
    {
        return false;
    }

    result = static_cast<unsigned>(value);
    return true;
}

// Display available commands
void printHelp()
{
    cout << "\n========== CACHE ENGINE ==========\n";

    cout << "CREATE <capacity> <FIFO|LRU|ADAPTIVE>\n";
    cout << "PUT <key> <value>\n";
    cout << "GET <key>\n";
    cout << "REMOVE <key>\n";

    cout << "DISPLAY\n";
    cout << "STATS\n";
    cout << "MODE\n";
    cout << "CLEAR\n";

    cout << "SEED <hot|scan|changing|random> <length> <seed>\n";
    cout << "REPLAY <filename>\n";
    cout << "COMPARE <hot|scan|changing|random> <length> <seed>\n";

    cout << "HELP\n";
    cout << "EXIT\n";

    cout << "==================================\n";
}

// Display cache statistics
void printStats(const Stats &s)
{
    cout << "Hits: " << s.hits << '\n';
    cout << "Misses: " << s.misses << '\n';
    cout << "Evictions: " << s.evictions << '\n';
    cout << "Total Gets: " << s.gets() << '\n';

    cout << fixed << setprecision(2);
    cout << "Hit Rate: " << s.hitRate() << "%\n";
}

// Execute a list of requests on a cache
void executeRequests(ICache &cache,
                     const vector<Request> &requests)
{
    for (const Request &request : requests)
    {
        switch (request.type)
        {
        case RequestType::Get:
            cache.get(request.key);
            break;

        case RequestType::Put:
            cache.put(request.key, request.value);
            break;

        case RequestType::Remove:
            cache.remove(request.key);
            break;
        }
    }
}

// Prepare a cache with up to capacity distinct keys.
// This preparation is not included in the statistics.
void warmUpCache(ICache &cache,
                 const vector<Request> &requests)
{
    vector<string> loadedKeys;

    for (const Request &request : requests)
    {
        if (loadedKeys.size() >= cache.capacity())
            break;

        bool alreadyExists =
            find(loadedKeys.begin(),
                 loadedKeys.end(),
                 request.key) != loadedKeys.end();

        if (!alreadyExists)
        {
            string value = request.key;

            if (request.type == RequestType::Put)
                value = request.value;

            cache.put(request.key, value);
            loadedKeys.push_back(request.key);
        }
    }

    // Exclude warm-up operations from the comparison statistics.
    cache.setStats(Stats{});
}

// Display results of one cache
void printComparisonResult(const string &name,
                           const ICache &cache)
{
    cout << "\n---------- " << name << " ----------\n";

    printStats(cache.stats());

    if (cache.policy() == Policy::ADAPTIVE)
    {
        const Adaptive *adaptive =
            dynamic_cast<const Adaptive *>(&cache);

        if (adaptive != nullptr)
        {
            cout << "Final Active Policy: "
                 << policyName(adaptive->currentPolicy()) << '\n';

            cout << "Policy Switches: "
                 << adaptive->switchCount() << '\n';
        }
    }
}

// Compare FIFO, LRU and Adaptive
void comparePolicies(size_t capacity,
                     const vector<Request> &requests)
{
    FIFO fifo(capacity);
    LRU lru(capacity);
    Adaptive adaptive(capacity);

    // Give all caches the same initial contents.
    warmUpCache(fifo, requests);
    warmUpCache(lru, requests);
    warmUpCache(adaptive, requests);

    // Execute exactly the same requests.
    executeRequests(fifo, requests);
    executeRequests(lru, requests);
    executeRequests(adaptive, requests);

    cout << "\n========== COMPARISON RESULTS ==========\n";

    printComparisonResult("FIFO", fifo);
    printComparisonResult("LRU", lru);
    printComparisonResult("ADAPTIVE", adaptive);

    cout << "\n========================================\n";
}

// Display current cache contents
void displayCache(const ICache &cache)
{
    Entries items = cache.entries();

    cout << "\n========== CACHE CONTENTS ==========\n";

    if (items.empty())
    {
        cout << "Cache is empty.\n";
    }
    else
    {
        for (const auto &item : items)
        {
            cout << item.first << " : "
                 << item.second << '\n';
        }
    }

    cout << "====================================\n";
}

// Display current cache mode
void displayMode(const ICache &cache)
{
    cout << "\n========== CACHE MODE ==========\n";

    if (cache.policy() == Policy::ADAPTIVE)
    {
        const Adaptive *adaptive =
            dynamic_cast<const Adaptive *>(&cache);

        cout << "Cache Type: ADAPTIVE\n";

        if (adaptive != nullptr)
        {
            cout << "Active Policy: "
                 << policyName(adaptive->currentPolicy()) << '\n';

            cout << "Policy Switches: "
                 << adaptive->switchCount() << '\n';

            cout << "Window Size: "
                 << adaptive->windowSize() << '\n';

            cout << "Evaluation Interval: "
                 << adaptive->evaluateEvery() << '\n';
        }
    }
    else
    {
        cout << "Cache Type: "
             << policyName(cache.policy()) << '\n';
    }

    cout << "================================\n";
}

int main()
{
    unique_ptr<ICache> cache;

    string line;

    cout << "Welcome to Adaptive Cache Engine!\n";

    printHelp();

    while (true)
    {
        cout << "\nCache> ";

        if (!getline(cin, line))
            break;

        stringstream ss(line);

        string command;
        ss >> command;

        command = toUpper(command);

        if (command.empty())
            continue;

        // EXIT
        if (command == "EXIT")
        {
            cout << "Exiting Cache Engine...\n";
            break;
        }

        // HELP
        else if (command == "HELP")
        {
            printHelp();
        }

        // CREATE
        else if (command == "CREATE")
        {
            string capacityText;
            string selectedPolicy;

            size_t capacity;

            if (!(ss >> capacityText >> selectedPolicy) ||
                !parseSize(capacityText, capacity))
            {
                cout << "Usage: CREATE <capacity> <FIFO|LRU|ADAPTIVE>\n";
                continue;
            }

            selectedPolicy = toUpper(selectedPolicy);

            if (selectedPolicy == "FIFO")
            {
                cache = make_unique<FIFO>(capacity);
            }
            else if (selectedPolicy == "LRU")
            {
                cache = make_unique<LRU>(capacity);
            }
            else if (selectedPolicy == "ADAPTIVE")
            {
                cache = make_unique<Adaptive>(capacity);
            }
            else
            {
                cout << "Unknown policy!\n";
                continue;
            }

            cout << "Cache created successfully!\n";
            cout << "Capacity: " << capacity << '\n';
            cout << "Policy: " << selectedPolicy << '\n';
        }

        // All remaining commands require an existing cache.
        else if (!cache)
        {
            cout << "Please create a cache first using CREATE.\n";
        }

        // PUT
        else if (command == "PUT")
        {
            string key;
            string value;

            if (!(ss >> key))
            {
                cout << "Usage: PUT <key> <value>\n";
                continue;
            }

            getline(ss, value);
            value = trim(value);

            if (value.empty())
            {
                cout << "Please provide a value.\n";
                continue;
            }

            auto evicted = cache->put(key, value);

            cout << "PUT successful.\n";

            if (evicted.has_value())
            {
                cout << "Evicted value: "
                     << *evicted << '\n';
            }
        }

        // GET
        else if (command == "GET")
        {
            string key;

            if (!(ss >> key))
            {
                cout << "Usage: GET <key>\n";
                continue;
            }

            auto result = cache->get(key);

            if (result.has_value())
            {
                cout << "Value: " << *result << '\n';
            }
            else
            {
                cout << "Key not found!\n";
            }
        }

        // REMOVE
        else if (command == "REMOVE")
        {
            string key;

            if (!(ss >> key))
            {
                cout << "Usage: REMOVE <key>\n";
                continue;
            }

            if (cache->remove(key))
            {
                cout << "Key removed successfully.\n";
            }
            else
            {
                cout << "Key not found!\n";
            }
        }

        // CLEAR
        else if (command == "CLEAR")
        {
            cache->clear();

            cout << "Cache cleared successfully.\n";
        }

        // DISPLAY
        else if (command == "DISPLAY")
        {
            displayCache(*cache);
        }

        // MODE
        else if (command == "MODE")
        {
            displayMode(*cache);
        }

        // STATS
        else if (command == "STATS")
        {
            cout << "\n========== CACHE STATS ==========\n";

            printStats(cache->stats());

            cout << "=================================\n";
        }

        // SEED
        else if (command == "SEED")
        {
            string workloadText;
            string lengthText;
            string seedText;

            size_t length;
            unsigned seed;

            if (!(ss >> workloadText >> lengthText >> seedText) ||
                !parseSize(lengthText, length) ||
                !parseSeed(seedText, seed))
            {
                cout << "Usage: SEED <hot|scan|changing|random> <length> <seed>\n";
                continue;
            }

            auto workloadType = parseWorkload(workloadText);

            if (!workloadType.has_value())
            {
                cout << "Unknown workload type!\n";
                continue;
            }

            vector<Request> requests =
                generateWorkload(*workloadType,
                                 cache->capacity(),
                                 length,
                                 seed);

            executeRequests(*cache, requests);

            cout << "\nWorkload executed successfully!\n";
            cout << "Workload: "
                 << workloadName(*workloadType) << '\n';

            cout << "Generated Requests: "
                 << requests.size() << '\n';

            cout << "Seed: " << seed << '\n';

            cout << "\nUpdated Statistics:\n";
            printStats(cache->stats());
        }

        // REPLAY
        else if (command == "REPLAY")
        {
            string path;
            getline(ss, path);

            path = trim(path);

            // Allow a filename surrounded by quotation marks.
            if (path.size() >= 2 &&
                path.front() == '"' &&
                path.back() == '"')
            {
                path = path.substr(1, path.size() - 2);
            }

            if (path.empty())
            {
                cout << "Usage: REPLAY <filename>\n";
                continue;
            }

            vector<Request> requests;
            string error;

            if (!loadRequestsFile(path, requests, error))
            {
                cout << "Could not load requests: "
                     << error << '\n';
                continue;
            }

            executeRequests(*cache, requests);

            cout << "\nReplay completed successfully!\n";
            cout << "Executed Requests: "
                 << requests.size() << '\n';

            cout << "\nUpdated Statistics:\n";
            printStats(cache->stats());
        }

        // COMPARE
        else if (command == "COMPARE")
        {
            string workloadText;
            string lengthText;
            string seedText;

            size_t length;
            unsigned seed;

            if (!(ss >> workloadText >> lengthText >> seedText) ||
                !parseSize(lengthText, length) ||
                !parseSeed(seedText, seed))
            {
                cout << "Usage: COMPARE <hot|scan|changing|random> <length> <seed>\n";
                continue;
            }

            auto workloadType = parseWorkload(workloadText);

            if (!workloadType.has_value())
            {
                cout << "Unknown workload type!\n";
                continue;
            }

            vector<Request> requests =
                generateWorkload(*workloadType,
                                 cache->capacity(),
                                 length,
                                 seed);

            cout << "\nStarting policy comparison...\n";

            cout << "Workload: "
                 << workloadName(*workloadType) << '\n';

            cout << "Requests: "
                 << requests.size() << '\n';

            cout << "Capacity: "
                 << cache->capacity() << '\n';

            cout << "Seed: " << seed << '\n';

            comparePolicies(cache->capacity(), requests);
        }

        // Unknown command
        else
        {
            cout << "Unknown command. Type HELP to see commands.\n";
        }
    }

    return 0;
}