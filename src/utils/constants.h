#pragma once
#include <vector>

namespace constants {
    constexpr double INITIAL_CAPITAL = 2000000.0;
    constexpr double COMMISSION_RATE = 0.00025;
    constexpr double MIN_COMMISSION = 5.0;
    constexpr double STAMP_TAX_RATE = 0.001;
    constexpr int LOT_SIZE = 100;
    constexpr int TRADING_MINUTES_PER_DAY = 240;
    constexpr int TRADING_FIVE_MIN_BARS_PER_DAY = 48;  // 240 / 5
    constexpr size_t CACHE_MAX_MEMORY_MB = 256;

    constexpr double MAIN_BOARD_LIMIT = 0.10;
    constexpr double GEM_STAR_LIMIT = 0.20;
    constexpr double BSE_LIMIT = 0.30;

    const std::vector<int> AVAILABLE_MA_PERIODS = {5, 10, 20, 30, 60, 120, 250};
}
