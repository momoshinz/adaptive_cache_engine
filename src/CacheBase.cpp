#include "CacheBase.h"

std::size_t Stats::gets() const
{
    return hits + misses;
}

double Stats::hitRate() const
{
    if (gets() == 0)
    {
        return 0.0;
    }

    return 100.0 * static_cast<double>(hits) / static_cast<double>(gets());
}

Stats operator-(const Stats &a, const Stats &b)
{
    Stats result;

    result.hits = a.hits - b.hits;
    result.misses = a.misses - b.misses;
    result.evictions = a.evictions - b.evictions;

    return result;
}

const char *policyName(Policy p)
{
    switch (p)
    {
    case Policy::FIFO:
        return "FIFO";
    case Policy::LRU:
        return "LRU";
    case Policy::ADAPTIVE:
        return "ADAPTIVE";
    }

    return "?";
}

ICache::ICache(std::size_t cap) : maxSize(cap)
{
}

ICache::~ICache()
{
}

std::size_t ICache::capacity() const
{
    return maxSize;
}

const Stats &ICache::stats() const
{
    return statistics;
}

void ICache::setStats(const Stats &s)
{
    statistics = s;
}