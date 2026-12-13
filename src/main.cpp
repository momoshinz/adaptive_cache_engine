#include "CacheBase.h"
#include "FIFO.h"
#include "LRU.h"
#include "Adaptive.h"

#include <iostream>
#include <sstream>
#include <memory>
#include <string>
#include <limits>

using namespace std;

void printHelp()
{
    cout << "\n========== CACHE ENGINE ==========\n";
    cout << "CREATE <capacity> <FIFO|LRU|ADAPTIVE>\n";
    cout << "PUT <key> <value>\n";
    cout << "GET <key>\n";
    cout << "REMOVE <key>\n";
    cout << "CLEAR\n";
    cout << "DISPLAY\n";
    cout << "MODE\n";
    cout << "STATS\n";
    cout << "EXIT\n";
    cout << "==================================\n";
}

int main()
{
    unique_ptr<ICache> cache;

    cout << "Welcome to Adaptive Cache Engine!\n";
    printHelp();

    string line;

    while (true)
    {
        cout << "\nCache> ";

        if (!getline(cin, line))
            break;

        stringstream ss(line);
        string command;

        ss >> command;

        if (command.empty())
            continue;

        if (command == "EXIT")
        {
            cout << "Exiting Cache Engine...\n";
            break;
        }

        if (command == "CREATE")
        {
            size_t capacity;
            string policyName;

            if (!(ss >> capacity >> policyName))
            {
                cout << "Usage: CREATE <capacity> <FIFO|LRU|ADAPTIVE>\n";
                continue;
            }

            if (policyName == "FIFO")
                cache = make_unique<FIFO>(capacity);

            else if (policyName == "LRU")
                cache = make_unique<LRU>(capacity);

            else if (policyName == "ADAPTIVE")
                cache = make_unique<Adaptive>(capacity);

            else
            {
                cout << "Unknown policy!\n";
                continue;
            }

            cout << "Cache created successfully!\n";
            cout << "Capacity: " << capacity << '\n';
            cout << "Policy: " << policyName << '\n';
        }

        else if (!cache)
        {
            cout << "Please create a cache first using CREATE.\n";
        }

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

            if (!value.empty() && value.front() == ' ')
                value.erase(0, 1);

            if (value.empty())
            {
                cout << "Please provide a value.\n";
                continue;
            }

            auto evicted = cache->put(key, value);

            cout << "PUT successful.\n";

            if (evicted.has_value())
                cout << "Evicted value: " << *evicted << '\n';
        }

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
                cout << "Value: " << *result << '\n';
            else
                cout << "Key not found!\n";
        }

        else if (command == "REMOVE")
        {
            string key;

            if (!(ss >> key))
            {
                cout << "Usage: REMOVE <key>\n";
                continue;
            }

            if (cache->remove(key))
                cout << "Key removed successfully.\n";
            else
                cout << "Key not found!\n";
        }

        else if (command == "CLEAR")
        {
            cache->clear();
            cout << "Cache cleared successfully.\n";
        }

        else if (command == "DISPLAY")
        {
            Entries items = cache->entries();

            cout << "\n========== CACHE CONTENTS ==========\n";

            if (items.empty())
            {
                cout << "Cache is empty.\n";
            }
            else
            {
                for (const auto &item : items)
                {
                    cout << item.first << " : " << item.second << '\n';
                }
            }

            cout << "====================================\n";
        }

        else if (command == "MODE")
        {
            cout << "\n========== CACHE MODE ==========\n";

            if (cache->policy() == Policy::ADAPTIVE)
            {
                auto *adaptive = dynamic_cast<Adaptive *>(cache.get());

                cout << "Cache Type: ADAPTIVE\n";
                cout << "Active Policy: ";

                if (adaptive->currentPolicy() == Policy::FIFO)
                    cout << "FIFO\n";
                else
                    cout << "LRU\n";

                cout << "Policy Switches: "
                     << adaptive->switchCount() << '\n';
            }
            else
            {
                cout << "Cache Type: ";

                if (cache->policy() == Policy::FIFO)
                    cout << "FIFO\n";
                else
                    cout << "LRU\n";
            }

            cout << "================================\n";
        }

        else if (command == "STATS")
        {
            const Stats &s = cache->stats();

            cout << "\n========== CACHE STATS ==========\n";
            cout << "Hits: " << s.hits << '\n';
            cout << "Misses: " << s.misses << '\n';
            cout << "Evictions: " << s.evictions << '\n';
            cout << "Total Gets: " << s.gets() << '\n';
            cout << "Hit Rate: " << s.hitRate() << "%\n";
            cout << "=================================\n";
        }

        else if (command == "HELP")
        {
            printHelp();
        }

        else
        {
            cout << "Unknown command. Type HELP to see commands.\n";
        }
    }

    return 0;
}
