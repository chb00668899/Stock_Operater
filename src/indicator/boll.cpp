#include "boll.h"
#include <cmath>

IndicatorOutput BOLL::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    if (bars.empty()) return out;

    std::vector<double> closes;
    for (const auto& b : bars) closes.push_back(b.close);

    std::vector<double> mid(bars.size(), NAN),
                       upper(bars.size(), NAN),
                       lower(bars.size(), NAN);

    for (size_t i = m_period - 1; i < bars.size(); ++i) {
        double sum = 0.0;
        for (int t = static_cast<int>(i) - m_period + 1;
             t <= static_cast<int>(i); ++t) sum += closes[t];
        mid[i] = sum / m_period;

        double variance = 0.0;
        for (int t = static_cast<int>(i) - m_period + 1;
             t <= static_cast<int>(i); ++t) {
            double diff = closes[t] - mid[i];
            variance += diff * diff;
        }
        double stddev = std::sqrt(variance / m_period);
        upper[i] = mid[i] + m_mult * stddev;
        lower[i] = mid[i] - m_mult * stddev;
    }

    out.lines = {
        {upper, QColor(255,128,0), "UPPER", 1.0},
        {mid,   QColor(255,255,255), "MID", 1.0},
        {lower, QColor(255,128,0), "LOWER", 1.0}
    };
    return out;
}
