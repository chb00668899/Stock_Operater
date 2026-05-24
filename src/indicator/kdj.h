#pragma once
#include "indicator_base.h"

class KDJ : public TechnicalIndicator {
public:
    KDJ(int n = 9, int m1 = 3, int m2 = 3) : m_n(n), m_m1(m1), m_m2(m2) {}
    QString name() const override { return "KDJ"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;
private:
    int m_n, m_m1, m_m2;
};
