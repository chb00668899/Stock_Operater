#include "rsi.h"
#include <algorithm>

std::vector<double> RSI::calcRSI(const std::vector<double>& closes,
                                   int period) {
    std::vector<double> result(closes.size(), NAN);
    if (closes.size() < static_cast<size_t>(period + 1)) return result;

    double avgGain = 0.0, avgLoss = 0.0;
    for (size_t i = 1; i <= static_cast<size_t>(period); ++i) {
        double diff = closes[i] - closes[i-1];
        if (diff > 0) avgGain += diff; else avgLoss += -diff;
    }
    avgGain /= period; avgLoss /= period;

    if (avgLoss < 0.0001)
        result[period] = 100.0;
    else
        result[period] = 100.0 - 100.0 / (1.0 + avgGain / avgLoss);

    for (size_t i = period + 1; i < closes.size(); ++i) {
        double diff = closes[i] - closes[i-1];
        double gain = diff > 0 ? diff : 0.0;
        double loss = diff < 0 ? -diff : 0.0;
        avgGain = (avgGain * (period - 1) + gain) / period;
        avgLoss = (avgLoss * (period - 1) + loss) / period;
        result[i] = avgLoss < 0.0001 ? 100.0
            : 100.0 - 100.0 / (1.0 + avgGain / avgLoss);
    }
    return result;
}

IndicatorOutput RSI::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    std::vector<double> closes;
    for (const auto& b : bars) closes.push_back(b.close);

    out.lines = {
        {calcRSI(closes, m_n1), QColor(255,255,255), "RSI6",  1.5},
        {calcRSI(closes, m_n2), QColor(255,255,0),   "RSI12", 1.5},
        {calcRSI(closes, m_n3), QColor(255,0,255),   "RSI24", 1.5}
    };
    out.yMin = 0.0; out.yMax = 100.0;
    return out;
}
