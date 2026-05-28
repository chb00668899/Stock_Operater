#pragma once
#include <cstdint>
#include <string>

enum class KLinePeriod {
    MIN1, MIN5, MIN15, MIN30, MIN60, DAILY, WEEKLY
};

enum class TradeDirection { BUY, SELL };

enum class BoardType {
    MAIN_BOARD,
    GEM,
    STAR,
    BSE
};

struct KLineBar {
    double open = 0.0;
    double high = 0.0;
    double low = 0.0;
    double close = 0.0;
    double volume = 0.0;
    double amount = 0.0;
    uint32_t date = 0;  // YYYYMMDD format
};

struct TradeRecord {
    int64_t timestamp = 0;
    TradeDirection dir = TradeDirection::BUY;
    double price = 0.0;
    int volume = 0;
    double commission = 0.0;
    double stampTax = 0.0;
    KLinePeriod period = KLinePeriod::DAILY;
    std::string stockCode;
};
