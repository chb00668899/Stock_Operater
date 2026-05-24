#include "kline_cache.h"

KLineCache::KLineCache(size_t maxEntries) : m_maxEntries(maxEntries) {}

void KLineCache::put(const CacheKey& key, const std::vector<KLineBar>& data) {
    auto it = m_map.find(key);
    if (it != m_map.end()) {
        m_list.erase(it->second);
        m_map.erase(it);
    }

    m_list.emplace_front(key, data);
    m_map[key] = m_list.begin();
    evictIfNeeded();
}

std::vector<KLineBar>* KLineCache::get(const CacheKey& key) {
    auto it = m_map.find(key);
    if (it == m_map.end()) return nullptr;

    m_list.splice(m_list.begin(), m_list, it->second);
    return &(it->second->second);
}

void KLineCache::clear() {
    m_list.clear();
    m_map.clear();
}

void KLineCache::evictIfNeeded() {
    while (m_list.size() > m_maxEntries) {
        auto last = m_list.end();
        --last;
        m_map.erase(last->first);
        m_list.pop_back();
    }
}
