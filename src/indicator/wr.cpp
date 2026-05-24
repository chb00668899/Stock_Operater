#include "wr.h"
#include <algorithm>

IndicatorOutput WR::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    if (bars.empty()) return out;

    auto calcWR = [&](int period) {
        std::vector<double> result(bars.size(), NAN);
        for (size_t i = period - 1; i < bars.size(); ++i) {
            double h = bars[i].high, l = bars[i].low;
            for (size_t t = i - (period - 1); t <= i; ++t) {
                h = std::max(h, bars[t].high);
                l = std::min(l, bars[t].low);
            }
            if (h - l > 0.001)
                result[i] = (h - bars[i].close) / (h - l) * 100.0;
        }
        return result;
    };

    out.lines = {
        {calcWR(m_n1), QColor(255,255,255), "WR1", 1.5},
        {calcWR(m_n2), QColor(255,255,0),   "WR2", 1.5}
    };
    out.yMin = 0.0; out.yMax = 100.0;
    return out;
}
