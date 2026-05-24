#pragma once
#include "indicator_base.h"

class MA : public TechnicalIndicator {
public:
    explicit MA(const std::vector<int>& periods);
    QString name() const override { return "MA"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;

private:
    std::vector<int> m_periods;
};
