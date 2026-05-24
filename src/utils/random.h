#pragma once
#include <string>
#include <utility>
#include <vector>

class StockSelector {
public:
    explicit StockSelector(const std::string& tdxDataPath);

    // Pick a random stock, returns {market, code}
    std::pair<std::string, std::string> pickRandom(
        bool excludeST = true,
        bool excludeBJ = true,
        bool excludeFunds = true) const;

private:
    std::string m_tdxPath;
    std::vector<std::pair<std::string, std::string>> m_stocks;
    void scanStocks();
};
