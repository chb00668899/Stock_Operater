#pragma once
#include "kline_bar.h"
#include <vector>
#include <string>

class TdxReader {
public:
    explicit TdxReader(const std::string& tdxDataPath);

    // Read complete daily K-line series (time-ascending). Empty vector = read failure.
    std::vector<KLineBar> readDaily(const std::string& market,
                                     const std::string& code) const;

    // List all available stock codes for a market
    std::vector<std::string> listStocks(const std::string& market) const;

    // Get stock name from F10 metadata (for post-training reveal)
    std::string getStockName(const std::string& market,
                             const std::string& code) const;

    // Classify board type from stock code prefix
    static BoardType classifyBoard(const std::string& code);

private:
    std::string m_tdxPath;

    static KLineBar parseDailyRecord(const uint8_t* data);
    bool isExcluded(const std::string& code) const;
};
