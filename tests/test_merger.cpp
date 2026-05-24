#include <QtTest>
#include "data/bar_merger.h"
#include "data/kline_cache.h"

class TestMerger : public QObject {
    Q_OBJECT
private slots:
    void testMerge5Min() {
        // Construct 10 1-minute bars (simulating 1 trading day with 10 bars)
        std::vector<KLineBar> source;
        for (int i = 0; i < 10; ++i) {
            KLineBar bar;
            bar.open = 10.0 + i * 0.01;
            bar.high = bar.open + 0.05;
            bar.low  = bar.open - 0.02;
            bar.close = bar.open + 0.02;
            bar.volume = 100.0;
            bar.amount = bar.volume * bar.open;
            source.push_back(bar);
        }

        auto merged = BarMerger::merge(source, 5, 10);
        QCOMPARE(merged.size(), 2);

        // Group 0: open=bar[0].open, close=bar[4].close
        QCOMPARE(merged[0].open, 10.0);
        QCOMPARE(merged[0].close, 10.06);
        QVERIFY(merged[0].volume == 500.0);
    }

    void testWeekly() {
        std::vector<KLineBar> daily(10);
        for (int i = 0; i < 10; ++i) {
            daily[i].open = 50.0 + i;
            daily[i].close = daily[i].open + 1;
            daily[i].high = daily[i].close + 0.5;
            daily[i].low = daily[i].open - 0.3;
            daily[i].volume = 1000;
        }
        auto weekly = BarMerger::toWeekly(daily);
        QCOMPARE(weekly.size(), 2);
        QCOMPARE(weekly[0].open, 50.0);
        QCOMPARE(weekly[0].close, 55.0); // daily[4].close
        QCOMPARE(weekly[1].open, 55.0);
        QCOMPARE(weekly[1].close, 60.0); // daily[9].close
    }

    void testMergeRespectsDayBoundary() {
        // 240 bars per day × 2 days, merge factor 60 → 4 groups/day
        std::vector<KLineBar> source(480);
        for (int i = 0; i < 480; ++i) {
            source[i].open = source[i].high = source[i].low = source[i].close = 10.0;
            source[i].volume = 100;
        }
        auto merged = BarMerger::merge(source, 60, 240);
        QCOMPARE(merged.size(), 8); // 2 days × 4 groups
    }

    void testCachePutAndGet() {
        KLineCache cache(10);
        CacheKey key{"sh", "000001", KLinePeriod::DAILY};
        std::vector<KLineBar> bars(10);
        for (int i = 0; i < 10; ++i) bars[i].close = 10.0 + i;

        cache.put(key, bars);
        QCOMPARE(cache.size(), 1);

        auto* cached = cache.get(key);
        QVERIFY(cached != nullptr);
        QCOMPARE(cached->size(), 10);
        QCOMPARE((*cached)[5].close, 15.0);
    }

    void testCacheEviction() {
        KLineCache cache(3);
        for (int i = 0; i < 5; ++i) {
            CacheKey key{"sh", "00000" + std::to_string(i), KLinePeriod::DAILY};
            cache.put(key, {});
        }
        QVERIFY(cache.size() <= 3);
    }

    void testCacheMiss() {
        KLineCache cache(10);
        CacheKey key{"sh", "nonexistent", KLinePeriod::DAILY};
        auto* cached = cache.get(key);
        QVERIFY(cached == nullptr);
    }
};

QTEST_MAIN(TestMerger)
#include "test_merger.moc"
