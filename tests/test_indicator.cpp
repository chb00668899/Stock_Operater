#include <QtTest>
#include "indicator/ma.h"
#include "indicator/macd.h"
#include "indicator/kdj.h"
#include "indicator/rsi.h"
#include "indicator/wr.h"
#include "indicator/boll.h"

class TestIndicator : public QObject {
    Q_OBJECT
private slots:
    void testMA() {
        std::vector<KLineBar> bars(30);
        for (int i = 0; i < 30; ++i)
            bars[i].close = 10.0 + i;

        MA ma({5, 10, 20});
        auto out = ma.compute(bars);
        QCOMPARE(out.lines.size(), 3);
        QVERIFY(std::abs(out.lines[0].values.back() - 28.0) < 0.01);
    }

    void testMACD() {
        std::vector<KLineBar> bars(50);
        for (int i = 0; i < 50; ++i)
            bars[i].close = 50.0 + std::sin(i * 0.3) * 5.0;

        MACD macd;
        auto out = macd.compute(bars);
        QCOMPARE(out.lines.size(), 2);
        QCOMPARE(out.histogram.size(), bars.size());
    }

    void testKDJ() {
        std::vector<KLineBar> bars(20);
        for (int i = 0; i < 20; ++i) {
            bars[i].close = 10.0 + i * 0.1;
            bars[i].high = bars[i].close + 0.5;
            bars[i].low = bars[i].close - 0.3;
        }
        KDJ kdj;
        auto out = kdj.compute(bars);
        QCOMPARE(out.lines.size(), 3);
        QCOMPARE(out.yMin, 0.0);
        QCOMPARE(out.yMax, 100.0);
    }

    void testRSI() {
        std::vector<KLineBar> bars(40);
        for (int i = 0; i < 40; ++i)
            bars[i].close = 100.0 + i * 0.5;

        RSI rsi;
        auto out = rsi.compute(bars);
        QCOMPARE(out.lines.size(), 3);
    }

    void testWR() {
        std::vector<KLineBar> bars(15);
        for (int i = 0; i < 15; ++i) {
            bars[i].close = 20.0 + i;
            bars[i].high = bars[i].close + 2;
            bars[i].low = bars[i].close - 1;
        }
        WR wr;
        auto out = wr.compute(bars);
        QCOMPARE(out.lines.size(), 2);
    }

    void testBOLL() {
        std::vector<KLineBar> bars(30);
        for (int i = 0; i < 30; ++i)
            bars[i].close = 50.0 + std::sin(i * 0.5) * 5.0;

        BOLL boll;
        auto out = boll.compute(bars);
        QCOMPARE(out.lines.size(), 3);
        int last = static_cast<int>(bars.size()) - 1;
        QVERIFY(out.lines[0].values[last] > out.lines[1].values[last]);
        QVERIFY(out.lines[2].values[last] < out.lines[1].values[last]);
    }

    void testEmptyBars() {
        std::vector<KLineBar> empty;
        MACD macd;
        auto out = macd.compute(empty);
        QVERIFY(out.lines.empty());
    }
};

QTEST_MAIN(TestIndicator)
#include "test_indicator.moc"
