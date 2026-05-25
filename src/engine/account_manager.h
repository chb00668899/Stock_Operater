#pragma once
#include "db/database.h"
#include "data/kline_bar.h"
#include "trading_engine.h"
#include <string>
#include <vector>

struct AccountStats {
    double totalReturn = 0.0;
    double maxDrawdown = 0.0;
    double sharpeRatio = 0.0;
    double winRate = 0.0;
    double profitLossRatio = 0.0;
    int totalTradeCount = 0;
};

class AccountManager {
public:
    explicit AccountManager(Database& db);

    std::string createAccount(const std::string& name,
                               const std::string& description = "");
    bool deleteAccount(const std::string& id);
    bool getAccountState(const std::string& id, AccountState& state) const;
    bool updateAfterTrade(const std::string& id, const TradeResult& result,
                           TradeDirection dir, int currentDay);
    AccountStats computeStats(const std::string& id) const;
    bool saveSession(const std::string& accountId,
                     const std::string& stockCode,
                     int trainingDays, double returnRate);
    Database& database() { return m_db; }

private:
    Database& m_db;
};
