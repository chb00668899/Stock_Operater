#include "kdj.h"
#include <algorithm>

IndicatorOutput KDJ::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    if (bars.empty()) return out;

    std::vector<double> k(bars.size(), 50.0), d(bars.size(), 50.0),
                       j(bars.size(), 50.0);

    for (size_t i = m_n - 1; i < bars.size(); ++i) {
        double highest = bars[i].high, lowest = bars[i].low;
        for (size_t t = i - (m_n - 1); t <= i; ++t) {
            highest = std::max(highest, bars[t].high);
            lowest = std::min(lowest, bars[t].low);
        }
        double rsv = (highest - lowest) > 0.001
            ? (bars[i].close - lowest) / (highest - lowest) * 100.0 : 50.0;
        k[i] = (rsv + (m_m1 - 1) * k[i-1]) / m_m1;
        d[i] = (k[i] + (m_m2 - 1) * d[i-1]) / m_m2;
        j[i] = 3.0 * k[i] - 2.0 * d[i];
    }

    out.lines = {
        {k, QColor(255,255,255), "K", 1.5},
        {d, QColor(255,255,0),   "D", 1.5},
        {j, QColor(255,0,255),   "J", 1.5}
    };
    out.yMin = 0.0; out.yMax = 100.0;
    return out;
}
