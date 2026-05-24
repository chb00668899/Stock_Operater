#pragma once
#include "kline_bar.h"
#include <vector>

class BarMerger {
public:
    // Merge source bars from base timeframe into higher timeframe.
    // factor: how many source bars per result bar (5→5min, 15→15min, etc.)
    // barsPerDay: source bars per trading day (default 240 = 1min bars)
    static std::vector<KLineBar> merge(const std::vector<KLineBar>& source,
                                        int factor, int barsPerDay = 240);

    // Merge daily bars into weekly bars (5 trading days per week)
    static std::vector<KLineBar> toWeekly(const std::vector<KLineBar>& daily);

    // Count of complete result groups in the first full day
    static int groupsPerDay(int barsPerDay, int factor);
};
