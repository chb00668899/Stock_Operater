#pragma once
#include "indicator_base.h"

class RSI : public TechnicalIndicator {
public:
    RSI(int n1 = 6, int n2 = 12, int n3 = 24) : m_n1(n1), m_n2(n2), m_n3(n3) {}
    QString name() const override { return "RSI"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;
private:
    int m_n1, m_n2, m_n3;
    static std::vector<double> calcRSI(const std::vector<double>& closes,
                                        int period);
};
