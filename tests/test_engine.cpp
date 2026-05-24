#include <QtTest>
#include "engine/trading_engine.h"

class TestEngine : public QObject {
    Q_OBJECT
private slots:
    void testBuySuccess() {
        TradingEngine engine;
        AccountState state{100000.0, 0, 0.0, -1};
        KLineBar bar;
        bar.close = 10.0;

        auto result = engine.buy(state, 1000, bar, 0, "600001",
                                  KLinePeriod::DAILY);
        QVERIFY(result.success);
        QCOMPARE(result.record.price, 10.0);
        QCOMPARE(result.record.volume, 1000);
    }

    void testBuyInsufficientCash() {
        TradingEngine engine;
        AccountState state{500.0, 0, 0.0, -1};
        KLineBar bar;
        bar.close = 100.0;

        auto result = engine.buy(state, 100, bar, 0, "600001",
                                  KLinePeriod::DAILY);
        QVERIFY(!result.success);
        QString err = QString::fromStdString(result.errorMessage);
        QVERIFY(err.contains("资金"));
    }

    void testSellWithNoHoldings() {
        TradingEngine engine;
        AccountState state{100000.0, 0, 0.0, -1};
        KLineBar bar;
        bar.close = 10.0;

        auto result = engine.sell(state, 100, bar, 0, "600001",
                                   KLinePeriod::DAILY);
        QVERIFY(!result.success);
    }

    void testSellT1Violation() {
        TradingEngine engine;
        AccountState state{100000.0, 500, 10.0, 5};
        KLineBar bar;
        bar.close = 12.0;

        auto result = engine.sell(state, 100, bar, 5, "600001",
                                   KLinePeriod::DAILY);
        QVERIFY(!result.success);
        QString err = QString::fromStdString(result.errorMessage);
        QVERIFY(err.contains("T+1"));
    }

    void testSellT1Allowed() {
        TradingEngine engine;
        AccountState state{100000.0, 500, 10.0, 3};
        KLineBar bar;
        bar.close = 12.0;

        auto result = engine.sell(state, 100, bar, 5, "600001",
                                   KLinePeriod::DAILY);
        QVERIFY(result.success);
    }

    void testLimitUpRejectBuy() {
        KLineBar prev, curr;
        prev.close = 10.0;
        curr.close = 11.0;

        QVERIFY(TradingEngine::isLimitUp(prev, curr, BoardType::MAIN_BOARD));
    }

    void testLimitDownRejectSell() {
        KLineBar prev, curr;
        prev.close = 10.0;
        curr.close = 9.0;

        QVERIFY(TradingEngine::isLimitDown(prev, curr, BoardType::MAIN_BOARD));
    }

    void testCalcBuyVolume() {
        int vol = TradingEngine::calcBuyVolume(50000.0, 10.0, 1.0);
        QCOMPARE(vol, 5000);

        vol = TradingEngine::calcBuyVolume(50000.0, 10.0, 0.5);
        QCOMPARE(vol, 2500);

        vol = TradingEngine::calcBuyVolume(50000.0, 10.0, 0.2);
        QCOMPARE(vol, 1000);
    }

    void testCommission() {
        double comm = TradingEngine::calcCommission(5000.0);
        QVERIFY(comm >= 5.0);

        double commLarge = TradingEngine::calcCommission(1000000.0);
        QVERIFY(std::abs(commLarge - 250.0) < 0.01);
    }

    void testStampTaxSellOnly() {
        double taxBuy = TradingEngine::calcStampTax(10000.0, TradeDirection::BUY);
        QCOMPARE(taxBuy, 0.0);

        double taxSell = TradingEngine::calcStampTax(10000.0, TradeDirection::SELL);
        QCOMPARE(taxSell, 10.0);
    }
};

QTEST_MAIN(TestEngine)
#include "test_engine.moc"
