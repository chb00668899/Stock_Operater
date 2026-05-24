#include "tdx_reader.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
#include <algorithm>
#include <filesystem>
#include <set>

namespace fs = std::filesystem;

TdxReader::TdxReader(const std::string& tdxDataPath)
    : m_tdxPath(tdxDataPath) {}

KLineBar TdxReader::parseDailyRecord(const uint8_t* data) {
    KLineBar bar;
    uint32_t rawDate;
    std::memcpy(&rawDate, data, 4);

    uint32_t rawOpen, rawHigh, rawLow, rawClose;
    std::memcpy(&rawOpen,  data + 4, 4);
    std::memcpy(&rawHigh,  data + 8, 4);
    std::memcpy(&rawLow,   data + 12, 4);
    std::memcpy(&rawClose, data + 16, 4);

    float amount;
    uint32_t volume;
    std::memcpy(&amount, data + 20, 4);
    std::memcpy(&volume, data + 24, 4);

    bar.open  = rawOpen / 100.0;
    bar.high  = rawHigh / 100.0;
    bar.low   = rawLow / 100.0;
    bar.close = rawClose / 100.0;
    bar.amount = static_cast<double>(amount);
    bar.volume = static_cast<double>(volume) / 100.0;

    return bar;
}

std::vector<KLineBar> TdxReader::readDaily(const std::string& market,
                                            const std::string& code) const {
    std::string filePath = m_tdxPath + "/vipdoc/" + market
                         + "/lday/" + market + code + ".day";

    int fd = open(filePath.c_str(), O_RDONLY);
    if (fd == -1) return {};

    struct stat st;
    fstat(fd, &st);
    size_t fileSize = st.st_size;
    size_t recordCount = fileSize / 32;

    void* mapped = mmap(nullptr, fileSize, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (mapped == MAP_FAILED) return {};

    std::vector<KLineBar> result;
    result.reserve(recordCount);

    auto* data = static_cast<const uint8_t*>(mapped);
    for (size_t i = 0; i < recordCount; ++i) {
        result.push_back(parseDailyRecord(data + i * 32));
    }

    munmap(mapped, fileSize);
    return result;
}

std::vector<std::string> TdxReader::listStocks(const std::string& market) const {
    std::string dirPath = m_tdxPath + "/vipdoc/" + market + "/lday/";
    std::vector<std::string> codes;
    std::set<std::string> excludedPrefixes = {
        "50", "51", "52", "53", "54", "55", "56", "57", "58",
        "11", "12", "13", "14", "15", "16", "17", "18", "19",
        "83", "87", "43"
    };

    if (!fs::exists(dirPath)) return codes;
    for (const auto& entry : fs::directory_iterator(dirPath)) {
        if (!entry.is_regular_file()) continue;
        std::string filename = entry.path().filename().string();
        if (filename.size() < 8) continue;
        std::string code = filename.substr(2, 6);
        std::string prefix = code.substr(0, 2);
        if (excludedPrefixes.count(prefix)) continue;
        codes.push_back(code);
    }
    return codes;
}

BoardType TdxReader::classifyBoard(const std::string& code) {
    if (code.size() < 3) return BoardType::MAIN_BOARD;
    if (code.substr(0, 3) == "688") return BoardType::STAR;
    if (code.substr(0, 3) == "300" || code.substr(0, 3) == "301")
        return BoardType::GEM;
    if (code.substr(0, 2) == "83" || code.substr(0, 2) == "87" ||
        code.substr(0, 2) == "43")
        return BoardType::BSE;
    return BoardType::MAIN_BOARD;
}

std::string TdxReader::getStockName(const std::string& market,
                                     const std::string& code) const {
    // TDX stores stock names in fzline files
    // For now, return code as placeholder
    return market + code;
}
