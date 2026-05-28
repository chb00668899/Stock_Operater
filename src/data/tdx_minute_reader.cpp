#include "tdx_minute_reader.h"
#include <fstream>
#include <vector>
#include <cstring>

TdxMinuteReader::TdxMinuteReader(const std::string& tdxDataPath)
    : m_tdxPath(tdxDataPath) {}

KLineBar TdxMinuteReader::parseMinuteRecord(const uint8_t* data) {
    KLineBar bar;
    uint32_t rawDate;
    float open, high, low, close, amount, volume;
    std::memcpy(&rawDate, data, 4);
    std::memcpy(&open,   data + 4, 4);
    std::memcpy(&high,   data + 8, 4);
    std::memcpy(&low,    data + 12, 4);
    std::memcpy(&close,  data + 16, 4);
    std::memcpy(&amount, data + 20, 4);
    std::memcpy(&volume, data + 24, 4);

    bar.date = rawDate;
    bar.open = static_cast<double>(open);
    bar.high = static_cast<double>(high);
    bar.low = static_cast<double>(low);
    bar.close = static_cast<double>(close);
    bar.amount = static_cast<double>(amount);
    bar.volume = static_cast<double>(volume);
    return bar;
}

std::vector<KLineBar> TdxMinuteReader::readMinuteFile(
    const std::string& filePath) const {
    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return {};

    std::streamsize fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    size_t recordCount = static_cast<size_t>(fileSize) / 32;
    std::vector<uint8_t> buffer(static_cast<size_t>(fileSize));
    if (!file.read(reinterpret_cast<char*>(buffer.data()), fileSize))
        return {};

    std::vector<KLineBar> result;
    result.reserve(recordCount);
    for (size_t i = 0; i < recordCount; ++i) {
        result.push_back(parseMinuteRecord(buffer.data() + i * 32));
    }
    return result;
}

std::vector<KLineBar> TdxMinuteReader::readMin1(const std::string& market,
                                                  const std::string& code) const {
    std::string filePath = m_tdxPath + "/vipdoc/" + market
                         + "/minline/" + market + code + ".lc1";
    return readMinuteFile(filePath);
}

std::vector<KLineBar> TdxMinuteReader::readMin5(const std::string& market,
                                                  const std::string& code) const {
    std::string filePath = m_tdxPath + "/vipdoc/" + market
                         + "/fzline/" + market + code + ".lc5";
    return readMinuteFile(filePath);
}
