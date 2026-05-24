#include "bar_merger.h"
#include <algorithm>
#include <cmath>

std::vector<KLineBar> BarMerger::merge(const std::vector<KLineBar>& source,
                                        int factor, int barsPerDay) {
    std::vector<KLineBar> result;
    if (source.empty() || factor < 1) return result;

    size_t totalDays = source.size() / barsPerDay;
    int resultBarsPerDay = barsPerDay / factor;
    result.reserve(totalDays * resultBarsPerDay);

    for (size_t day = 0; day < totalDays; ++day) {
        for (int group = 0; group < resultBarsPerDay; ++group) {
            KLineBar merged;
            size_t baseIdx = day * barsPerDay + group * factor;
            merged.open = source[baseIdx].open;
            merged.close = source[baseIdx + factor - 1].close;
            merged.high = source[baseIdx].high;
            merged.low = source[baseIdx].low;
            merged.volume = 0.0;
            merged.amount = 0.0;

            for (int i = 0; i < factor; ++i) {
                const auto& bar = source[baseIdx + i];
                merged.high = std::max(merged.high, bar.high);
                merged.low = std::min(merged.low, bar.low);
                merged.volume += bar.volume;
                merged.amount += bar.amount;
            }
            result.push_back(merged);
        }
    }
    return result;
}

std::vector<KLineBar> BarMerger::toWeekly(const std::vector<KLineBar>& daily) {
    std::vector<KLineBar> result;
    if (daily.empty()) return result;
    result.reserve(daily.size() / 5 + 1);

    size_t i = 0;
    while (i < daily.size()) {
        KLineBar week;
        week.open = daily[i].open;
        week.high = daily[i].high;
        week.low = daily[i].low;
        week.volume = 0.0;
        week.amount = 0.0;

        int barsInWeek = 0;
        for (int d = 0; d < 5 && (i + d) < daily.size(); ++d) {
            const auto& bar = daily[i + d];
            week.high = std::max(week.high, bar.high);
            week.low = std::min(week.low, bar.low);
            week.volume += bar.volume;
            week.amount += bar.amount;
            ++barsInWeek;
        }
        week.close = daily[i + barsInWeek - 1].close;
        result.push_back(week);
        i += barsInWeek;
    }
    return result;
}

int BarMerger::groupsPerDay(int barsPerDay, int factor) {
    return barsPerDay / factor;
}
