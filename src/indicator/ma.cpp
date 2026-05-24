#include "ma.h"

MA::MA(const std::vector<int>& periods) : m_periods(periods) {}

IndicatorOutput MA::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    QColor colors[] = {
        QColor(255,255,255), QColor(255,255,0), QColor(255,0,255),
        QColor(0,255,255), QColor(0,128,255), QColor(128,128,128),
        QColor(255,128,0)
    };

    std::vector<double> closes;
    closes.reserve(bars.size());
    for (const auto& b : bars) closes.push_back(b.close);

    for (size_t pi = 0; pi < m_periods.size(); ++pi) {
        IndicatorLine line;
        line.color = colors[pi % 7];
        line.label = QString("MA%1").arg(m_periods[pi]);
        line.values.resize(bars.size(), NAN);

        int p = m_periods[pi];
        double sum = 0.0;
        for (size_t i = 0; i < bars.size(); ++i) {
            sum += closes[i];
            if (static_cast<int>(i) >= p) sum -= closes[i - p];
            if (static_cast<int>(i) >= p - 1)
                line.values[i] = sum / p;
        }
        out.lines.push_back(line);
    }
    return out;
}
