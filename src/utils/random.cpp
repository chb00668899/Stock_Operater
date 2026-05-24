#include "random.h"
#include <filesystem>
#include <random>
#include <set>

namespace fs = std::filesystem;

StockSelector::StockSelector(const std::string& tdxDataPath)
    : m_tdxPath(tdxDataPath) {
    scanStocks();
}

void StockSelector::scanStocks() {
    m_stocks.clear();
    std::set<std::string> excludePrefix = {
        "50","51","52","53","54","55","56","57","58",
        "11","12","13","14","15","16","17","18","19",
        "83","87","43"
    };

    for (const auto& market : {"sh", "sz"}) {
        std::string dirPath = m_tdxPath + "/vipdoc/" + market + "/lday/";
        if (!fs::exists(dirPath)) continue;
        for (const auto& entry : fs::directory_iterator(dirPath)) {
            std::string fname = entry.path().filename().string();
            if (fname.size() < 8) continue;
            std::string code = fname.substr(2, 6);
            std::string prefix = code.substr(0, 2);
            if (excludePrefix.count(prefix)) continue;
            m_stocks.push_back({market, code});
        }
    }
}

std::pair<std::string, std::string> StockSelector::pickRandom(
    bool /*excludeST*/, bool /*excludeBJ*/, bool /*excludeFunds*/) const {
    if (m_stocks.empty()) return {"sh", "000001"};

    static thread_local std::random_device rd;
    static thread_local std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, m_stocks.size() - 1);

    return m_stocks[dist(gen)];
}
