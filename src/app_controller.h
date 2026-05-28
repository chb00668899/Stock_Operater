#pragma once
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <memory>
#include "engine/training_session.h"
#include "engine/trading_engine.h"
#include "engine/account_manager.h"
#include "db/database.h"
#include "data/kline_cache.h"
#include "indicator/ma.h"
#include "indicator/macd.h"
#include "renderer/kline_painter.h"
#include "utils/config.h"

class AppController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString activeAccountId READ activeAccountId NOTIFY accountChanged)
    Q_PROPERTY(int holdings READ holdings NOTIFY stateChanged)
    Q_PROPERTY(double availableCash READ availableCash NOTIFY stateChanged)
    Q_PROPERTY(double costBasis READ costBasis NOTIFY stateChanged)
    Q_PROPERTY(double floatingPnL READ floatingPnL NOTIFY stateChanged)
    Q_PROPERTY(double floatingPnLAmount READ floatingPnLAmount NOTIFY stateChanged)
    Q_PROPERTY(double sessionPnL READ sessionPnL NOTIFY stateChanged)
    Q_PROPERTY(double sessionPnLPct READ sessionPnLPct NOTIFY stateChanged)
    Q_PROPERTY(bool canBuy READ canBuy NOTIFY stateChanged)
    Q_PROPERTY(bool canSell READ canSell NOTIFY stateChanged)
    Q_PROPERTY(int pendingLots READ pendingLots NOTIFY stateChanged)
    // Training state properties
    Q_PROPERTY(bool blindMode READ blindMode NOTIFY blindModeChanged)
    Q_PROPERTY(bool trainingActive READ trainingActive NOTIFY trainingActiveChanged)
    Q_PROPERTY(QString currentPrice READ currentPrice NOTIFY stateChanged)
    Q_PROPERTY(double priceChange READ priceChange NOTIFY stateChanged)
    Q_PROPERTY(QString currentPeriodLabel READ currentPeriodLabel NOTIFY stateChanged)
    Q_PROPERTY(int elapsedDays READ elapsedDays NOTIFY stateChanged)
    Q_PROPERTY(int totalDays READ totalDays NOTIFY stateChanged)
    Q_PROPERTY(QString revealInfo READ revealInfo NOTIFY revealChanged)
    Q_PROPERTY(QString stockCode READ stockCode NOTIFY revealChanged)
    Q_PROPERTY(QString stockName READ stockName NOTIFY revealChanged)
    Q_PROPERTY(QString latestBarDate READ latestBarDate NOTIFY stateChanged)
    // Account list
    Q_PROPERTY(QVariantList accountList READ accountList NOTIFY accountsChanged)
    // Recent trades list
    Q_PROPERTY(QVariantList recentTrades READ recentTrades NOTIFY tradesChanged)

public:
    explicit AppController(QObject* parent = nullptr);
    bool initialize();

    // Property getters
    QString activeAccountId() const;
    int holdings() const;
    double availableCash() const;
    double costBasis() const;
    double floatingPnL() const;
    double floatingPnLAmount() const;
    double sessionPnL() const;
    double sessionPnLPct() const;
    bool canBuy() const;
    bool canSell() const;
    int pendingLots() const { return m_pendingLots; }
    bool blindMode() const { return m_blindMode; }
    bool trainingActive() const { return m_session != nullptr && m_blindMode; }
    QString currentPrice() const;
    double priceChange() const;
    QString currentPeriodLabel() const;
    int elapsedDays() const;
    int totalDays() const;
    QString revealInfo() const;
    QString stockCode() const;
    QString stockName() const;
    QString latestBarDate() const;
    QVariantList accountList();
    QVariantList recentTrades();

    // QML invokable methods
    Q_INVOKABLE void startTraining(int days);
    Q_INVOKABLE void stopTraining();
    Q_INVOKABLE void advance();
    Q_INVOKABLE void switchPeriod(const QString& periodName);
    Q_INVOKABLE void executeTrade(const QString& dir, int lots);
    Q_INVOKABLE void calcFraction(double fraction, bool isBuy);
    Q_INVOKABLE int pendingShares() const { return m_pendingLots * 100; }
    Q_INVOKABLE void createAccount(const QString& name, const QString& desc);
    Q_INVOKABLE void deleteAccount(const QString& id);
    Q_INVOKABLE void selectAccount(const QString& id);
    Q_INVOKABLE void selectAccount(int index);
    Q_INVOKABLE void toggleMAPeriod(int period);
    Q_INVOKABLE void selectIndicator(const QString& name);
    Q_INVOKABLE QVariantMap getStats(const QString& accountId);
    Q_INVOKABLE void liquidateAndStop();
    Q_INVOKABLE QVariantMap getStockStats(const QString& accountId);
    Q_INVOKABLE void saveConfig();
    Q_INVOKABLE QVariantMap getConfig() const;
    Q_INVOKABLE void saveConfigValues(const QString& tdxPath, int trainingDays,
                                       bool excludeST, bool excludeBJ, bool excludeFunds);
    Q_INVOKABLE void bindPainter(KLinePainter* painter);

    // Access to painter for QML binding
    KLinePainter* painter() { return m_painter; }

signals:
    void accountChanged();
    void stateChanged();
    void accountsChanged();
    void blindModeChanged();
    void trainingActiveChanged();
    void revealChanged();
    void tradesChanged();
    void trainingFinished();
    void errorOccurred(const QString& message);

private:
    AppConfig m_config;
    Database m_db;
    KLineCache m_cache;
    std::unique_ptr<AccountManager> m_accountMgr;
    std::unique_ptr<TradingEngine> m_engine;
    std::unique_ptr<TrainingSession> m_session;
    KLinePainter* m_painter = nullptr;
    std::vector<int> m_activeMAPeriods = {5, 10, 20, 60, 250};
    std::shared_ptr<MA> m_ma;
    std::shared_ptr<TechnicalIndicator> m_currentIndicator;
    std::string m_activeAccountId;
    AccountState m_currentState;
    bool m_blindMode = true;
    std::vector<TradeRecord> m_recentTrades;
    int m_pendingLots = 0;
    double m_sessionInitialTotalAssets = 0.0;
    double m_sessionPnL = 0.0;
    QString m_revealedStockCode;
    QString m_revealedStockName;
    QString m_revealedBarDate;

    void updateState();
    void refreshPainterData();
    static KLinePeriod periodFromString(const QString& s);
};
