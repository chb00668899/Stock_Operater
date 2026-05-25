#include <QtTest>
#include "engine/account_manager.h"
#include "db/database.h"

class TestAccount : public QObject {
    Q_OBJECT
private slots:
    void testCreateAndDelete() {
        Database db(":memory:");
        QVERIFY(db.open());
        AccountManager mgr(db);
        std::string id = mgr.createAccount("test_account", "test strategy desc");
        QVERIFY(!id.empty());

        AccountState state;
        QVERIFY(mgr.getAccountState(id, state));
        QCOMPARE(state.cash, 2000000.0);
        QCOMPARE(state.holdings, 0);

        QVERIFY(mgr.deleteAccount(id));
        QVERIFY(!mgr.getAccountState(id, state));
    }

    void testUpdateAfterTrade() {
        Database db(":memory:");
        QVERIFY(db.open());
        AccountManager mgr(db);
        std::string id = mgr.createAccount("trade_test");

        // Simulate a successful buy
        TradeResult buyResult;
        buyResult.success = true;
        buyResult.record.dir = TradeDirection::BUY;
        buyResult.record.price = 10.0;
        buyResult.record.volume = 1000;
        buyResult.record.commission = 5.0;
        buyResult.record.stampTax = 0.0;
        buyResult.record.stockCode = "600001";
        buyResult.record.period = KLinePeriod::DAILY;

        bool ok = mgr.updateAfterTrade(id, buyResult, TradeDirection::BUY, 0);
        QVERIFY(ok);

        AccountState state;
        QVERIFY(mgr.getAccountState(id, state));
        QCOMPARE(state.holdings, 1000);
        QVERIFY(state.cash < 2000000.0);
    }

    void testStats() {
        Database db(":memory:");
        QVERIFY(db.open());
        AccountManager mgr(db);
        std::string id = mgr.createAccount("stats_test");

        // Buy
        TradeResult buy;
        buy.success = true;
        buy.record.dir = TradeDirection::BUY;
        buy.record.price = 10.0;
        buy.record.volume = 1000;
        buy.record.commission = 5.0;
        buy.record.stampTax = 0.0;
        buy.record.stockCode = "600001";
        buy.record.period = KLinePeriod::DAILY;
        mgr.updateAfterTrade(id, buy, TradeDirection::BUY, 0);

        // Sell (profitable)
        TradeResult sell;
        sell.success = true;
        sell.record.dir = TradeDirection::SELL;
        sell.record.price = 12.0;
        sell.record.volume = 1000;
        sell.record.commission = 5.0;
        sell.record.stampTax = 12.0;
        sell.record.stockCode = "600001";
        sell.record.period = KLinePeriod::DAILY;
        mgr.updateAfterTrade(id, sell, TradeDirection::SELL, 1);

        auto stats = mgr.computeStats(id);
        QCOMPARE(stats.totalTradeCount, 2);
        QVERIFY(stats.winRate > 0.99);
        QVERIFY(stats.totalReturn > 0.0);
    }

    void testMultipleAccounts() {
        Database db(":memory:");
        QVERIFY(db.open());
        AccountManager mgr(db);

        std::string id1 = mgr.createAccount("Account A", "Aggressive strategy");
        std::string id2 = mgr.createAccount("Account B", "Conservative strategy");

        QVERIFY(id1 != id2);
        QVERIFY(!id1.empty());
        QVERIFY(!id2.empty());
    }
};

QTEST_MAIN(TestAccount)
#include "test_account.moc"
