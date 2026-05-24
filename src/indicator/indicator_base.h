#pragma once
#include "data/kline_bar.h"
#include <QString>
#include <vector>
#include <QColor>
#include <cmath>

struct IndicatorLine {
    std::vector<double> values;
    QColor color;
    QString label;
    double lineWidth = 1.5;
};

struct IndicatorOutput {
    std::vector<IndicatorLine> lines;
    std::vector<double> histogram;
    double yMin = 0.0;
    double yMax = 0.0;
};

class TechnicalIndicator {
public:
    virtual ~TechnicalIndicator() = default;
    virtual QString name() const = 0;
    virtual IndicatorOutput compute(const std::vector<KLineBar>& bars) = 0;

    static std::vector<double> emaSeries(const std::vector<double>& data,
                                          int period);
};
