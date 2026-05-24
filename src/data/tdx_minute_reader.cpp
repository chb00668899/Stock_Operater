#include "tdx_minute_reader.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>

TdxMinuteReader::TdxMinuteReader(const std::string& tdxDataPath)
    : m_tdxPath(tdxDataPath) {}

KLineBar TdxMinuteReader::parseMinuteRecord(const uint8_t* data) {
    KLineBar bar;
    float open, high, low, close, amount, volume;
    std::memcpy(&open,   data + 4, 4);
    std::memcpy(&high,   data + 8, 4);
    std::memcpy(&low,    data + 12, 4);
    std::memcpy(&close,  data + 16, 4);
    std::memcpy(&amount, data + 20, 4);
    std::memcpy(&volume, data + 24, 4);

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
        result.push_back(parseMinuteRecord(data + i * 32));
    }

    munmap(mapped, fileSize);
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
                         + "/minline/" + market + code + ".lc5";
    return readMinuteFile(filePath);
}
