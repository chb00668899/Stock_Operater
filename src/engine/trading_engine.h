#pragma once
#include "data/kline_bar.h"
#include "utils/constants.h"
#include <string>

struct AccountState {
    double cash = 0.0;
    int holdings = 0;
    double costBasis = 0.0;
    int holdingBuyDay = -1; // day index when current holdings were bought (for T+1)
};

struct TradeResult {
    bool success = false;
    std::string errorMessage;
    TradeRecord record;
};

class TradingEngine {
public:
    TradingEngine() = default;

    // Calculate buy volume from cash fraction, rounded down to lot size
    static int calcBuyVolume(double availableCash, double price,
                              double fraction);

    // Execute buy order
    TradeResult buy(const AccountState& state, int volume,
                    const KLineBar& currentBar, int currentDay,
                    const std::string& stockCode, KLinePeriod period,
                    BoardType board = BoardType::MAIN_BOARD);

    // Execute sell order
    TradeResult sell(const AccountState& state, int volume,
                     const KLineBar& currentBar, int currentDay,
                     const std::string& stockCode, KLinePeriod period,
                     BoardType board = BoardType::MAIN_BOARD);

    // Check if current bar is at limit up
    static bool isLimitUp(const KLineBar& prevBar, const KLineBar& currentBar,
                           BoardType board);

    // Check if current bar is at limit down
    static bool isLimitDown(const KLineBar& prevBar, const KLineBar& currentBar,
                             BoardType board);

    // Calculate limit prices
    static double limitUpPrice(double prevClose, BoardType board);
    static double limitDownPrice(double prevClose, BoardType board);

    // Fee calculations
    static double calcCommission(double amount);
    static double calcStampTax(double amount, TradeDirection dir);
};
