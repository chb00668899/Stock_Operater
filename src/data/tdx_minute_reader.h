#pragma once
#include "kline_bar.h"
#include <string>
#include <vector>

class TdxMinuteReader {
public:
    explicit TdxMinuteReader(const std::string& tdxDataPath);

    std::vector<KLineBar> readMin1(const std::string& market,
                                    const std::string& code) const;
    std::vector<KLineBar> readMin5(const std::string& market,
                                    const std::string& code) const;

private:
    std::string m_tdxPath;
    std::vector<KLineBar> readMinuteFile(const std::string& filePath) const;
    static KLineBar parseMinuteRecord(const uint8_t* data);
};
