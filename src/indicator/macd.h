#pragma once
#include "indicator_base.h"

class MACD : public TechnicalIndicator {
public:
    MACD(int fast = 12, int slow = 26, int signal = 9)
        : m_fast(fast), m_slow(slow), m_signal(signal) {}
    QString name() const override { return "MACD"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;
private:
    int m_fast, m_slow, m_signal;
};
