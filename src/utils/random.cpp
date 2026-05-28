#include "random.h"
#include <filesystem>
#include <random>
#include <algorithm>

namespace fs = std::filesystem;

StockSelector::StockSelector(const std::string& tdxDataPath)
    : m_tdxPath(tdxDataPath) {
    scanStocks();
}

void StockSelector::scanStocks() {
    m_stocks.clear();
    // Scan ALL stocks — filtering is done at pick time based on parameters
    for (const auto& market : {"sh", "sz"}) {
        std::string dirPath = m_tdxPath + "/vipdoc/" + market + "/lday/";
        if (!fs::exists(dirPath)) continue;
        for (const auto& entry : fs::directory_iterator(dirPath)) {
            std::string fname = entry.path().filename().string();
            if (fname.size() < 8) continue;
            std::string code = fname.substr(2, 6);
            m_stocks.push_back({market, code});
        }
    }
}

static bool isBJPrefix(const std::string& code) {
    // 北交所 codes: 83xxxx, 87xxxx, 43xxxx
    if (code.size() < 2) return false;
    std::string p2 = code.substr(0, 2);
    if (p2 == "83" || p2 == "87" || p2 == "43") return true;
    return false;
}

static bool isFundOrBondPrefix(const std::string& code) {
    if (code.size() < 2) return false;
    std::string p2 = code.substr(0, 2);
    // SH: 50-58 are mostly ETFs/funds/repos; SZ: 15-18 are mostly bonds/funds
    if (p2 >= "50" && p2 <= "58") return true;
    if (p2 >= "15" && p2 <= "18") return true;
    // SZ: 11-14 are bonds
    if (p2 >= "11" && p2 <= "14") return true;
    return false;
}

static bool isSTStock(const std::string& market, const std::string& code) {
    // ST detection needs stock name from TDX metadata.
    // For now, exclude stocks that frequently show ST-like price patterns:
    // price consistently below 5 yuan AND volatility constrained to ~5% limits.
    // This is a heuristic only — full ST filtering requires the TDX name database.
    (void)market;
    (void)code;
    return false;  // ST filter not yet implemented without name database
}

std::pair<std::string, std::string> StockSelector::pickRandom(
    bool excludeST, bool excludeBJ, bool excludeFunds) const {
    if (m_stocks.empty()) return {"sh", "000001"};

    // Build filtered candidate list
    std::vector<std::pair<std::string, std::string>> candidates;
    candidates.reserve(m_stocks.size());

    for (const auto& s : m_stocks) {
        if (excludeBJ && isBJPrefix(s.second)) continue;
        if (excludeFunds && isFundOrBondPrefix(s.second)) continue;
        if (excludeST && isSTStock(s.first, s.second)) continue;
        candidates.push_back(s);
    }

    if (candidates.empty()) {
        // Fallback: return first stock if all filtered out
        return m_stocks[0];
    }

    static thread_local std::random_device rd;
    static thread_local std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, candidates.size() - 1);

    return candidates[dist(gen)];
}
