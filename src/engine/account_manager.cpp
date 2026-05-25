#include "account_manager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <cmath>
#include <algorithm>

AccountManager::AccountManager(Database& db) : m_db(db) {}

std::string AccountManager::createAccount(const std::string& name,
                                           const std::string& description) {
    return m_db.createAccount(name, description);
}

bool AccountManager::deleteAccount(const std::string& id) {
    return m_db.deleteAccount(id);
}

bool AccountManager::getAccountState(const std::string& id,
                                      AccountState& state) const {
    QSqlQuery q = m_db.listAccounts();
    while (q.next()) {
        if (q.value("id").toString().toStdString() == id) {
            state.cash = q.value("cash").toDouble();
            state.holdings = q.value("holdings").toInt();
            state.costBasis = q.value("cost_basis").toDouble();
            state.holdingBuyDay = q.value("holding_buy_day").toInt();
            return true;
        }
    }
    return false;
}

bool AccountManager::updateAfterTrade(const std::string& id,
                                       const TradeResult& result,
                                       TradeDirection dir, int currentDay) {
    AccountState state;
    if (!getAccountState(id, state)) return false;

    double amount = result.record.price * result.record.volume;
    double cost = result.record.commission + result.record.stampTax;

    if (dir == TradeDirection::BUY) {
        double totalCost = state.costBasis * state.holdings + amount;
        state.holdings += result.record.volume;
        state.costBasis = state.holdings > 0
            ? totalCost / state.holdings : 0.0;
        state.cash -= (amount + cost);
        state.holdingBuyDay = currentDay;
    } else {
        state.holdings -= result.record.volume;
        if (state.holdings == 0) {
            state.costBasis = 0.0;
            state.holdingBuyDay = -1;
        }
        state.cash += (amount - cost);
    }

    QSqlDatabase db = QSqlDatabase::database("main_conn");
    QSqlQuery q(db);
    q.prepare("UPDATE accounts SET cash=?, holdings=?, cost_basis=?, "
              "holding_buy_day=? WHERE id=?");
    q.addBindValue(state.cash);
    q.addBindValue(state.holdings);
    q.addBindValue(state.costBasis);
    q.addBindValue(state.holdingBuyDay);
    q.addBindValue(QString::fromStdString(id));
    q.exec();

    m_db.saveTradeRecord(id, result.record);
    return true;
}

AccountStats AccountManager::computeStats(const std::string& id) const {
    AccountStats stats;
    QSqlQuery q = m_db.getTradeRecords(id);

    struct RawTrade { TradeDirection dir; double price; int volume; };
    std::vector<RawTrade> trades;
    while (q.next()) {
        RawTrade t;
        t.dir = (q.value("direction").toString() == "BUY")
            ? TradeDirection::BUY : TradeDirection::SELL;
        t.price = q.value("price").toDouble();
        t.volume = q.value("volume").toInt();
        trades.push_back(t);
    }

    stats.totalTradeCount = static_cast<int>(trades.size());

    std::vector<double> returns;
    double equity = constants::INITIAL_CAPITAL;
    double peak = equity;
    double maxDrawdown = 0.0;
    int winCount = 0, totalPairs = 0;

    for (size_t i = 0; i + 1 < trades.size(); i += 2) {
        if (trades[i].dir == TradeDirection::BUY &&
            trades[i+1].dir == TradeDirection::SELL) {
            double pnl = (trades[i+1].price - trades[i].price)
                         * std::min(trades[i].volume, trades[i+1].volume);
            returns.push_back(pnl);
            if (pnl > 0) ++winCount;
            ++totalPairs;
            equity += pnl;
            peak = std::max(peak, equity);
            double dd = (peak - equity) / peak;
            maxDrawdown = std::max(maxDrawdown, dd);
        }
    }

    if (totalPairs > 0)
        stats.winRate = static_cast<double>(winCount) / totalPairs;
    stats.maxDrawdown = maxDrawdown * 100.0;

    if (returns.size() > 1) {
        double sum = 0.0, sumSq = 0.0;
        for (double r : returns) { sum += r; sumSq += r * r; }
        double mean = sum / returns.size();
        double variance = sumSq / returns.size() - mean * mean;
        double stddev = std::sqrt(std::max(0.0, variance));
        if (stddev > 0.0) stats.sharpeRatio = mean / stddev;
    }

    stats.totalReturn = (equity - constants::INITIAL_CAPITAL)
                        / constants::INITIAL_CAPITAL * 100.0;
    return stats;
}

bool AccountManager::saveSession(const std::string& accountId,
                                  const std::string& stockCode,
                                  int trainingDays, double returnRate) {
    return m_db.saveTrainingSession(accountId, stockCode,
                                     trainingDays, returnRate);
}
