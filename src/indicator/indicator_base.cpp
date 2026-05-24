#include "indicator_base.h"
#include <vector>

static double sma(const std::vector<double>& data, size_t start, size_t end) {
    double sum = 0.0;
    int count = 0;
    for (size_t i = start; i < end; ++i) { sum += data[i]; ++count; }
    return count > 0 ? sum / count : 0.0;
}

std::vector<double> TechnicalIndicator::emaSeries(
    const std::vector<double>& data, int period) {
    std::vector<double> result(data.size(), 0.0);
    if (data.empty() || period <= 0) return result;

    // Initialize first EMA value with SMA
    if (static_cast<int>(data.size()) > period) {
        result[period - 1] = sma(data, 0, period);
    } else if (!data.empty()) {
        result[0] = data[0];
    }

    double k = 2.0 / (period + 1.0);
    for (size_t i = std::max(1, period); i < data.size(); ++i) {
        result[i] = data[i] * k + result[i - 1] * (1.0 - k);
    }
    return result;
}
