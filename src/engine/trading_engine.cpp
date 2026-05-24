#include "trading_engine.h"
#include <algorithm>
#include <cmath>

int TradingEngine::calcBuyVolume(double availableCash, double price,
                                  double fraction) {
    if (price <= 0.0 || fraction <= 0.0) return 0;
    double maxAmount = availableCash * fraction;
    int shares = static_cast<int>(maxAmount / price);
    shares = (shares / constants::LOT_SIZE) * constants::LOT_SIZE;
    return shares;
}

double TradingEngine::limitUpPrice(double prevClose, BoardType board) {
    double rate = constants::MAIN_BOARD_LIMIT;
    if (board == BoardType::GEM || board == BoardType::STAR)
        rate = constants::GEM_STAR_LIMIT;
    else if (board == BoardType::BSE)
        rate = constants::BSE_LIMIT;
    return std::round(prevClose * (1.0 + rate) * 100.0) / 100.0;
}

double TradingEngine::limitDownPrice(double prevClose, BoardType board) {
    double rate = constants::MAIN_BOARD_LIMIT;
    if (board == BoardType::GEM || board == BoardType::STAR)
        rate = constants::GEM_STAR_LIMIT;
    else if (board == BoardType::BSE)
        rate = constants::BSE_LIMIT;
    return std::round(prevClose * (1.0 - rate) * 100.0) / 100.0;
}

bool TradingEngine::isLimitUp(const KLineBar& prevBar,
                               const KLineBar& currentBar,
                               BoardType board) {
    double limit = limitUpPrice(prevBar.close, board);
    return currentBar.close >= limit - 0.001;
}

bool TradingEngine::isLimitDown(const KLineBar& prevBar,
                                 const KLineBar& currentBar,
                                 BoardType board) {
    double limit = limitDownPrice(prevBar.close, board);
    return currentBar.close <= limit + 0.001;
}

TradeResult TradingEngine::buy(const AccountState& state, int volume,
                                const KLineBar& currentBar, int /*currentDay*/,
                                const std::string& stockCode, KLinePeriod period,
                                BoardType /*board*/) {
    TradeResult result;
    if (volume <= 0) {
        result.errorMessage = "买入数量必须大于0";
        return result;
    }
    if (volume % constants::LOT_SIZE != 0) {
        result.errorMessage = "买入数量必须是100股的整数倍";
        return result;
    }

    double amount = currentBar.close * volume;
    double commission = calcCommission(amount);
    double totalCost = amount + commission;

    if (state.cash < totalCost) {
        result.errorMessage = "可用资金不足";
        return result;
    }

    result.success = true;
    result.record.timestamp = 0;
    result.record.dir = TradeDirection::BUY;
    result.record.price = currentBar.close;
    result.record.volume = volume;
    result.record.commission = commission;
    result.record.stampTax = 0.0;
    result.record.period = period;
    result.record.stockCode = stockCode;
    return result;
}

TradeResult TradingEngine::sell(const AccountState& state, int volume,
                                 const KLineBar& currentBar, int currentDay,
                                 const std::string& stockCode,
                                 KLinePeriod period, BoardType /*board*/) {
    TradeResult result;
    if (volume <= 0) {
        result.errorMessage = "卖出数量必须大于0";
        return result;
    }
    if (state.holdings <= 0) {
        result.errorMessage = "无持仓";
        return result;
    }
    if (volume > state.holdings) {
        result.errorMessage = "卖出数量超过持仓";
        return result;
    }
    // T+1 check: cannot sell if bought today
    if (state.holdingBuyDay >= 0 && state.holdingBuyDay >= currentDay) {
        result.errorMessage = "T+1规则：当日买入的股票需次日才能卖出";
        return result;
    }

    double amount = currentBar.close * volume;
    double commission = calcCommission(amount);
    double stampTax = calcStampTax(amount, TradeDirection::SELL);

    result.success = true;
    result.record.timestamp = 0;
    result.record.dir = TradeDirection::SELL;
    result.record.price = currentBar.close;
    result.record.volume = volume;
    result.record.commission = commission;
    result.record.stampTax = stampTax;
    result.record.period = period;
    result.record.stockCode = stockCode;
    return result;
}

double TradingEngine::calcCommission(double amount) {
    return std::max(amount * constants::COMMISSION_RATE, constants::MIN_COMMISSION);
}

double TradingEngine::calcStampTax(double amount, TradeDirection dir) {
    return (dir == TradeDirection::SELL)
        ? amount * constants::STAMP_TAX_RATE : 0.0;
}
