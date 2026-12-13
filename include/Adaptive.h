#pragma once

#include "CacheBase.h"
#include "FIFO.h"
#include "LRU.h"
#include "RingBuffer.h"

#include <cstddef>
#include <memory>
#include <string>

class Adaptive : public ICache
{
public:
    static constexpr std::size_t DEFAULT_WINDOW_SIZE = 100;
    static constexpr std::size_t DEFAULT_EVALUATE_INTERVAL = 25;

private:
    std::unique_ptr<ICache> mainCache;
    Policy activePolicy;

    RingBuffer<std::string> window;
    std::size_t evaluateInterval;

    FIFO shadowFifo;
    LRU shadowLru;

    std::size_t totalGets;
    std::size_t switches;

    void evaluatePolicy();

    void switchPolicy(Policy newPolicy);

public:
    explicit Adaptive(std::size_t capacity,
                      std::size_t windowSize = DEFAULT_WINDOW_SIZE,
                      std::size_t interval = DEFAULT_EVALUATE_INTERVAL);

    std::optional<std::string> get(
        const std::string &key) override;

    std::optional<std::string> put(
        const std::string &key,
        const std::string &value) override;

    bool remove(const std::string &key) override;

    bool contains(const std::string &key) const override;

    Entries entries() const override;

    std::size_t size() const override;

    void clear() override;

    Policy policy() const override;

    const Stats &stats() const override;

    void setStats(const Stats &s) override;

    Policy currentPolicy() const;

    std::size_t switchCount() const;

    std::size_t windowSize() const;

    std::size_t evaluateEvery() const;
};