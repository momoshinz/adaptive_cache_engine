#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

enum class RequestType
{
    Get,
    Put,
    Remove
};

struct Request
{
    RequestType type;
    std::string key;
    std::string value;
};

enum class WorkloadType
{
    RepeatedHotSet,
    SequentialScan,
    ChangingHotSet,
    Random
};

const char *workloadName(WorkloadType t);

std::optional<WorkloadType> parseWorkload(const std::string &name);

std::vector<Request> generateWorkload(WorkloadType t,
                                      std::size_t capacity,
                                      std::size_t length,
                                      unsigned seed);

bool loadRequestsFile(const std::string &path,
                      std::vector<Request> &out,
                      std::string &error);