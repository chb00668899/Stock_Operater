#pragma once
#include "data/kline_bar.h"
#include "data/kline_cache.h"
#include "data/tdx_reader.h"
#include "data/tdx_minute_reader.h"
#include "utils/config.h"
#include "utils/random.h"
#include <string>
#include <vector>
#include <functional>

enum class TrainingState {
    IDLE,
    ACTIVE,
    FINISHED
};

struct TrainingStateSnapshot {
    TrainingState state = TrainingState::IDLE;
    std::string stockCode;
    std::string stockName;
    std::string market;
    BoardType board = BoardType::MAIN_BOARD;
    KLinePeriod currentPeriod = KLinePeriod::DAILY;
    int dailyIndex = 0;          // current daily K-line index
    int intradayIndex = 0;       // intraday offset (for minute levels)
    int totalTradingDays = 0;
    int elapsedTradingDays = 0;
    size_t visibleBars = 0;
    double currentPrice = 0.0;
};

class TrainingSession {
public:
    TrainingSession(const AppConfig& config, KLineCache& cache);

    // Initialize a training session with specified trading days
    bool initialize(int trainingDays);

    // Advance one K-line bar at the current period
    bool advance();

    // Switch to a different period
    bool switchPeriod(KLinePeriod newPeriod);

    // Get visible bars for current period (for rendering)
    const std::vector<KLineBar>& getVisibleBars() const;

    // Get current (latest visible) bar
    const KLineBar& getCurrentBar() const;

    // Get previous bar (for limit up/down checks)
    const KLineBar& getPrevBar() const;

    // Reveal stock info after training
    std::string revealStock() const;

    // State snapshot
    const TrainingStateSnapshot& snapshot() const { return m_snapshot; }

    // Training finished callback
    using FinishCallback = std::function<void()>;
    void onFinished(FinishCallback cb) { m_onFinished = cb; }

private:
    AppConfig m_config;
    KLineCache& m_cache;
    TdxReader m_reader;
    TdxMinuteReader m_minuteReader;
    StockSelector m_selector;
    TrainingStateSnapshot m_snapshot;
    FinishCallback m_onFinished;

    std::vector<KLineBar> m_data;         // current period bars (visible window)
    std::vector<KLineBar> m_dataDaily;    // full daily bars
    std::vector<KLineBar> m_dataMin5;     // full 5-minute bars (native lc5 from fzline/)
    std::vector<KLineBar> m_dataMin5Daily; // 5-min data merged to daily level
    int m_minDailyOffset = 0;              // daily bars ahead of minute data start

    void loadAllLevels(const std::string& market, const std::string& code);
    void rebuildVisibleBars();
    void computeMinuteAlignment();
    static int periodToMinutes(KLinePeriod p);
};
