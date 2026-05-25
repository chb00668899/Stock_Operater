#include "training_session.h"
#include "data/bar_merger.h"
#include "utils/constants.h"
#include <algorithm>
#include <random>

TrainingSession::TrainingSession(const AppConfig& config, KLineCache& cache)
    : m_config(config)
    , m_cache(cache)
    , m_reader(config.tdxDataPath)
    , m_minuteReader(config.tdxDataPath)
    , m_selector(config.tdxDataPath) {}

int TrainingSession::periodToMinutes(KLinePeriod p) {
    switch (p) {
        case KLinePeriod::MIN5:  return 5;
        case KLinePeriod::MIN15: return 15;
        case KLinePeriod::MIN30: return 30;
        case KLinePeriod::MIN60: return 60;
        case KLinePeriod::DAILY: return 240;
        case KLinePeriod::WEEKLY: return 1200;
        default: return 1;
    }
}

void TrainingSession::loadAllLevels(const std::string& market,
                                     const std::string& code) {
    CacheKey dailyKey{market, code, KLinePeriod::DAILY};
    auto* cached = m_cache.get(dailyKey);
    if (cached) {
        m_dataDaily = *cached;
    } else {
        m_dataDaily = m_reader.readDaily(market, code);
        if (!m_dataDaily.empty())
            m_cache.put(dailyKey, m_dataDaily);
    }

    CacheKey minKey{market, code, KLinePeriod::MIN1};
    auto* minCached = m_cache.get(minKey);
    if (minCached) {
        m_dataMin1 = *minCached;
    } else {
        m_dataMin1 = m_minuteReader.readMin1(market, code);
        if (!m_dataMin1.empty())
            m_cache.put(minKey, m_dataMin1);
    }

    computeMinuteAlignment();
}

void TrainingSession::computeMinuteAlignment() {
    m_dataMin1Daily.clear();
    m_minDailyOffset = 0;
    if (m_dataMin1.empty() || m_dataDaily.empty()) return;

    // Merge 1-minute data to daily level
    m_dataMin1Daily = BarMerger::merge(m_dataMin1,
        constants::TRADING_MINUTES_PER_DAY,
        constants::TRADING_MINUTES_PER_DAY);
    if (m_dataMin1Daily.empty()) return;

    // Align by matching closing prices: find where min1Daily[-1] matches daily[?]
    double targetClose = m_dataDaily.back().close;
    int bestMatch = -1;
    double bestDiff = 1e9;

    // Search last 30 bars of daily data for a match with min1Daily's last bar
    int searchStart = std::max(0, (int)m_dataDaily.size() - 30);
    for (int i = (int)m_dataDaily.size() - 1; i >= searchStart; --i) {
        double diff = std::abs(m_dataDaily[i].close - targetClose);
        if (diff < bestDiff) {
            bestDiff = diff;
            bestMatch = i;
        }
    }
    // min1Daily's last close matches daily[bestMatch], but it should match daily.back()
    // If bestMatch != daily.size()-1, we need to extend the search
    // Actually: compare min1Daily's last close with daily's candidates
    double min1LastClose = m_dataMin1Daily.back().close;
    bestMatch = -1; bestDiff = 1e9;
    for (int i = (int)m_dataDaily.size() - 1; i >= searchStart; --i) {
        double diff = std::abs(m_dataDaily[i].close - min1LastClose);
        if (diff < bestDiff) {
            bestDiff = diff;
            bestMatch = i;
        }
    }

    // offsetDays = how many daily bars exist BEFORE minute data starts
    // daily[bestMatch] corresponds to min1Daily.last()
    // So daily.size() - 1 - bestMatch daily bars come after the minute data's last day
    // Minute data covers days: bestMatch - (min1Daily.size() - 1) through bestMatch
    m_minDailyOffset = std::max(0,
        (int)m_dataDaily.size() - (int)m_dataMin1Daily.size()
        - ((int)m_dataDaily.size() - 1 - bestMatch));
}

bool TrainingSession::initialize(int trainingDays) {
    auto [market, code] = m_selector.pickRandom(
        m_config.excludeST, m_config.excludeBJ, m_config.excludeFunds);

    loadAllLevels(market, code);
    if (m_dataDaily.empty()) return false;

    // Limit history to 5 years (≈ 1250 trading days)
    int maxHistory = 250 * constants::MAX_HISTORY_YEARS;

    // Determine random start point
    int minStart = std::max(1, maxHistory > 0
        ? static_cast<int>(m_dataDaily.size()) - maxHistory : 1);
    int maxStart = static_cast<int>(m_dataDaily.size()) - trainingDays - 1;
    if (maxStart < minStart || maxStart < 1) return false;

    std::random_device rd;
    std::mt19937 gen(rd());
    int startIdx = std::uniform_int_distribution<int>(
        std::max(1, minStart), maxStart)(gen);

    m_snapshot.stockCode = code;
    m_snapshot.market = market;
    m_snapshot.board = TdxReader::classifyBoard(code);
    m_snapshot.currentPeriod = KLinePeriod::DAILY;
    m_snapshot.dailyIndex = startIdx;
    m_snapshot.intradayIndex = 0;
    m_snapshot.totalTradingDays = trainingDays;
    m_snapshot.elapsedTradingDays = 0;
    m_snapshot.state = TrainingState::ACTIVE;

    rebuildVisibleBars();
    return true;
}

void TrainingSession::rebuildVisibleBars() {
    // Build visible data based on current period and dailyIndex
    m_data.clear();

    if (m_snapshot.currentPeriod == KLinePeriod::DAILY) {
        // Show all history up to current daily index (inclusive)
        m_data.assign(m_dataDaily.begin(),
                      m_dataDaily.begin() + m_snapshot.dailyIndex + 1);
    } else if (m_snapshot.currentPeriod == KLinePeriod::WEEKLY) {
        auto weekly = BarMerger::toWeekly(m_dataDaily);
        int weekIdx = m_snapshot.dailyIndex / 5;
        if (weekIdx >= static_cast<int>(weekly.size()))
            weekIdx = static_cast<int>(weekly.size()) - 1;
        m_data.assign(weekly.begin(), weekly.begin() + weekIdx + 1);
    } else {
        // Minute-level: use real minute data with proper alignment
        int factor = periodToMinutes(m_snapshot.currentPeriod);
        int barsPerDay = constants::TRADING_MINUTES_PER_DAY / factor;

        // Build visible bars: history days as daily bars + aligned minute bars
        m_data.clear();
        int totalDays = m_snapshot.dailyIndex + 1;

        for (int d = 0; d < totalDays; ++d) {
            int alignedDay = d - m_minDailyOffset;
            if (alignedDay < 0 || m_dataMin1Daily.empty()) {
                // Before minute data starts: expand daily bar into barsPerDay copies
                for (int m = 0; m < barsPerDay; ++m)
                    m_data.push_back(m_dataDaily[d]);
            } else if (alignedDay < static_cast<int>(m_dataMin1Daily.size())) {
                // Within minute data range: use real minute bars
                size_t base = static_cast<size_t>(alignedDay)
                    * constants::TRADING_MINUTES_PER_DAY;
                auto mergedDay = BarMerger::merge(
                    std::vector<KLineBar>(
                        m_dataMin1.begin() + base,
                        m_dataMin1.begin() + base + constants::TRADING_MINUTES_PER_DAY),
                    factor, constants::TRADING_MINUTES_PER_DAY);
                for (const auto& bar : mergedDay)
                    m_data.push_back(bar);
            } else {
                // Past minute data range: expand daily bar
                for (int m = 0; m < barsPerDay; ++m)
                    m_data.push_back(m_dataDaily[d]);
            }
        }
        // Trim to intradayIndex if on current day
        size_t expectedSize = static_cast<size_t>(totalDays - 1) * barsPerDay
                              + m_snapshot.intradayIndex + 1;
        if (expectedSize < m_data.size())
            m_data.resize(expectedSize);
    }

    m_snapshot.visibleBars = m_data.size();
    if (!m_data.empty())
        m_snapshot.currentPrice = m_data.back().close;
}

bool TrainingSession::advance() {
    if (m_snapshot.state != TrainingState::ACTIVE) return false;

    if (m_snapshot.currentPeriod == KLinePeriod::DAILY ||
        m_snapshot.currentPeriod == KLinePeriod::WEEKLY) {
        m_snapshot.dailyIndex++;
        m_snapshot.elapsedTradingDays++;
    } else {
        // Minute-level: advance one synthetic bar, cross day boundary when needed
        int factor = periodToMinutes(m_snapshot.currentPeriod);
        int barsPerDay = constants::TRADING_MINUTES_PER_DAY / factor;
        m_snapshot.intradayIndex++;
        if (m_snapshot.intradayIndex >= barsPerDay) {
            m_snapshot.intradayIndex = 0;
            m_snapshot.dailyIndex++;
            m_snapshot.elapsedTradingDays++;
        }
    }

    rebuildVisibleBars();

    if (m_snapshot.elapsedTradingDays >= m_snapshot.totalTradingDays) {
        m_snapshot.state = TrainingState::FINISHED;
        if (m_onFinished) m_onFinished();
    }
    return true;
}

bool TrainingSession::switchPeriod(KLinePeriod newPeriod) {
    if (newPeriod != m_snapshot.currentPeriod) {
        m_snapshot.currentPeriod = newPeriod;
        m_snapshot.intradayIndex = 0;  // reset to start of current day
        rebuildVisibleBars();
    }
    return true;
}

const std::vector<KLineBar>& TrainingSession::getVisibleBars() const {
    return m_data;
}

const KLineBar& TrainingSession::getCurrentBar() const {
    static KLineBar empty;
    if (m_data.empty()) { empty = KLineBar{}; return empty; }
    return m_data.back();
}

const KLineBar& TrainingSession::getPrevBar() const {
    static KLineBar empty;
    if (m_data.size() < 2) { empty = KLineBar{}; return empty; }
    return m_data[m_data.size() - 2];
}

std::string TrainingSession::revealStock() const {
    return m_snapshot.market + m_snapshot.stockCode;
}
