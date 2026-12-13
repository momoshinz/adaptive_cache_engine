#pragma once

#include "CacheBase.h"
#include "FIFO.h"
#include "LRU.h"

#include <memory>
#include <utility>

class Adaptive : public ICache
{
    private:
        static constexpr std::size_t WINDOW_SIZE = 100;
        static constexpr std::size_t EVALUATE_INTERVAL = 25;

        std::unique_ptr<FIFO> fifoCache;
        std::unique_ptr<LRU> lruCache;

        ICache *activeCache;
        Policy activePolicy;

        std::pair<bool, bool> recentResults[WINDOW_SIZE];
        std::size_t resultCount;
        std::size_t nextIndex;
        std::size_t fifoWindowHits;
        std::size_t lruWindowHits;
        std::size_t totalGets;
        std::size_t switches;

        void evaluatePolicy();

    public:
        explicit Adaptive(std::size_t capacity);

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

        Policy currentPolicy() const;

        std::size_t switchCount() const;
};