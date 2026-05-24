#pragma once
#include "kline_bar.h"
#include <string>
#include <unordered_map>
#include <list>
#include <utility>

struct CacheKey {
    std::string market;
    std::string code;
    KLinePeriod period;

    bool operator==(const CacheKey& other) const {
        return market == other.market && code == other.code
            && period == other.period;
    }
};

struct CacheKeyHash {
    size_t operator()(const CacheKey& k) const {
        size_t h1 = std::hash<std::string>{}(k.market);
        size_t h2 = std::hash<std::string>{}(k.code);
        size_t h3 = std::hash<int>{}(static_cast<int>(k.period));
        return h1 ^ (h2 << 1) ^ (h3 << 2);
    }
};

class KLineCache {
public:
    explicit KLineCache(size_t maxEntries = 500);

    void put(const CacheKey& key, const std::vector<KLineBar>& data);
    std::vector<KLineBar>* get(const CacheKey& key);
    void clear();
    size_t size() const { return m_map.size(); }

private:
    size_t m_maxEntries;
    std::list<std::pair<CacheKey, std::vector<KLineBar>>> m_list;
    std::unordered_map<CacheKey,
        decltype(m_list.begin()), CacheKeyHash> m_map;

    void evictIfNeeded();
};
