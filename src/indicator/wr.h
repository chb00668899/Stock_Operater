#pragma once
#include "indicator_base.h"

class WR : public TechnicalIndicator {
public:
    WR(int n1 = 10, int n2 = 6) : m_n1(n1), m_n2(n2) {}
    QString name() const override { return "WR"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;
private:
    int m_n1, m_n2;
};
