#pragma once
#include "indicator_base.h"

class BOLL : public TechnicalIndicator {
public:
    BOLL(int period = 20, double multiplier = 2.0)
        : m_period(period), m_mult(multiplier) {}
    QString name() const override { return "BOLL"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;
private:
    int m_period;
    double m_mult;
};
