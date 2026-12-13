#include "Adaptive.h"

Adaptive::Adaptive(std::size_t capacity)
    : ICache(capacity),
      fifoCache(std::make_unique<FIFO>(capacity)),
      lruCache(std::make_unique<LRU>(capacity)),
      activeCache(fifoCache.get()),
      activePolicy(Policy::FIFO),
      resultCount(0),
      nextIndex(0),
      fifoWindowHits(0),
      lruWindowHits(0),
      totalGets(0),
      switches(0)
{
}

std::optional<std::string> Adaptive::get(
    const std::string &key)
{
    std::optional<std::string> fifoResult =
        fifoCache->get(key);

    std::optional<std::string> lruResult =
        lruCache->get(key);

    std::optional<std::string> result;

    if (activePolicy == Policy::FIFO)
    {
        result = fifoResult;
    }
    else
    {
        result = lruResult;
    }

    if (result.has_value())
    {
        ++statistics.hits;
    }
    else
    {
        ++statistics.misses;
    }

    bool fifoHit = fifoResult.has_value();
    bool lruHit = lruResult.has_value();

    if (resultCount == WINDOW_SIZE)
    {
        bool oldFifoHit = recentResults[nextIndex].first;
        bool oldLruHit = recentResults[nextIndex].second;

        if (oldFifoHit)
        {
            --fifoWindowHits;
        }

        if (oldLruHit)
        {
            --lruWindowHits;
        }
    }
    else
    {
        ++resultCount;
    }

    recentResults[nextIndex] = {fifoHit, lruHit};

    if (fifoHit)
    {
        ++fifoWindowHits;
    }

    if (lruHit)
    {
        ++lruWindowHits;
    }

    nextIndex = (nextIndex + 1) % WINDOW_SIZE;
    ++totalGets;

    if (totalGets >= WINDOW_SIZE &&
        (totalGets - WINDOW_SIZE) % EVALUATE_INTERVAL == 0)
    {
        evaluatePolicy();
    }

    return result;
}

std::optional<std::string> Adaptive::put(
    const std::string &key,
    const std::string &value)
{
    std::optional<std::string> fifoResult =
        fifoCache->put(key, value);

    std::optional<std::string> lruResult =
        lruCache->put(key, value);

    std::optional<std::string> result;

    if (activePolicy == Policy::FIFO)
    {
        result = fifoResult;
    }
    else
    {
        result = lruResult;
    }

    if (result.has_value())
    {
        ++statistics.evictions;
    }

    return result;
}

bool Adaptive::remove(const std::string &key)
{
    bool fifoRemoved = fifoCache->remove(key);
    bool lruRemoved = lruCache->remove(key);

    if (activePolicy == Policy::FIFO)
    {
        return fifoRemoved;
    }
    return lruRemoved;
}

bool Adaptive::contains(const std::string &key) const
{
    return activeCache->contains(key);
}

Entries Adaptive::entries() const
{
    return activeCache->entries();
}

std::size_t Adaptive::size() const
{
    return activeCache->size();
}

void Adaptive::clear()
{
    fifoCache->clear();
    lruCache->clear();

    resultCount = 0;
    nextIndex = 0;

    fifoWindowHits = 0;
    lruWindowHits = 0;

    totalGets = 0;
    switches = 0;

    activePolicy = Policy::FIFO;
    activeCache = fifoCache.get();

    statistics = Stats{};
}

Policy Adaptive::policy() const
{
    return Policy::ADAPTIVE;
}

Policy Adaptive::currentPolicy() const
{
    return activePolicy;
}

std::size_t Adaptive::switchCount() const
{
    return switches;
}

void Adaptive::evaluatePolicy()
{
    if (fifoWindowHits > lruWindowHits)
    {
        if (activePolicy != Policy::FIFO)
        {
            activePolicy = Policy::FIFO;
            activeCache = fifoCache.get();

            ++switches;
        }
    }

    else if (lruWindowHits > fifoWindowHits)
    {
        if (activePolicy != Policy::LRU)
        {
            activePolicy = Policy::LRU;
            activeCache = lruCache.get();

            ++switches;
        }
    }
}