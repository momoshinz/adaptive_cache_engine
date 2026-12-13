#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Statistics of cache operations
struct Stats
{
    std::size_t hits = 0;
    std::size_t misses = 0;
    std::size_t evictions = 0;

    std::size_t gets() const;
    double hitRate() const;
};

Stats operator-(const Stats &a, const Stats &b);

// Cache replacement policies
enum class Policy
{
    FIFO,
    LRU,
    ADAPTIVE
};

const char *policyName(Policy p);

// Key-value pairs returned by entries()
using Entries = std::vector<std::pair<std::string, std::string>>;

// Common interface for all cache implementations
class ICache
{
protected:
    std::size_t maxSize;
    Stats statistics;

public:
    explicit ICache(std::size_t cap);
    virtual ~ICache() = default;

    virtual std::optional<std::string> get(
        const std::string &key) = 0;

    virtual std::optional<std::string> put(
        const std::string &key,
        const std::string &value) = 0;

    virtual bool remove(const std::string &key) = 0;

    virtual bool contains(const std::string &key) const = 0;

    virtual Entries entries() const = 0;

    virtual std::size_t size() const = 0;

    virtual void clear() = 0;

    virtual Policy policy() const = 0;

    std::size_t capacity() const;

    virtual const Stats &stats() const;
    virtual void setStats(const Stats &s);
};
