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

    int M = static_cast<int>(m_dataMin1Daily.size());
    int D = static_cast<int>(m_dataDaily.size());
    if (M >= D) { m_minDailyOffset = 0; return; }

    // Slide minute-daily window across daily data, match closes to find best alignment
    int maxSlide = D - M;
    double bestScore = 1e18;
    int bestSlide = 0;
    int cmpCount = std::min(M, 30);  // compare at most 30 days

    for (int slide = 0; slide <= maxSlide; ++slide) {
        double score = 0;
        for (int i = 0; i < cmpCount; ++i) {
            double diff = m_dataDaily[slide + i].close - m_dataMin1Daily[i].close;
            score += diff * diff;
        }
        if (score < bestScore) {
            bestScore = score;
            bestSlide = slide;
        }
    }
    m_minDailyOffset = bestSlide;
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
        // Minute-level: use real 1-minute data, merged to target period
        int factor = periodToMinutes(m_snapshot.currentPeriod);
        int barsPerDay = constants::TRADING_MINUTES_PER_DAY / factor;

        // Merge ALL real minute data to target period at once
        auto merged = BarMerger::merge(m_dataMin1, factor,
                                        constants::TRADING_MINUTES_PER_DAY);

        int alignedDay = m_snapshot.dailyIndex - m_minDailyOffset;
        int visibleIdx;

        if (alignedDay < 0) {
            // Current daily index is before minute data starts:
            // fill with daily bars expanded, then add merged minute data
            m_data.clear();
            int daysBeforeMin = m_snapshot.dailyIndex + 1;
            for (int d = 0; d < daysBeforeMin; ++d) {
                for (int m = 0; m < barsPerDay; ++m)
                    m_data.push_back(m_dataDaily[d]);
            }
        } else {
            int mergedBars = static_cast<int>(merged.size());
            int minBars = static_cast<int>(m_dataMin1Daily.size()) * barsPerDay;
            visibleIdx = alignedDay * barsPerDay + m_snapshot.intradayIndex;
            if (visibleIdx >= minBars) visibleIdx = minBars - 1;
            if (visibleIdx < 0) visibleIdx = 0;

            // History before minute data: expand daily bars
            m_data.clear();
            if (m_minDailyOffset > 0) {
                int histDays = std::min(m_snapshot.dailyIndex + 1, m_minDailyOffset);
                for (int d = 0; d < histDays; ++d)
                    for (int m = 0; m < barsPerDay; ++m)
                        m_data.push_back(m_dataDaily[d]);
            }
            // Real minute bars
            if (visibleIdx < mergedBars)
                m_data.insert(m_data.end(),
                    merged.begin(), merged.begin() + visibleIdx + 1);
        }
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
