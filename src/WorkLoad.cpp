#include "WorkLoad.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <random>
#include <sstream>

namespace
{
    std::string toLower(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c)
                       { return std::tolower(c); });
        return s;
    }

    std::string toUpper(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c)
                       { return std::toupper(c); });
        return s;
    }

    void appendHotRequests(std::mt19937 &rng,
                           const std::string &prefix,
                           std::size_t hotSize,
                           bool skewed,
                           std::size_t count,
                           std::vector<Request> &out)
    {
        std::vector<double> weights(hotSize, 1.0);

        if (skewed)
        {
            for (std::size_t i = 0; i < std::min<std::size_t>(2, hotSize); ++i)
            {
                weights[i] = 4.0;
            }
        }

        std::discrete_distribution<std::size_t> dist(weights.begin(),
                                                     weights.end());

        for (std::size_t i = 0; i < count; ++i)
        {
            out.push_back({RequestType::Get,
                           prefix + std::to_string(dist(rng)), ""});
        }
    }

    std::string letterKey(std::size_t i)
    {
        if (i < 26)
        {
            return std::string(1, static_cast<char>('A' + i));
        }

        return "K" + std::to_string(i);
    }
}

const char *workloadName(WorkloadType t)
{
    switch (t)
    {
    case WorkloadType::RepeatedHotSet:
        return "Repeated Hot Set";

    case WorkloadType::SequentialScan:
        return "Sequential Scan";

    case WorkloadType::ChangingHotSet:
        return "Changing Hot Set";

    case WorkloadType::Random:
        return "Random";
    }

    return "?";
}

std::optional<WorkloadType> parseWorkload(const std::string &name)
{
    const std::string t = toLower(name);

    if (t == "hot")
    {
        return WorkloadType::RepeatedHotSet;
    }

    if (t == "scan")
    {
        return WorkloadType::SequentialScan;
    }

    if (t == "changing")
    {
        return WorkloadType::ChangingHotSet;
    }

    if (t == "random")
    {
        return WorkloadType::Random;
    }

    return std::nullopt;
}

std::vector<Request> generateWorkload(WorkloadType t,
                                      std::size_t capacity,
                                      std::size_t length,
                                      unsigned seed)
{
    std::mt19937 rng(seed);
    std::vector<Request> out;
    out.reserve(length);

    switch (t)
    {
    case WorkloadType::RepeatedHotSet:
    {
        appendHotRequests(rng, "H", capacity + 1, true, length, out);
        break;
    }

    case WorkloadType::SequentialScan:
    {
        const std::size_t total = std::max(length, capacity + 1);

        for (std::size_t i = 0; i < total; ++i)
        {
            out.push_back({RequestType::Get, "S" + std::to_string(i), ""});
        }

        break;
    }

    case WorkloadType::ChangingHotSet:
    {
        const std::size_t firstHalf = length / 2;

        appendHotRequests(rng, "H", capacity, false, firstHalf, out);
        appendHotRequests(rng, "N", capacity, false, length - firstHalf, out);

        break;
    }

    case WorkloadType::Random:
    {
        const std::size_t keyCount = std::max<std::size_t>(4, capacity * 2);

        std::uniform_int_distribution<std::size_t> keyDist(0, keyCount - 1);
        std::uniform_int_distribution<int> opDist(0, 99);

        for (std::size_t i = 0; i < length; ++i)
        {
            const std::string key = letterKey(keyDist(rng));
            const int op = opDist(rng);

            if (op < 70)
            {
                out.push_back({RequestType::Get, key, ""});
            }
            else if (op < 90)
            {
                out.push_back({RequestType::Put, key, "v" + std::to_string(i)});
            }
            else
            {
                out.push_back({RequestType::Remove, key, ""});
            }
        }

        break;
    }
    }

    return out;
}

bool loadRequestsFile(const std::string &path, std::vector<Request> &out,
                      std::string &error)
{
    std::ifstream file(path);

    if (!file)
    {
        error = "[!]cannot open file '" + path + "'.";
        return false;
    }

    std::vector<Request> loaded;
    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(file, line))
    {
        ++lineNumber;

        std::istringstream in(line);
        std::string command;

        if (!(in >> command))
        {
            continue;
        }

        command = toUpper(command);

        std::string key;
        in >> key;

        if (command == "GET" && !key.empty())
        {
            loaded.push_back({RequestType::Get, key, ""});
        }
        else if (command == "REMOVE" && !key.empty())
        {
            loaded.push_back({RequestType::Remove, key, ""});
        }
        else if (command == "PUT" && !key.empty())
        {
            std::string value;
            std::getline(in, value);

            const std::size_t b = value.find_first_not_of(" \t\r");
            const std::size_t e = value.find_last_not_of(" \t\r");

            if (b == std::string::npos)
            {
                error = "line " + std::to_string(lineNumber) +
                        ": PUT needs a value";
                return false;
            }

            loaded.push_back({RequestType::Put, key, value.substr(b, e - b + 1)});
        }
        else
        {
            error = "line " + std::to_string(lineNumber) + ": invalid request";
            return false;
        }
    }

    if (loaded.empty())
    {
        error = "[!]file has no requests.";
        return false;
    }

    out = loaded;
    return true;
}