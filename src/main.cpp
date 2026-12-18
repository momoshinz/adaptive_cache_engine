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

const size_t DEFAULT_LENGTH = 1000;

string toUpper(string text)
{
    transform(text.begin(), text.end(), text.begin(), [](unsigned char c)
              { return static_cast<char>(toupper(c)); });

    return text;
}

string trim(const string &text)
{
    const size_t first = text.find_first_not_of(" \t\r\n");

    if (first == string::npos)
        return "";

    const size_t last = text.find_last_not_of(" \t\r\n");

    return text.substr(first, last - first + 1);
}

bool parseSize(const string &text, size_t &result)
{
    if (text.empty() || text[0] == '-')
        return false;

    try
    {
        size_t position = 0;
        unsigned long long value = stoull(text, &position);

        if (position != text.size() || value > numeric_limits<size_t>::max())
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

bool parseSeed(const string &text, unsigned &result)
{
    size_t value;

    if (!parseSize(text, value) || value > numeric_limits<unsigned>::max())
    {
        return false;
    }

    result = static_cast<unsigned>(value);
    return true;
}

void printHelp()
{
    cout << "\n==========<** CACHE ENGINE GUIDE **>==========\n";

    cout << "~CREATE {capacity}\n";
    cout << "~PUT {key} {value}\n";
    cout << "~GET {key}\n";
    cout << "~REMOVE {key}\n";

    cout << "~DISPLAY\n";
    cout << "~STATS\n";
    cout << "~MODE {** FIFO || LRU || ADAPTIVE **}\n";
    cout << "~CLEAR\n";

    cout << "~SEED {value}\n";
    cout << "~REPLAY {** hot | scan | changing | random | last | filename **} {length}\n";
    cout << "~COMPARE {** hot | scan | changing | random | last | filename **} {length}\n";

    cout << "~HELP {?}\n";
    cout << "~EXIT {->}\n";

    cout << "===================***===================\n";
}

unique_ptr<ICache> createCache(Policy policy, size_t capacity)
{
    if (policy == Policy::LRU)
        return make_unique<LRU>(capacity);

    if (policy == Policy::ADAPTIVE)
        return make_unique<Adaptive>(capacity);

    return make_unique<FIFO>(capacity);
}

Policy effectivePolicy(const ICache &cache)
{
    if (cache.policy() == Policy::ADAPTIVE)
    {
        const Adaptive *adaptive = dynamic_cast<const Adaptive *>(&cache);

        if (adaptive != nullptr)
            return adaptive->currentPolicy();
    }

    return cache.policy();
}

Entries evictionOrder(const ICache &cache)
{
    Entries items = cache.entries();

    if (effectivePolicy(cache) == Policy::LRU)
        reverse(items.begin(), items.end());

    return items;
}

void changeMode(unique_ptr<ICache> &cache, Policy newPolicy)
{
    unique_ptr<ICache> next = createCache(newPolicy, cache->capacity());

    for (const auto &item : evictionOrder(*cache))
    {
        next->put(item.first, item.second);
    }

    next->setStats(cache->stats());
    cache = move(next);
}

string modeLabel(const ICache &cache)
{
    if (cache.policy() == Policy::ADAPTIVE)
    {
        return string("ADAPTIVE { active: ") +
               policyName(effectivePolicy(cache)) + " }";
    }

    return policyName(cache.policy());
}

void printStats(const Stats &s)
{
    cout << "> Hits : " << s.hits << '\n';
    cout << "> Misses : " << s.misses << '\n';
    cout << "> Evictions : " << s.evictions << '\n';
    cout << "> Total Gets : " << s.gets() << '\n';

    if (s.gets() == 0)
    {
        cout << "> Hit Rate : N/A\n";
    }
    else
    {
        cout << fixed << setprecision(2);
        cout << "> Hit Rate : " << s.hitRate() << "%\n";
    }
}

void printAdaptiveInfo(const ICache &cache)
{
    if (cache.policy() != Policy::ADAPTIVE)
        return;

    const Adaptive *adaptive = dynamic_cast<const Adaptive *>(&cache);

    if (adaptive != nullptr)
    {
        cout << "** Active Policy =>> "
             << policyName(adaptive->currentPolicy()) << '\n';

        cout << "** Policy Switches =>> "
             << adaptive->switchCount() << '\n';
    }
}

void executeRequests(ICache &cache, const std::vector<Request> &requests)
{
    for (const auto &request : requests)
    {
        switch (request.type)
        {
        case RequestType::Get:
        {
            if (!cache.get(request.key).has_value())
            {
                cache.put(request.key, request.key);
            }
            break;
        }

        case RequestType::Put:
        {
            cache.put(request.key, request.value);
            break;
        }

        case RequestType::Remove:
        {
            cache.remove(request.key);
            break;
        }
        }
    }
}

void printComparisonResult(const string &name, const ICache &cache)
{
    cout << "\n*********** " << name << " ***********\n";

    printStats(cache.stats());
    printAdaptiveInfo(cache);
}

void comparePolicies(size_t capacity, const vector<Request> &requests)
{
    FIFO fifo(capacity);
    LRU lru(capacity);
    Adaptive adaptive(capacity);

    executeRequests(fifo, requests);
    executeRequests(lru, requests);
    executeRequests(adaptive, requests);

    cout << "\n=========={ ** COMPARISON RESULTS ** }==========\n";

    printComparisonResult("FIFO", fifo);
    printComparisonResult("LRU", lru);
    printComparisonResult("ADAPTIVE", adaptive);

    cout << "\n===================***===================\n";
}

void displayCache(const ICache &cache)
{
    Entries items = evictionOrder(cache);

    cout << "\n========== o CACHE CONTENTS o ==========\n";
    cout << "~Mode: " << modeLabel(cache) << '\n';

    if (effectivePolicy(cache) == Policy::LRU)
        cout << "~Order : least recently used -> most recently used\n";
    else
        cout << "~Order : oldest -> newest\n";

    if (items.empty())
    {
        cout << "[!]Cache is empty.\n";
    }
    else
    {
        for (const auto &item : items)
        {
            cout << item.first << " : " << item.second << '\n';
        }
    }

    cout << "~Size : " << cache.size() << "/" << cache.capacity() << '\n';
    cout << "===================***===================\n";
}

bool resolveRequests(const string &argument, size_t capacity,
                     unsigned seed, vector<Request> &lastRequests,
                     vector<Request> &result)
{
    stringstream parts(argument);

    string first;
    parts >> first;

    if (toUpper(first) == "LAST")
    {
        if (lastRequests.empty())
        {
            cout << "[!]There is no previous sequence to replay.\n";
            return false;
        }

        result = lastRequests;
        return true;
    }

    auto workloadType = parseWorkload(first);

    if (workloadType.has_value())
    {
        size_t length = DEFAULT_LENGTH;
        string lengthText;

        if (parts >> lengthText)
        {
            if (!parseSize(lengthText, length) || length == 0)
            {
                cout << "Length must be a positive integer!\n";
                return false;
            }
        }

        result = generateWorkload(*workloadType, capacity, length, seed);
        lastRequests = result;
        return true;
    }

    string path = argument;

    if (path.size() >= 2 && path.front() == '"' && path.back() == '"')
    {
        path = path.substr(1, path.size() - 2);
    }

    string error;

    if (!loadRequestsFile(path, result, error))
    {
        cout << "[!]'" << argument
             << "' is not a workload {** hot | scan | changing | random | last **}"
             << " and could not be loaded as a file: "
             << error << '\n';
        return false;
    }

    lastRequests = result;
    return true;
}

int main()
{
    unique_ptr<ICache> cache;
    Policy mode = Policy::FIFO;
    unsigned seed = 42;
    vector<Request> lastRequests;

    string line;

    cout << "\n\n-------------------------------------";
    cout << "\n** WELCOME TO OUR CACHE ENGINE!";
    cout << "\n-------------------------------------";

    printHelp();

    while (true)
    {
        cout << "\nCache -> ";

        if (!getline(cin, line))
            break;

        stringstream ss(line);

        string command;
        ss >> command;

        command = toUpper(command);

        if (command.empty())
            continue;

        if (command == "EXIT" || command == "->")
        {
            cout << "-> Exiting Cache Engine . . .\n";
            break;
        }

        else if (command == "HELP" || command == "?")
        {
            printHelp();
        }

        else if (command == "CREATE")
        {
            string capacityText;
            string extra;
            size_t capacity;

            if (!(ss >> capacityText) || (ss >> extra) ||
                !parseSize(capacityText, capacity) || capacity == 0)
            {
                cout << "~Usage : CREATE { capacity }"
                     << " {[!]capacity must be a positive integer}\n";
                continue;
            }

            cache = createCache(mode, capacity);

            cout << "[*]Cache created successfully!\n";
            cout << "[-]Capacity : " << capacity << '\n';
            cout << "[o]Mode : " << policyName(mode) << '\n';
        }

        else if (command == "MODE")
        {
            string modeText;
            string extra;

            if (!(ss >> modeText) || (ss >> extra))
            {
                cout << "~Usage : MODE {FIFO | LRU | ADAPTIVE}\n";
                continue;
            }

            modeText = toUpper(modeText);

            Policy newMode;

            if (modeText == "FIFO")
                newMode = Policy::FIFO;
            else if (modeText == "LRU")
                newMode = Policy::LRU;
            else if (modeText == "ADAPTIVE")
                newMode = Policy::ADAPTIVE;
            else
            {
                cout << "~Usage : MODE {FIFO | LRU | ADAPTIVE}\n";
                continue;
            }

            if (cache && cache->policy() != newMode)
                changeMode(cache, newMode);

            mode = newMode;

            cout << "-><- Mode changed to '" << policyName(newMode) << "''\n'";
        }

        else if (command == "SEED")
        {
            string seedText;
            string extra;
            unsigned value;

            if (!(ss >> seedText) || (ss >> extra) ||
                !parseSeed(seedText, value))
            {
                cout << "~Usage : SEED {non-negative integer}\n";
                continue;
            }

            seed = value;

            cout << "~Seed set to " << seed << '\n';
        }

        else if (!cache)
        {
            cout << "[!]Please create a cache first using CREATE.\n";
        }

        else if (command == "PUT")
        {
            string key;
            string value;

            if (!(ss >> key))
            {
                cout << "~Usage : PUT <key> <value>\n";
                continue;
            }

            getline(ss, value);
            value = trim(value);

            if (value.empty())
            {
                cout << "[!]Please provide a value.\n";
                continue;
            }

            auto evicted = cache->put(key, value);

            cout << "[+] PUT was successfully done.\n";

            if (evicted.has_value())
            {
                cout << "~Evicted value : " << *evicted << '\n';
            }
        }

        else if (command == "GET")
        {
            string key;

            if (!(ss >> key))
            {
                cout << "~Usage : GET {key}\n";
                continue;
            }

            auto result = cache->get(key);

            if (result.has_value())
            {
                cout << "Cache Hit - Value : " << *result << '\n';
            }
            else
            {
                cout << "[!]Cache Miss - key not found\n";
            }
        }

        else if (command == "REMOVE")
        {
            string key;

            if (!(ss >> key))
            {
                cout << "~Usage : REMOVE {key}\n";
                continue;
            }

            if (cache->remove(key))
            {
                cout << "[+] Key removed successfully.\n";
            }
            else
            {
                cout << "[!]Key not found! Cache unchanged.\n";
            }
        }

        else if (command == "CLEAR")
        {
            cache->clear();

            cout << "[+] Cache cleared successfully.\n";
        }

        else if (command == "DISPLAY")
        {
            displayCache(*cache);
        }

        else if (command == "STATS")
        {
            cout << "\n=========={*** CACHE STATS ***}==========\n";

            cout << "> Mode : " << modeLabel(*cache) << '\n';
            cout << "> Capacity : " << cache->capacity() << '\n';
            cout << "> Current Entries : " << cache->size() << '\n';

            printStats(cache->stats());

            if (cache->policy() == Policy::ADAPTIVE)
            {
                const Adaptive *adaptive =
                    dynamic_cast<const Adaptive *>(cache.get());

                if (adaptive != nullptr)
                {
                    cout << "-><- Policy Switches : "
                         << adaptive->switchCount() << '\n';
                }
            }

            cout << "================***================*\n";
        }

        else if (command == "REPLAY")
        {
            string argument;
            getline(ss, argument);
            argument = trim(argument);

            if (argument.empty())
            {
                cout << "~Usage : REPLAY {hot | scan | changing | random | last | filename} {length}\n";
                continue;
            }

            vector<Request> requests;

            if (!resolveRequests(argument, cache->capacity(),
                                 seed, lastRequests, requests))
            {
                continue;
            }

            executeRequests(*cache, requests);

            cout << "\n[+] Replay completed successfully!\n";
            cout << "> Executed Requests : "
                 << requests.size() << '\n';

            cout << "\n> Updated Statistics :\n";
            printStats(cache->stats());
            printAdaptiveInfo(*cache);
        }

        else if (command == "COMPARE")
        {
            string argument;
            getline(ss, argument);
            argument = trim(argument);

            if (argument.empty())
            {
                cout << "~Usage : COMPARE {hot | scan | changing | random | last | filename} {length}\n";
                continue;
            }

            vector<Request> requests;

            if (!resolveRequests(argument, cache->capacity(),
                                 seed, lastRequests, requests))
            {
                continue;
            }

            cout << "\n~Starting policy comparison . . .\n";
            cout << "> Requests : "
                 << requests.size() << '\n';
            cout << "> Capacity : "
                 << cache->capacity() << '\n';
            cout << "> Seed : " << seed << '\n';

            comparePolicies(cache->capacity(), requests);
        }

        else
        {
            cout << "[!]Unknown command. Type HELP to see commands.\n";
        }
    }

    return 0;
}
