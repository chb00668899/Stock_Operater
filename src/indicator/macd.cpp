#include "macd.h"

IndicatorOutput MACD::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    if (bars.empty()) return out;

    std::vector<double> closes;
    for (const auto& b : bars) closes.push_back(b.close);
    auto emaFast = emaSeries(closes, m_fast);
    auto emaSlow = emaSeries(closes, m_slow);

    std::vector<double> dif(bars.size(), 0.0);
    for (size_t i = 0; i < bars.size(); ++i)
        dif[i] = emaFast[i] - emaSlow[i];

    auto dea = emaSeries(dif, m_signal);

    IndicatorLine difLine{dif, QColor(255,255,255), "DIF", 1.5};
    IndicatorLine deaLine{dea, QColor(255,255,0),   "DEA", 1.5};
    out.lines = {difLine, deaLine};

    out.histogram.resize(bars.size(), 0.0);
    for (size_t i = 0; i < bars.size(); ++i)
        out.histogram[i] = 2.0 * (dif[i] - dea[i]);

    return out;
}
