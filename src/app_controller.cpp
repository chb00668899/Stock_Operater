#include "app_controller.h"
#include <QCoreApplication>
#include <QDir>
#include "indicator/kdj.h"
#include "indicator/rsi.h"
#include "indicator/wr.h"
#include "indicator/boll.h"
#include <QQmlContext>
#include <algorithm>

AppController::AppController(QObject* parent)
    : QObject(parent)
    , m_db(QCoreApplication::applicationDirPath().toStdString() + "/data/accounts.db")
    , m_cache(200)
    , m_engine(std::make_unique<TradingEngine>())
    , m_ma(std::make_shared<MA>(m_activeMAPeriods))
    , m_currentIndicator(std::make_shared<MACD>()) {}

bool AppController::initialize() {
    QDir().mkpath(QCoreApplication::applicationDirPath() + "/data");
    // Load config, fall back to defaults if file doesn't exist
    std::string configPath = QCoreApplication::applicationDirPath().toStdString() + "/config.json";
    m_config = AppConfig::load(configPath);
    if (!m_db.open()) {
        emit errorOccurred("数据库初始化失败");
        return false;
    }
    m_accountMgr = std::make_unique<AccountManager>(m_db);

    auto q = m_db.listAccounts();
    if (!q.next()) {
        m_activeAccountId = m_accountMgr->createAccount("默认帐户", "");
    } else {
        m_activeAccountId = q.value("id").toString().toStdString();
    }

    updateState();
    emit accountsChanged();
    return true;
}

void AppController::updateState() {
    if (m_accountMgr)
        m_accountMgr->getAccountState(m_activeAccountId, m_currentState);
    emit stateChanged();
}

void AppController::startTraining(int days) {
    m_session = std::make_unique<TrainingSession>(m_config, m_cache);
    if (!m_session->initialize(days)) {
        emit errorOccurred("训练初始化失败，请检查TDX数据路径");
        return;
    }
    m_blindMode = true;
    m_recentTrades.clear();
    m_pendingLots = 0;
    m_sessionInitialTotalAssets = m_currentState.cash
        + m_currentState.holdings * m_currentState.costBasis;
    m_sessionPnL = 0.0;
    m_painter->clearTradeMarkers();
    m_painter->setBlindMode(true);
    refreshPainterData();
    m_painter->setTrainingStartBar((int)m_session->getVisibleBars().size() - 1);
    emit blindModeChanged();
    emit trainingActiveChanged();
    emit tradesChanged();
    updateState();
}

void AppController::stopTraining() {
    // Cache stock info before destroying session
    if (m_session) {
        m_revealedStockCode = QString::fromStdString(m_session->snapshot().stockCode);
        m_revealedStockName = QString::fromStdString(m_session->snapshot().stockName);
        const auto& bars = m_session->getVisibleBars();
        if (!bars.empty() && bars.back().date != 0) {
            uint32_t d = bars.back().date;
            m_revealedBarDate = QString("%1-%2-%3")
                .arg(d / 10000, 4, 10, QChar('0'))
                .arg((d / 100) % 100, 2, 10, QChar('0'))
                .arg(d % 100, 2, 10, QChar('0'));
        }
    }
    m_session.reset();
    m_blindMode = false;
    if (m_painter) m_painter->setBlindMode(false);
    emit blindModeChanged();
    emit revealChanged();
    emit tradesChanged();
    emit trainingActiveChanged();
    updateState();
}

void AppController::advance() {
    if (!m_session) return;
    m_session->advance();
    refreshPainterData();

    if (m_session->snapshot().state == TrainingState::FINISHED) {
        // Auto-liquidate
        if (m_currentState.holdings > 0) {
            int lots = m_currentState.holdings / constants::LOT_SIZE;
            if (lots > 0) {
                TradeResult result = m_engine->sell(m_currentState,
                    lots * constants::LOT_SIZE,
                    m_session->getCurrentBar(),
                    m_session->snapshot().dailyIndex,
                    m_session->snapshot().stockCode,
                    m_session->snapshot().currentPeriod,
                    m_session->snapshot().board);
                if (result.success) {
                    m_accountMgr->updateAfterTrade(m_activeAccountId, result,
                        TradeDirection::SELL, m_session->snapshot().dailyIndex);
                    m_recentTrades.push_back(result.record);
                    if (m_recentTrades.size() > 20)
                        m_recentTrades.erase(m_recentTrades.begin());
                    emit tradesChanged();
                }
            }
        }
        m_blindMode = false;
        if (m_painter) m_painter->setBlindMode(false);
        emit blindModeChanged();
        emit revealChanged();
        emit trainingFinished();
        emit trainingActiveChanged();
        updateState();

        // Save session record
        AccountState state;
        m_accountMgr->getAccountState(m_activeAccountId, state);
        double returnRate = sessionPnLPct();
        m_accountMgr->saveSession(m_activeAccountId,
            m_session->revealStock(),
            m_session->snapshot().totalTradingDays, returnRate);
    }
    updateState();
}

void AppController::executeTrade(const QString& dir, int lots) {
    if (!m_session || lots <= 0) return;

    TradeDirection td = (dir == "BUY") ? TradeDirection::BUY : TradeDirection::SELL;
    int volume = lots * constants::LOT_SIZE;

    // Limit up/down checks
    if (td == TradeDirection::BUY) {
        if (TradingEngine::isLimitUp(m_session->getPrevBar(),
                m_session->getCurrentBar(), m_session->snapshot().board)) {
            emit errorOccurred("涨停板，无法买入");
            return;
        }
    } else {
        if (TradingEngine::isLimitDown(m_session->getPrevBar(),
                m_session->getCurrentBar(), m_session->snapshot().board)) {
            emit errorOccurred("跌停板，无法卖出");
            return;
        }
    }

    TradeResult result;
    if (td == TradeDirection::BUY) {
        result = m_engine->buy(m_currentState, volume,
            m_session->getCurrentBar(), m_session->snapshot().dailyIndex,
            m_session->snapshot().stockCode,
            m_session->snapshot().currentPeriod,
            m_session->snapshot().board);
    } else {
        result = m_engine->sell(m_currentState, volume,
            m_session->getCurrentBar(), m_session->snapshot().dailyIndex,
            m_session->snapshot().stockCode,
            m_session->snapshot().currentPeriod,
            m_session->snapshot().board);
    }

    if (!result.success) {
        emit errorOccurred(QString::fromStdString(result.errorMessage));
        return;
    }

    m_accountMgr->updateAfterTrade(m_activeAccountId, result, td, m_session->snapshot().dailyIndex);
    m_recentTrades.push_back(result.record);
    if (m_recentTrades.size() > 20)
        m_recentTrades.erase(m_recentTrades.begin());

    // Add trade marker on chart
    if (m_painter) {
        int barIdx = m_session ? (int)m_session->getVisibleBars().size() - 1 : 0;
        m_painter->addTradeMarker(barIdx, td == TradeDirection::BUY);
    }

    emit tradesChanged();
    updateState();
}

void AppController::calcFraction(double fraction, bool isBuy) {
    if (!m_session) return;
    if (isBuy) {
        int shares = TradingEngine::calcBuyVolume(m_currentState.cash,
            m_session->getCurrentBar().close, fraction);
        m_pendingLots = shares / constants::LOT_SIZE;
    } else {
        int shares = static_cast<int>(m_currentState.holdings * fraction);
        shares = (shares / constants::LOT_SIZE) * constants::LOT_SIZE;
        m_pendingLots = shares / constants::LOT_SIZE;
    }
    emit stateChanged();
}

void AppController::switchPeriod(const QString& periodName) {
    if (m_session) {
        m_session->switchPeriod(periodFromString(periodName));
        refreshPainterData();
    }
}

KLinePeriod AppController::periodFromString(const QString& s) {
    if (s == "WEEKLY") return KLinePeriod::WEEKLY;
    if (s == "DAILY")  return KLinePeriod::DAILY;
    if (s == "MIN60")  return KLinePeriod::MIN60;
    if (s == "MIN30")  return KLinePeriod::MIN30;
    if (s == "MIN15")  return KLinePeriod::MIN15;
    if (s == "MIN5")   return KLinePeriod::MIN5;
    return KLinePeriod::DAILY;
}

void AppController::refreshPainterData() {
    if (!m_session || !m_painter) return;
    m_painter->setData(m_session->getVisibleBars());
    m_painter->update();
}

void AppController::bindPainter(KLinePainter* painter) {
    m_painter = painter;
    if (m_painter) {
        m_painter->setMA(m_ma);
        m_painter->setSubIndicator(m_currentIndicator);
        m_painter->setBlindMode(m_blindMode);
        if (m_session)
            m_painter->setData(m_session->getVisibleBars());
    }
}

void AppController::createAccount(const QString& name, const QString& desc) {
    m_accountMgr->createAccount(name.toStdString(), desc.toStdString());
    emit accountsChanged();
}

void AppController::deleteAccount(const QString& id) {
    m_accountMgr->deleteAccount(id.toStdString());
    emit accountsChanged();
}

void AppController::selectAccount(const QString& id) {
    m_activeAccountId = id.toStdString();
    updateState();
    emit accountChanged();
}

void AppController::selectAccount(int index) {
    auto q = m_db.listAccounts();
    int i = 0;
    while (q.next()) {
        if (i == index) {
            m_activeAccountId = q.value("id").toString().toStdString();
            updateState();
            emit accountChanged();
            return;
        }
        ++i;
    }
}

void AppController::toggleMAPeriod(int period) {
    auto it = std::find(m_activeMAPeriods.begin(), m_activeMAPeriods.end(), period);
    if (it != m_activeMAPeriods.end())
        m_activeMAPeriods.erase(it);
    else
        m_activeMAPeriods.push_back(period);
    std::sort(m_activeMAPeriods.begin(), m_activeMAPeriods.end());
    m_ma = std::make_shared<MA>(m_activeMAPeriods);
    if (m_painter) m_painter->setMA(m_ma);
}

void AppController::selectIndicator(const QString& name) {
    if (name == "MACD") m_currentIndicator = std::make_shared<MACD>();
    else if (name == "KDJ") m_currentIndicator = std::make_shared<KDJ>();
    else if (name == "RSI") m_currentIndicator = std::make_shared<RSI>();
    else if (name == "WR")  m_currentIndicator = std::make_shared<WR>();
    else if (name == "BOLL") m_currentIndicator = std::make_shared<BOLL>();
    else return;
    if (m_painter) m_painter->setSubIndicator(m_currentIndicator);
}

QVariantMap AppController::getStats(const QString& accountId) {
    QVariantMap map;
    auto stats = m_accountMgr->computeStats(accountId.toStdString());
    map["totalReturn"] = stats.totalReturn;
    map["maxDrawdown"] = stats.maxDrawdown;
    map["sharpeRatio"] = stats.sharpeRatio;
    map["winRate"] = stats.winRate;
    map["profitLossRatio"] = stats.profitLossRatio;
    map["totalTradeCount"] = stats.totalTradeCount;
    return map;
}

void AppController::liquidateAndStop() {
    if (!m_session || m_currentState.holdings <= 0) {
        stopTraining();
        return;
    }
    // Force sell all holdings at current price
    int lots = m_currentState.holdings / constants::LOT_SIZE;
    if (lots > 0) {
        TradeResult result = m_engine->sell(m_currentState, lots * constants::LOT_SIZE,
            m_session->getCurrentBar(), m_session->snapshot().dailyIndex,
            m_session->snapshot().stockCode, m_session->snapshot().currentPeriod,
            m_session->snapshot().board);
        if (result.success)
            m_accountMgr->updateAfterTrade(m_activeAccountId, result, TradeDirection::SELL,
                m_session->snapshot().dailyIndex);
    }
    stopTraining();
}

QVariantMap AppController::getStockStats(const QString& accountId) {
    QVariantMap result;
    auto q = m_db.getTradeRecords(accountId.toStdString());

    // Collect trades in order
    struct RawTrade { QString stockCode; QString dir; double price; int volume; };
    std::vector<RawTrade> allTrades;
    while (q.next()) {
        RawTrade t;
        t.stockCode = q.value("stock_code").toString();
        t.dir = q.value("direction").toString();
        t.price = q.value("price").toDouble();
        t.volume = q.value("volume").toInt();
        allTrades.push_back(t);
    }

    // Per-stock: count trades, compute P&L from BUY-SELL pairs
    struct StockAgg {
        int tradeCount = 0;
        int winCount = 0;
        int totalPairs = 0;
        double totalPnL = 0.0;
    };
    QMap<QString, StockAgg> aggs;

    for (auto& t : allTrades)
        aggs[t.stockCode].tradeCount++;

    // Match consecutive BUY-SELL pairs per stock
    for (auto it = aggs.begin(); it != aggs.end(); ++it) {
        StockAgg& agg = it.value();
        QString code = it.key();

        // Find buy-sell pairs for this stock
        const RawTrade* lastBuy = nullptr;
        for (auto& t : allTrades) {
            if (t.stockCode != code) continue;
            if (t.dir == "BUY") {
                lastBuy = &t;
            } else if (t.dir == "SELL" && lastBuy) {
                double pnl = (t.price - lastBuy->price)
                           * std::min(t.volume, lastBuy->volume);
                agg.totalPnL += pnl;
                if (pnl > 0) agg.winCount++;
                agg.totalPairs++;
                lastBuy = nullptr;
            }
        }
    }

    QVariantList stockList;
    for (auto it = aggs.begin(); it != aggs.end(); ++it) {
        const StockAgg& agg = it.value();
        QVariantMap sm;
        sm["stockCode"] = it.key();
        sm["tradeCount"] = agg.tradeCount;
        sm["totalPnL"] = agg.totalPnL;
        sm["winRate"] = agg.totalPairs > 0
            ? static_cast<double>(agg.winCount) / agg.totalPairs : 0.0;
        stockList.append(sm);
    }

    // Sort by trade count descending
    std::sort(stockList.begin(), stockList.end(), [](const QVariant& a, const QVariant& b) {
        return a.toMap()["tradeCount"].toInt() > b.toMap()["tradeCount"].toInt();
    });

    result["stocks"] = stockList;
    return result;
}

void AppController::saveConfig() {
    m_config.save(QCoreApplication::applicationDirPath().toStdString() + "/config.json");
}

QVariantMap AppController::getConfig() const {
    QVariantMap map;
    map["tdxDataPath"] = QString::fromStdString(m_config.tdxDataPath);
    map["trainingDays"] = m_config.trainingDays;
    map["excludeST"] = m_config.excludeST;
    map["excludeBJ"] = m_config.excludeBJ;
    map["excludeFunds"] = m_config.excludeFunds;
    return map;
}

void AppController::saveConfigValues(const QString& tdxPath, int trainingDays,
                                      bool excludeST, bool excludeBJ, bool excludeFunds) {
    m_config.tdxDataPath = tdxPath.toStdString();
    m_config.trainingDays = trainingDays;
    m_config.excludeST = excludeST;
    m_config.excludeBJ = excludeBJ;
    m_config.excludeFunds = excludeFunds;
    saveConfig();
}

// --- Property getters ---
QString AppController::activeAccountId() const {
    return QString::fromStdString(m_activeAccountId);
}
double AppController::availableCash() const { return m_currentState.cash; }
int AppController::holdings() const { return m_currentState.holdings; }
double AppController::costBasis() const { return m_currentState.costBasis; }

double AppController::floatingPnL() const {
    if (!m_session || m_currentState.holdings <= 0) return 0.0;
    double price = m_session->getCurrentBar().close;
    return (price - m_currentState.costBasis) / m_currentState.costBasis * 100.0;
}

double AppController::floatingPnLAmount() const {
    if (!m_session || m_currentState.holdings <= 0) return 0.0;
    double price = m_session->getCurrentBar().close;
    return (price - m_currentState.costBasis) * m_currentState.holdings;
}

double AppController::sessionPnL() const {
    if (!m_session) return 0.0;
    double totalAssets = m_currentState.cash;
    if (m_currentState.holdings > 0) {
        double price = m_session->getCurrentBar().close;
        totalAssets += price * m_currentState.holdings;
    }
    return totalAssets - m_sessionInitialTotalAssets;
}

double AppController::sessionPnLPct() const {
    if (!m_session || m_sessionInitialTotalAssets <= 0) return 0.0;
    return sessionPnL() / m_sessionInitialTotalAssets * 100.0;
}

bool AppController::canBuy() const {
    return m_session != nullptr && m_blindMode && m_currentState.cash > 0;
}
bool AppController::canSell() const {
    return m_currentState.holdings > 0 && m_blindMode;
}

int AppController::elapsedDays() const {
    return m_session ? m_session->snapshot().elapsedTradingDays : 0;
}
int AppController::totalDays() const {
    return m_session ? m_session->snapshot().totalTradingDays : 0;
}

QString AppController::revealInfo() const {
    if (m_blindMode || !m_session) return "训练中...";
    return QString::fromStdString(m_session->revealStock());
}

QString AppController::stockCode() const {
    if (m_blindMode) return "";
    if (m_session) return QString::fromStdString(m_session->snapshot().stockCode);
    return m_revealedStockCode;
}

QString AppController::stockName() const {
    if (m_blindMode) return "";
    if (m_session) return QString::fromStdString(m_session->snapshot().stockName);
    return m_revealedStockName;
}

QString AppController::latestBarDate() const {
    if (m_blindMode) return "";
    if (m_session) {
        const auto& bars = m_session->getVisibleBars();
        if (!bars.empty() && bars.back().date != 0) {
            uint32_t d = bars.back().date;
            return QString("%1-%2-%3")
                .arg(d / 10000, 4, 10, QChar('0'))
                .arg((d / 100) % 100, 2, 10, QChar('0'))
                .arg(d % 100, 2, 10, QChar('0'));
        }
        return "";
    }
    return m_revealedBarDate;
}

QString AppController::currentPrice() const {
    if (!m_session) return "--";
    return QString::number(m_session->getCurrentBar().close, 'f', 2);
}

double AppController::priceChange() const {
    if (!m_session || m_session->getVisibleBars().size() < 2) return 0;
    const auto& bars = m_session->getVisibleBars();
    double prev = bars[bars.size() - 2].close;
    double curr = bars.back().close;
    if (prev < 0.001) return 0;
    return (curr - prev) / prev * 100.0;
}

QString AppController::currentPeriodLabel() const {
    if (!m_session) return "日线";
    switch (m_session->snapshot().currentPeriod) {
        case KLinePeriod::WEEKLY: return "周线";
        case KLinePeriod::DAILY: return "日线";
        case KLinePeriod::MIN60: return "60分钟";
        case KLinePeriod::MIN30: return "30分钟";
        case KLinePeriod::MIN15: return "15分钟";
        case KLinePeriod::MIN5: return "5分钟";
        default: return "日线";
    }
}

QVariantList AppController::accountList() {
    QVariantList list;
    auto q = m_db.listAccounts();
    while (q.next()) {
        QVariantMap item;
        item["id"] = q.value("id").toString();
        item["name"] = q.value("name").toString();
        item["description"] = q.value("description").toString();
        // Calculate return for this account
        auto stats = m_accountMgr->computeStats(
            q.value("id").toString().toStdString());
        item["totalReturn"] = stats.totalReturn;
        list.append(item);
    }
    return list;
}

QVariantList AppController::recentTrades() {
    QVariantList list;
    for (const auto& t : m_recentTrades) {
        QVariantMap item;
        item["dir"] = t.dir == TradeDirection::BUY ? "BUY" : "SELL";
        item["price"] = t.price;
        item["volume"] = t.volume;
        item["period"] = static_cast<int>(t.period);
        list.append(item);
    }
    return list;
}
