#include "Adaptive.h"

#include <algorithm>
#include <vector>

namespace
{
    std::unique_ptr<ICache> createCache(Policy policy, std::size_t capacity)
    {
        if (policy == Policy::LRU)
        {
            return std::make_unique<LRU>(capacity);
        }

        return std::make_unique<FIFO>(capacity);
    }

    Entries victimFirst(const ICache &cache)
    {
        Entries result = cache.entries();

        if (cache.policy() == Policy::LRU)
        {
            std::reverse(result.begin(), result.end());
        }

        return result;
    }

    void replayOnShadow(ICache &shadow, const std::vector<std::string> &trace)
    {
        for (const std::string &key : trace)
        {
            if (!shadow.get(key).has_value())
            {
                shadow.put(key, key);
            }
        }
    }
}

Adaptive::Adaptive(std::size_t capacity, std::size_t windowSize,
                   std::size_t interval)
    : ICache(capacity),
      mainCache(createCache(Policy::FIFO, capacity)),
      activePolicy(Policy::FIFO),
      window(std::max<std::size_t>(1, windowSize)),
      evaluateInterval(std::max<std::size_t>(1, interval)),
      shadowFifo(capacity),
      shadowLru(capacity),
      totalGets(0),
      switches(0)
{
}

std::optional<std::string> Adaptive::get(const std::string &key)
{
    std::optional<std::string> result = mainCache->get(key);

    window.push(key);
    ++totalGets;

    if (totalGets >= window.capacity() &&
        (totalGets - window.capacity()) % evaluateInterval == 0)
    {
        evaluatePolicy();
    }

    return result;
}

std::optional<std::string> Adaptive::put(const std::string &key,
                                         const std::string &value)
{
    return mainCache->put(key, value);
}

bool Adaptive::remove(const std::string &key)
{
    return mainCache->remove(key);
}

bool Adaptive::contains(const std::string &key) const
{
    return mainCache->contains(key);
}

Entries Adaptive::entries() const
{
    return mainCache->entries();
}

std::size_t Adaptive::size() const
{
    return mainCache->size();
}

void Adaptive::clear()
{
    activePolicy = Policy::FIFO;
    mainCache = createCache(Policy::FIFO, maxSize);

    window.clear();

    shadowFifo.clear();
    shadowLru.clear();

    totalGets = 0;
    switches = 0;
}

Policy Adaptive::policy() const
{
    return Policy::ADAPTIVE;
}

const Stats &Adaptive::stats() const
{
    return mainCache->stats();
}

void Adaptive::setStats(const Stats &s)
{
    mainCache->setStats(s);
}

Policy Adaptive::currentPolicy() const
{
    return activePolicy;
}

std::size_t Adaptive::switchCount() const
{
    return switches;
}

std::size_t Adaptive::windowSize() const
{
    return window.capacity();
}

std::size_t Adaptive::evaluateEvery() const
{
    return evaluateInterval;
}

void Adaptive::evaluatePolicy()
{
    const std::vector<std::string> trace = window.snapshot();

    shadowFifo.clear();
    shadowLru.clear();

    replayOnShadow(shadowFifo, trace);
    replayOnShadow(shadowLru, trace);

    const std::size_t fifoHits = shadowFifo.stats().hits;
    const std::size_t lruHits = shadowLru.stats().hits;

    Policy best = activePolicy;

    if (lruHits > fifoHits)
    {
        best = Policy::LRU;
    }
    else if (fifoHits > lruHits)
    {
        best = Policy::FIFO;
    }

    if (best != activePolicy)
    {
        switchPolicy(best);
    }
}

void Adaptive::switchPolicy(Policy newPolicy)
{
    std::unique_ptr<ICache> next = createCache(newPolicy, maxSize);

    for (const auto &entry : victimFirst(*mainCache))
    {
        next->put(entry.first, entry.second);
    }

    next->setStats(mainCache->stats());

    mainCache = std::move(next);
    activePolicy = newPolicy;
    ++switches;
}