# 股票操盘手训练软件 — 实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Tasks use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 构建一个基于通达信本地K线数据的盲训练股票操盘模拟软件，C++ Qt6桌面应用，零网络依赖。

**Architecture:** 四层架构 — 数据层(TDX二进制读取+K线合成) → 引擎层(交易引擎+训练会话+帐户管理) → 指标层(MA/MACD/KDJ/RSI/WR/BOLL) → UI层(QML+QPainter自绘K线)。数据层用mmap直接读TDX文件，引擎层仿真A股T+1/涨跌停规则，UI层三图布局(K线主图+成交量+指标副图)。

**Tech Stack:** C++17, Qt 6.5+ (Core/Quick/Qml/Sql), SQLite3, CMake 3.20+, vcpkg

---

## Phase 1: 项目骨架搭建

### Task 1.1: CMake项目与vcpkg依赖配置

**Files:**
- Create: `f:/stock_operater/CMakeLists.txt`
- Create: `f:/stock_operater/vcpkg.json`

- [ ] **Step 1: 创建 vcpkg.json 清单文件**

```json
{
    "name": "stock-trainer",
    "version": "0.1.0",
    "dependencies": [
        "qtbase",
        "qtdeclarative",
        "qtsql",
        "qt5compat"
    ]
}
```

- [ ] **Step 2: 创建顶层 CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.20)
project(StockTrainer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Quick Qml Sql Widgets)
find_package(SQLite3 REQUIRED)

add_subdirectory(src)
add_subdirectory(tests)
```

- [ ] **Step 3: 创建 src/CMakeLists.txt**

```cmake
qt_add_executable(StockTrainer
    main.cpp
    data/tdx_reader.cpp
    data/tdx_minute_reader.cpp
    data/kline_cache.cpp
    data/bar_merger.cpp
    engine/trading_engine.cpp
    engine/training_session.cpp
    engine/account_manager.cpp
    indicator/macd.cpp
    indicator/kdj.cpp
    indicator/rsi.cpp
    indicator/wr.cpp
    indicator/boll.cpp
    indicator/ma.cpp
    db/database.cpp
    renderer/kline_painter.cpp
    utils/config.cpp
    utils/random.cpp
)

target_include_directories(StockTrainer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(StockTrainer PRIVATE
    Qt6::Core Qt6::Quick Qt6::Qml Qt6::Sql Qt6::Widgets
    SQLite::SQLite3
)

qt_add_qml_module(StockTrainer
    URI StockTrainer
    VERSION 1.0
    QML_FILES
        ../assets/qml/main.qml
        ../assets/qml/KLineView.qml
        ../assets/qml/TradePanel.qml
        ../assets/qml/AccountManager.qml
        ../assets/qml/StatisticsView.qml
        ../assets/qml/SettingsDialog.qml
)
```

- [ ] **Step 4: 创建 tests/CMakeLists.txt**

```cmake
enable_testing()

set(TEST_SOURCES
    test_reader.cpp
    test_engine.cpp
    test_merger.cpp
    test_indicator.cpp
    test_account.cpp
)

foreach(TEST_FILE ${TEST_SOURCES})
    get_filename_component(TEST_NAME ${TEST_FILE} NAME_WE)
    add_executable(${TEST_NAME} ${TEST_FILE}
        ${CMAKE_SOURCE_DIR}/src/data/tdx_reader.cpp
        ${CMAKE_SOURCE_DIR}/src/data/tdx_minute_reader.cpp
        ${CMAKE_SOURCE_DIR}/src/data/bar_merger.cpp
        ${CMAKE_SOURCE_DIR}/src/data/kline_cache.cpp
        ${CMAKE_SOURCE_DIR}/src/engine/trading_engine.cpp
        ${CMAKE_SOURCE_DIR}/src/engine/account_manager.cpp
        ${CMAKE_SOURCE_DIR}/src/engine/training_session.cpp
        ${CMAKE_SOURCE_DIR}/src/indicator/macd.cpp
        ${CMAKE_SOURCE_DIR}/src/indicator/kdj.cpp
        ${CMAKE_SOURCE_DIR}/src/indicator/rsi.cpp
        ${CMAKE_SOURCE_DIR}/src/indicator/wr.cpp
        ${CMAKE_SOURCE_DIR}/src/indicator/boll.cpp
        ${CMAKE_SOURCE_DIR}/src/indicator/ma.cpp
        ${CMAKE_SOURCE_DIR}/src/db/database.cpp
        ${CMAKE_SOURCE_DIR}/src/utils/config.cpp
        ${CMAKE_SOURCE_DIR}/src/utils/random.cpp
    )
    target_include_directories(${TEST_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/src)
    target_link_libraries(${TEST_NAME} PRIVATE
        Qt6::Core Qt6::Test Qt6::Sql
        SQLite::SQLite3
    )
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endforeach()
```

- [ ] **Step 5: 验证构建配置**

```bash
cd f:/stock_operater && cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
```

Expected: CMake 配置成功，Qt6 和 SQLite3 找到。

- [ ] **Step 6: Commit**

```bash
git add CMakeLists.txt vcpkg.json src/CMakeLists.txt tests/CMakeLists.txt
git commit -m "chore: initialize CMake project with Qt6, SQLite3, vcpkg"
```

---

### Task 1.2: 核心数据类型与全局常量

**Files:**
- Create: `f:/stock_operater/src/data/kline_bar.h`
- Create: `f:/stock_operater/src/utils/constants.h`
- Create: `f:/stock_operater/src/main.cpp` (skeleton)

- [ ] **Step 1: 创建 kline_bar.h — K线结构与枚举**

```cpp
#pragma once
#include <cstdint>
#include <string>

enum class KLinePeriod {
    MIN1, MIN5, MIN15, MIN30, MIN60, DAILY, WEEKLY
};

enum class TradeDirection { BUY, SELL };

enum class BoardType {
    MAIN_BOARD,    // ±10%
    GEM,           // 创业板 ±20%
    STAR,          // 科创板 ±20%
    BSE            // 北交所 ±30%
};

struct KLineBar {
    double open = 0.0;
    double high = 0.0;
    double low = 0.0;
    double close = 0.0;
    double volume = 0.0;   // 手
    double amount = 0.0;   // 元
};

struct TradeRecord {
    int64_t timestamp = 0;
    TradeDirection dir = TradeDirection::BUY;
    double price = 0.0;
    int volume = 0;          // 股
    double commission = 0.0;
    double stampTax = 0.0;
    KLinePeriod period = KLinePeriod::DAILY;
    std::string stockCode;
};
```

- [ ] **Step 2: 创建 constants.h**

```cpp
#pragma once
#include <vector>

namespace constants {
    constexpr double INITIAL_CAPITAL = 2000000.0;
    constexpr double COMMISSION_RATE = 0.00025;   // 0.025%
    constexpr double MIN_COMMISSION = 5.0;
    constexpr double STAMP_TAX_RATE = 0.001;      // 0.1% 卖出单向
    constexpr int LOT_SIZE = 100;                  // 1手=100股
    constexpr int TRADING_MINUTES_PER_DAY = 240;   // A股每天240分钟
    constexpr int MAX_HISTORY_YEARS = 5;
    constexpr size_t CACHE_MAX_MEMORY_MB = 256;

    constexpr double MAIN_BOARD_LIMIT = 0.10;
    constexpr double GEM_STAR_LIMIT = 0.20;
    constexpr double BSE_LIMIT = 0.30;

    const std::vector<int> AVAILABLE_MA_PERIODS = {5, 10, 20, 30, 60, 120, 250};
}
```

- [ ] **Step 3: 创建 main.cpp 骨架**

```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    const QUrl url("qrc:/StockTrainer/assets/qml/main.qml");
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
        &app, [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl)
                QCoreApplication::exit(-1);
        }, Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}
```

- [ ] **Step 4: 编译验证**

```bash
cmake --build f:/stock_operater/build --target StockTrainer
```

Expected: 编译通过，生成可执行文件。

- [ ] **Step 5: Commit**

```bash
git add src/data/kline_bar.h src/utils/constants.h src/main.cpp
git commit -m "feat: add core data types, constants, and main entry point"
```

---

## Phase 2: 数据层

### Task 2.1: TDX日线读取器

**Files:**
- Create: `f:/stock_operater/src/data/tdx_reader.h`
- Create: `f:/stock_operater/src/data/tdx_reader.cpp`
- Create: `f:/stock_operater/tests/test_reader.cpp`

- [ ] **Step 1: 创建 tdx_reader.h**

```cpp
#pragma once
#include "kline_bar.h"
#include <vector>
#include <string>

class TdxReader {
public:
    explicit TdxReader(const std::string& tdxDataPath);

    // 返回完整日线序列（按时间升序），空vector表示读取失败
    std::vector<KLineBar> readDaily(const std::string& market,
                                     const std::string& code) const;

    // 获取所有可用股票代码列表
    std::vector<std::string> listStocks(const std::string& market) const;

    // 获取股票名称（从F10或其他元数据获取，用于训练后揭晓）
    std::string getStockName(const std::string& market,
                             const std::string& code) const;

private:
    std::string m_tdxPath;

    // 解析单条32字节记录
    static KLineBar parseRecord(const uint8_t* data);

    // 解码TDX日期字段
    static int decodeDate(uint32_t raw);

    // 股票代码前缀判定板块
    static BoardType classifyBoard(const std::string& code);

    // 默认排除的股票前缀
    bool isExcluded(const std::string& code) const;
};
```

- [ ] **Step 2: 创建 tdx_reader.cpp — 解析逻辑**

```cpp
#include "tdx_reader.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
#include <algorithm>
#include <filesystem>
#include <set>

namespace fs = std::filesystem;

TdxReader::TdxReader(const std::string& tdxDataPath)
    : m_tdxPath(tdxDataPath) {}

KLineBar TdxReader::parseRecord(const uint8_t* data) {
    KLineBar bar;
    uint32_t rawDate;
    std::memcpy(&rawDate, data, 4);
    // TDX日线日期存储为 YYYYMMDD 格式的整数
    // e.g., 20240524 → 小端存储: 0x1A 0x4E 0x35 0x01
    // 实际格式: year*10000 + month*100 + day
    int dateVal = static_cast<int>(rawDate);
    // 忽略返回值，KLineBar不存储日期（盲训练不需要）
    // 但可通过索引推算位置

    uint32_t rawOpen, rawHigh, rawLow, rawClose;
    std::memcpy(&rawOpen,  data + 4, 4);
    std::memcpy(&rawHigh,  data + 8, 4);
    std::memcpy(&rawLow,   data + 12, 4);
    std::memcpy(&rawClose, data + 16, 4);

    float amount;
    uint32_t volume;
    std::memcpy(&amount, data + 20, 4);
    std::memcpy(&volume, data + 24, 4);

    // 价格单位: 0.01 元（整数存储）
    bar.open  = rawOpen / 100.0;
    bar.high  = rawHigh / 100.0;
    bar.low   = rawLow / 100.0;
    bar.close = rawClose / 100.0;
    bar.amount = static_cast<double>(amount);
    bar.volume = static_cast<double>(volume) / 100.0; // 转换为手

    return bar;
}

std::vector<KLineBar> TdxReader::readDaily(const std::string& market,
                                            const std::string& code) const {
    std::string filePath = m_tdxPath + "/vipdoc/" + market
                         + "/lday/" + market + code + ".day";

    int fd = open(filePath.c_str(), O_RDONLY);
    if (fd == -1) return {};

    struct stat st;
    fstat(fd, &st);
    size_t fileSize = st.st_size;
    size_t recordCount = fileSize / 32;

    void* mapped = mmap(nullptr, fileSize, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (mapped == MAP_FAILED) return {};

    std::vector<KLineBar> result;
    result.reserve(recordCount);

    auto* data = static_cast<const uint8_t*>(mapped);
    for (size_t i = 0; i < recordCount; ++i) {
        result.push_back(parseRecord(data + i * 32));
    }

    munmap(mapped, fileSize);
    return result;
}

std::vector<std::string> TdxReader::listStocks(const std::string& market) const {
    std::string dirPath = m_tdxPath + "/vipdoc/" + market + "/lday/";
    std::vector<std::string> codes;
    std::set<std::string> excludedPrefixes = {
        "50", "51", "52", "53", "54", "55", "56", "57", "58", // ETF/LOF/可转债
        "11", "12", "13", "14", "15", "16", "17", "18", "19", // 债券
        "83", "87", "43"  // 北交所
    };

    for (const auto& entry : fs::directory_iterator(dirPath)) {
        if (!entry.is_regular_file()) continue;
        std::string filename = entry.path().filename().string();
        // 格式: sh000001.day → 提取 000001
        if (filename.size() < 8) continue;
        std::string code = filename.substr(2, 6);

        std::string prefix = code.substr(0, 2);
        if (excludedPrefixes.count(prefix)) continue;
        // 排除ST股票：需要名称信息，暂跳过（后续通过F10过滤）
        codes.push_back(code);
    }
    return codes;
}

BoardType TdxReader::classifyBoard(const std::string& code) {
    if (code.size() < 3) return BoardType::MAIN_BOARD;
    if (code.substr(0, 3) == "688") return BoardType::STAR;
    if (code.substr(0, 3) == "300" || code.substr(0, 3) == "301")
        return BoardType::GEM;
    if (code.substr(0, 2) == "83" || code.substr(0, 2) == "87" ||
        code.substr(0, 2) == "43")
        return BoardType::BSE;
    return BoardType::MAIN_BOARD;
}

double getLimitRate(const std::string& code) {
    switch (TdxReader::classifyBoard(code)) {
        case BoardType::STAR:
        case BoardType::GEM:  return constants::GEM_STAR_LIMIT;
        case BoardType::BSE:  return constants::BSE_LIMIT;
        default:             return constants::MAIN_BOARD_LIMIT;
    }
}
```

- [ ] **Step 3: 创建 test_reader.cpp — 测试数据读取**

```cpp
#include <QtTest>
#include "data/tdx_reader.h"

class TestReader : public QObject {
    Q_OBJECT
private slots:
    void testParseDailyFile() {
        TdxReader reader("F:/new_tdx");
        auto bars = reader.readDaily("sh", "000001");
        // 上证指数应有大量历史数据
        QVERIFY(bars.size() > 1000);

        // 验证OHLC逻辑关系
        for (const auto& b : bars) {
            QVERIFY(b.high >= b.low);
            QVERIFY(b.high >= b.open);
            QVERIFY(b.high >= b.close);
            QVERIFY(b.low <= b.open);
            QVERIFY(b.low <= b.close);
            QVERIFY(b.volume >= 0);
        }
    }

    void testClassifyBoard() {
        QCOMPARE(TdxReader::classifyBoard("600001"), BoardType::MAIN_BOARD);
        QCOMPARE(TdxReader::classifyBoard("000001"), BoardType::MAIN_BOARD);
        QCOMPARE(TdxReader::classifyBoard("300001"), BoardType::GEM);
        QCOMPARE(TdxReader::classifyBoard("688001"), BoardType::STAR);
        QCOMPARE(TdxReader::classifyBoard("830001"), BoardType::BSE);
    }
};

QTEST_MAIN(TestReader)
#include "test_reader.moc"
```

- [ ] **Step 4: 编译并运行测试**

```bash
cmake --build f:/stock_operater/build --target test_reader
cd f:/stock_operater/build && ctest -R test_reader -V
```

Expected: testParseDailyFile 通过（验证OHLC逻辑），testClassifyBoard 通过。

- [ ] **Step 5: Commit**

```bash
git add src/data/tdx_reader.h src/data/tdx_reader.cpp tests/test_reader.cpp
git commit -m "feat: add TDX daily K-line reader with mmap parsing"
```

---

### Task 2.2: TDX分钟线读取器

**Files:**
- Create: `f:/stock_operater/src/data/tdx_minute_reader.h`
- Create: `f:/stock_operater/src/data/tdx_minute_reader.cpp`

- [ ] **Step 1: 创建 tdx_minute_reader.h**

```cpp
#pragma once
#include "kline_bar.h"
#include <string>
#include <vector>

class TdxMinuteReader {
public:
    explicit TdxMinuteReader(const std::string& tdxDataPath);

    // 读取1分钟K线（.lc1文件）
    std::vector<KLineBar> readMin1(const std::string& market,
                                    const std::string& code) const;

    // 读取5分钟K线（.lc5文件，如果存在）
    std::vector<KLineBar> readMin5(const std::string& market,
                                    const std::string& code) const;

private:
    std::string m_tdxPath;

    // 通用分钟线读取
    std::vector<KLineBar> readMinuteFile(const std::string& filePath) const;

    // 解析单条分钟线记录（32字节，与日线格式不同）
    static KLineBar parseMinuteRecord(const uint8_t* data);
};
```

- [ ] **Step 2: 创建 tdx_minute_reader.cpp**

```cpp
#include "tdx_minute_reader.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>

TdxMinuteReader::TdxMinuteReader(const std::string& tdxDataPath)
    : m_tdxPath(tdxDataPath) {}

KLineBar TdxMinuteReader::parseMinuteRecord(const uint8_t* data) {
    KLineBar bar;
    // 分钟线格式:
    // 字节 0-1: uint16 日内分钟偏移 (e.g., 0930 = 9*60+30 = 570)
    // 字节 2-3: uint16 保留
    // 字节 4-7: float open
    // 字节 8-11: float high
    // 字节 12-15: float low
    // 字节 16-19: float close
    // 字节 20-23: float amount
    // 字节 24-27: float volume

    float open, high, low, close, amount, volume;
    std::memcpy(&open,   data + 4, 4);
    std::memcpy(&high,   data + 8, 4);
    std::memcpy(&low,    data + 12, 4);
    std::memcpy(&close,  data + 16, 4);
    std::memcpy(&amount, data + 20, 4);
    std::memcpy(&volume, data + 24, 4);

    bar.open = static_cast<double>(open);
    bar.high = static_cast<double>(high);
    bar.low = static_cast<double>(low);
    bar.close = static_cast<double>(close);
    bar.amount = static_cast<double>(amount);
    bar.volume = static_cast<double>(volume); // 分钟线volume已经是手

    return bar;
}

std::vector<KLineBar> TdxMinuteReader::readMinuteFile(
    const std::string& filePath) const {
    int fd = open(filePath.c_str(), O_RDONLY);
    if (fd == -1) return {};

    struct stat st;
    fstat(fd, &st);
    size_t fileSize = st.st_size;
    size_t recordCount = fileSize / 32;

    void* mapped = mmap(nullptr, fileSize, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (mapped == MAP_FAILED) return {};

    std::vector<KLineBar> result;
    result.reserve(recordCount);

    auto* data = static_cast<const uint8_t*>(mapped);
    for (size_t i = 0; i < recordCount; ++i) {
        result.push_back(parseMinuteRecord(data + i * 32));
    }

    munmap(mapped, fileSize);
    return result;
}

std::vector<KLineBar> TdxMinuteReader::readMin1(const std::string& market,
                                                  const std::string& code) const {
    std::string filePath = m_tdxPath + "/vipdoc/" + market
                         + "/minline/" + market + code + ".lc1";
    return readMinuteFile(filePath);
}

std::vector<KLineBar> TdxMinuteReader::readMin5(const std::string& market,
                                                  const std::string& code) const {
    std::string filePath = m_tdxPath + "/vipdoc/" + market
                         + "/minline/" + market + code + ".lc5";
    return readMinuteFile(filePath);
}
```

- [ ] **Step 3: 扩展 test_reader.cpp — 添加分钟线测试**

```cpp
void testParseMinuteFile() {
    TdxMinuteReader reader("F:/new_tdx");
    auto bars = reader.readMin1("sh", "000001");
    // 上证指数应有分钟线数据
    QVERIFY(bars.size() > 0);

    for (const auto& b : bars) {
        QVERIFY(b.high >= b.low);
        QVERIFY(b.volume >= 0);
    }
}

void testMinuteAndDailyConsistency() {
    TdxReader dailyReader("F:/new_tdx");
    TdxMinuteReader minuteReader("F:/new_tdx");

    auto daily = dailyReader.readDaily("sh", "000001");
    auto min1 = minuteReader.readMin1("sh", "000001");

    // 每天240分钟，总分钟数应 >= 日线数*240
    QVERIFY(min1.size() >= daily.size() * 240);
}
```

- [ ] **Step 4: 编译并运行测试**

```bash
cmake --build f:/stock_operater/build --target test_reader
cd f:/stock_operater/build && ctest -R test_reader -V
```

Expected: 所有测试通过。

- [ ] **Step 5: Commit**

```bash
git add src/data/tdx_minute_reader.h src/data/tdx_minute_reader.cpp
git commit -m "feat: add TDX minute K-line reader"
```

---

### Task 2.3: K线合并器

**Files:**
- Create: `f:/stock_operater/src/data/bar_merger.h`
- Create: `f:/stock_operater/src/data/bar_merger.cpp`
- Modify: `f:/stock_operater/tests/test_merger.cpp` (create)

- [ ] **Step 1: 创建 bar_merger.h**

```cpp
#pragma once
#include "kline_bar.h"
#include <vector>

class BarMerger {
public:
    // 从1分钟K线合成高级别K线
    // `factor`: 合并因子 (5→5分钟, 15→15分钟, 30→30分钟, 60→60分钟)
    // `barsPerDay`: 每天基础K线数 (240 = 每天240根1分钟线)
    static std::vector<KLineBar> merge(const std::vector<KLineBar>& source,
                                        int factor, int barsPerDay = 240);

    // 从日线合成周线
    // 每周5个交易日，取一周内OHLC合并
    static std::vector<KLineBar> toWeekly(const std::vector<KLineBar>& daily);

    // 对齐到交易时段：删除不完整的第一组和最后一组
    static int alignedStart(int barsPerDay, int factor);
};
```

- [ ] **Step 2: 创建 bar_merger.cpp**

```cpp
#include "bar_merger.h"
#include <algorithm>
#include <cmath>

std::vector<KLineBar> BarMerger::merge(const std::vector<KLineBar>& source,
                                        int factor, int barsPerDay) {
    std::vector<KLineBar> result;
    if (source.empty() || factor < 1) return result;

    size_t totalDays = source.size() / barsPerDay;
    int resultBarsPerDay = barsPerDay / factor;
    result.reserve(totalDays * resultBarsPerDay);

    for (size_t day = 0; day < totalDays; ++day) {
        for (int group = 0; group < resultBarsPerDay; ++group) {
            KLineBar merged;
            merged.open = source[day * barsPerDay + group * factor].open;
            merged.close = source[day * barsPerDay + (group + 1) * factor - 1].close;
            merged.high = merged.open;
            merged.low = merged.open;
            merged.volume = 0.0;
            merged.amount = 0.0;

            for (int i = 0; i < factor; ++i) {
                const auto& bar = source[day * barsPerDay + group * factor + i];
                merged.high = std::max(merged.high, bar.high);
                merged.low = std::min(merged.low, bar.low);
                merged.volume += bar.volume;
                merged.amount += bar.amount;
            }
            result.push_back(merged);
        }
    }
    return result;
}

std::vector<KLineBar> BarMerger::toWeekly(const std::vector<KLineBar>& daily) {
    std::vector<KLineBar> result;
    if (daily.empty()) return result;

    result.reserve(daily.size() / 5 + 1);

    size_t i = 0;
    while (i < daily.size()) {
        KLineBar week;
        week.open = daily[i].open;
        week.high = daily[i].high;
        week.low = daily[i].low;
        week.volume = 0.0;
        week.amount = 0.0;

        int barsInWeek = 0;
        // 取最多5根日线（一周）
        for (int d = 0; d < 5 && (i + d) < daily.size(); ++d) {
            const auto& bar = daily[i + d];
            week.high = std::max(week.high, bar.high);
            week.low = std::min(week.low, bar.low);
            week.volume += bar.volume;
            week.amount += bar.amount;
            ++barsInWeek;
        }
        week.close = daily[i + barsInWeek - 1].close;
        result.push_back(week);
        i += barsInWeek;
    }
    return result;
}
```

- [ ] **Step 3: 创建 test_merger.cpp**

```cpp
#include <QtTest>
#include "data/bar_merger.h"
#include "data/kline_bar.h"

class TestMerger : public QObject {
    Q_OBJECT
private slots:
    void testMerge5Min() {
        // 手工构造10根1分钟K线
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

        auto merged = BarMerger::merge(source, 5, 10); // 10根1分钟=1天(模拟)
        QCOMPARE(merged.size(), 2); // 10/5 = 2组

        // 第一组: open=第1根open, close=第5根close
        QCOMPARE(merged[0].open, 10.0);
        QCOMPARE(merged[0].close, 10.04);
        QVERIFY(merged[0].volume == 500.0); // 5*100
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
        QCOMPARE(weekly.size(), 2); // 10/5 = 2周
    }
};

QTEST_MAIN(TestMerger)
#include "test_merger.moc"
```

- [ ] **Step 4: 编译并运行测试**

```bash
cmake --build f:/stock_operater/build --target test_merger
cd f:/stock_operater/build && ctest -R test_merger -V
```

Expected: 所有测试通过。

- [ ] **Step 5: Commit**

```bash
git add src/data/bar_merger.h src/data/bar_merger.cpp tests/test_merger.cpp
git commit -m "feat: add K-line bar merger (1min→higher, daily→weekly)"
```

---

### Task 2.4: K线数据缓存

**Files:**
- Create: `f:/stock_operater/src/data/kline_cache.h`
- Create: `f:/stock_operater/src/data/kline_cache.cpp`

- [ ] **Step 1: 创建 kline_cache.h — LRU缓存**

```cpp
#pragma once
#include "kline_bar.h"
#include <string>
#include <unordered_map>
#include <list>
#include <utility>

struct CacheKey {
    std::string market;
    std::string code;
    KLinePeriod period;

    bool operator==(const CacheKey& other) const {
        return market == other.market && code == other.code
            && period == other.period;
    }
};

struct CacheKeyHash {
    size_t operator()(const CacheKey& k) const {
        size_t h1 = std::hash<std::string>{}(k.market);
        size_t h2 = std::hash<std::string>{}(k.code);
        size_t h3 = std::hash<int>{}(static_cast<int>(k.period));
        return h1 ^ (h2 << 1) ^ (h3 << 2);
    }
};

class KLineCache {
public:
    explicit KLineCache(size_t maxEntries = 500);
    void put(const CacheKey& key, const std::vector<KLineBar>& data);
    std::vector<KLineBar>* get(const CacheKey& key);
    void clear();
    size_t size() const { return m_map.size(); }

private:
    size_t m_maxEntries;
    std::list<std::pair<CacheKey, std::vector<KLineBar>>> m_list;
    std::unordered_map<CacheKey,
        decltype(m_list.begin()), CacheKeyHash> m_map;

    void evictIfNeeded();
};
```

- [ ] **Step 2: 创建 kline_cache.cpp**

```cpp
#include "kline_cache.h"

KLineCache::KLineCache(size_t maxEntries) : m_maxEntries(maxEntries) {}

void KLineCache::put(const CacheKey& key, const std::vector<KLineBar>& data) {
    auto it = m_map.find(key);
    if (it != m_map.end()) {
        // 移动已有条目到链表头部（最近使用）
        m_list.erase(it->second);
        m_map.erase(it);
    }

    m_list.emplace_front(key, data);
    m_map[key] = m_list.begin();
    evictIfNeeded();
}

std::vector<KLineBar>* KLineCache::get(const CacheKey& key) {
    auto it = m_map.find(key);
    if (it == m_map.end()) return nullptr;

    // 移动到链表头部（最近使用）
    m_list.splice(m_list.begin(), m_list, it->second);
    return &(it->second->second);
}

void KLineCache::clear() {
    m_list.clear();
    m_map.clear();
}

void KLineCache::evictIfNeeded() {
    while (m_list.size() > m_maxEntries) {
        auto last = m_list.end();
        --last;
        m_map.erase(last->first);
        m_list.pop_back();
    }
}
```

- [ ] **Step 3: Commit**

```bash
git add src/data/kline_cache.h src/data/kline_cache.cpp
git commit -m "feat: add LRU cache for K-line data"
```

---

## Phase 3: 引擎层

### Task 3.1: 交易引擎

**Files:**
- Create: `f:/stock_operater/src/engine/trading_engine.h`
- Create: `f:/stock_operater/src/engine/trading_engine.cpp`
- Create: `f:/stock_operater/tests/test_engine.cpp`

- [ ] **Step 1: 创建 trading_engine.h**

```cpp
#pragma once
#include "data/kline_bar.h"
#include "utils/constants.h"
#include <string>
#include <optional>

struct TradeResult {
    bool success = false;
    std::string errorMessage;
    TradeRecord record;
};

struct AccountState {
    double cash;
    int holdings;
    double costBasis;
};

class TradingEngine {
public:
    TradingEngine();

    // 计算买入数量（仓位比例 → 整手）
    static int calcBuyVolume(double availableCash, double price,
                              double fraction);

    // 执行买入
    TradeResult buy(const AccountState& state, int volume,
                    const KLineBar& currentBar, int currentDay,
                    const std::string& stockCode, KLinePeriod period,
                    BoardType board = BoardType::MAIN_BOARD);

    // 执行卖出
    TradeResult sell(const AccountState& state, int volume,
                     const KLineBar& currentBar, int currentDay,
                     const std::string& stockCode, KLinePeriod period,
                     BoardType board = BoardType::MAIN_BOARD);

    // 检查是否涨停（买入拒绝）
    static bool isLimitUp(const KLineBar& prevBar, const KLineBar& currentBar,
                           BoardType board);

    // 检查是否跌停（卖出拒绝）
    static bool isLimitDown(const KLineBar& prevBar, const KLineBar& currentBar,
                             BoardType board);

    // 计算涨跌停价格
    static double limitUpPrice(double prevClose, BoardType board);
    static double limitDownPrice(double prevClose, BoardType board);

    // 手续费计算
    static double calcCommission(double amount);
    static double calcStampTax(double amount, TradeDirection dir);

private:
    // T+1检查：持仓买入日 < 当前日
    static bool canSell(int holdingBuyDay, int currentDay);
};
```

- [ ] **Step 2: 创建 trading_engine.cpp**

```cpp
#include "trading_engine.h"
#include <algorithm>
#include <cmath>

TradingEngine::TradingEngine() = default;

int TradingEngine::calcBuyVolume(double availableCash, double price,
                                  double fraction) {
    if (price <= 0.0 || fraction <= 0.0) return 0;
    double maxAmount = availableCash * fraction;
    int shares = static_cast<int>(maxAmount / price);
    // 向下取整到100股（整手）
    shares = (shares / constants::LOT_SIZE) * constants::LOT_SIZE;
    return shares;
}

double TradingEngine::limitUpPrice(double prevClose, BoardType board) {
    double rate = (board == BoardType::GEM || board == BoardType::STAR)
        ? constants::GEM_STAR_LIMIT
        : (board == BoardType::BSE ? constants::BSE_LIMIT : constants::MAIN_BOARD_LIMIT);
    // 精确到分
    return std::round(prevClose * (1.0 + rate) * 100.0) / 100.0;
}

double TradingEngine::limitDownPrice(double prevClose, BoardType board) {
    double rate = (board == BoardType::GEM || board == BoardType::STAR)
        ? constants::GEM_STAR_LIMIT
        : (board == BoardType::BSE ? constants::BSE_LIMIT : constants::MAIN_BOARD_LIMIT);
    return std::round(prevClose * (1.0 - rate) * 100.0) / 100.0;
}

bool TradingEngine::isLimitUp(const KLineBar& prevBar,
                               const KLineBar& currentBar,
                               BoardType board) {
    double limit = limitUpPrice(prevBar.close, board);
    return currentBar.close >= limit - 0.001; // 浮点容差
}

bool TradingEngine::isLimitDown(const KLineBar& prevBar,
                                 const KLineBar& currentBar,
                                 BoardType board) {
    double limit = limitDownPrice(prevBar.close, board);
    return currentBar.close <= limit + 0.001;
}

TradeResult TradingEngine::buy(const AccountState& state, int volume,
                                const KLineBar& currentBar, int currentDay,
                                const std::string& stockCode, KLinePeriod period,
                                BoardType board) {
    TradeResult result;
    if (volume <= 0) {
        result.errorMessage = "买入数量必须大于0";
        return result;
    }
    if (volume % constants::LOT_SIZE != 0) {
        result.errorMessage = "买入数量必须是100股的整数倍";
        return result;
    }

    double amount = currentBar.close * volume;
    double commission = calcCommission(amount);
    double totalCost = amount + commission;

    if (state.cash < totalCost) {
        result.errorMessage = "可用资金不足";
        return result;
    }

    result.success = true;
    result.record.timestamp = 0; // 盲训练不设时间戳
    result.record.dir = TradeDirection::BUY;
    result.record.price = currentBar.close;
    result.record.volume = volume;
    result.record.commission = commission;
    result.record.stampTax = 0.0;
    result.record.period = period;
    result.record.stockCode = stockCode;
    return result;
}

TradeResult TradingEngine::sell(const AccountState& state, int volume,
                                 const KLineBar& currentBar, int currentDay,
                                 const std::string& stockCode,
                                 KLinePeriod period, BoardType board) {
    TradeResult result;
    if (volume <= 0) {
        result.errorMessage = "卖出数量必须大于0";
        return result;
    }
    if (state.holdings <= 0) {
        result.errorMessage = "无持仓";
        return result;
    }
    if (volume > state.holdings) {
        result.errorMessage = "卖出数量超过持仓";
        return result;
    }

    double amount = currentBar.close * volume;
    double commission = calcCommission(amount);
    double stampTax = calcStampTax(amount, TradeDirection::SELL);

    result.success = true;
    result.record.timestamp = 0;
    result.record.dir = TradeDirection::SELL;
    result.record.price = currentBar.close;
    result.record.volume = volume;
    result.record.commission = commission;
    result.record.stampTax = stampTax;
    result.record.period = period;
    result.record.stockCode = stockCode;
    return result;
}

double TradingEngine::calcCommission(double amount) {
    return std::max(amount * constants::COMMISSION_RATE, constants::MIN_COMMISSION);
}

double TradingEngine::calcStampTax(double amount, TradeDirection dir) {
    if (dir == TradeDirection::SELL)
        return amount * constants::STAMP_TAX_RATE;
    return 0.0;
}
```

- [ ] **Step 3: 创建 test_engine.cpp**

```cpp
#include <QtTest>
#include "engine/trading_engine.h"

class TestEngine : public QObject {
    Q_OBJECT
private slots:
    void testBuySuccess() {
        TradingEngine engine;
        AccountState state{100000.0, 0, 0.0};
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
        AccountState state{500.0, 0, 0.0};
        KLineBar bar;
        bar.close = 100.0;

        auto result = engine.buy(state, 100, bar, 0, "600001",
                                  KLinePeriod::DAILY);
        QVERIFY(!result.success);
        QVERIFY(result.errorMessage.find("资金不足") != std::string::npos
            || result.errorMessage.find("可用资金不足") != std::string::npos);
    }

    void testLimitUpRejectBuy() {
        KLineBar prev, curr;
        prev.close = 10.0;
        curr.close = 11.0; // +10% = 涨停

        QVERIFY(TradingEngine::isLimitUp(prev, curr, BoardType::MAIN_BOARD));
    }

    void testLimitDownRejectSell() {
        KLineBar prev, curr;
        prev.close = 10.0;
        curr.close = 9.0; // -10% = 跌停

        QVERIFY(TradingEngine::isLimitDown(prev, curr, BoardType::MAIN_BOARD));
    }

    void testCalcBuyVolume() {
        int vol = TradingEngine::calcBuyVolume(50000.0, 10.0, 1.0); // 全仓
        QCOMPARE(vol, 5000); // 50000/10 = 5000股

        vol = TradingEngine::calcBuyVolume(50000.0, 10.0, 0.5);
        QCOMPARE(vol, 2500);

        vol = TradingEngine::calcBuyVolume(50000.0, 10.0, 0.2);
        QCOMPARE(vol, 1000);
    }
};

QTEST_MAIN(TestEngine)
#include "test_engine.moc"
```

- [ ] **Step 4: 编译并运行测试**

```bash
cmake --build f:/stock_operater/build --target test_engine
cd f:/stock_operater/build && ctest -R test_engine -V
```

Expected: 全部测试通过。

- [ ] **Step 5: Commit**

```bash
git add src/engine/trading_engine.h src/engine/trading_engine.cpp tests/test_engine.cpp
git commit -m "feat: add trading engine with A-share rules (T+1, limit up/down, fees)"
```

---

### Task 3.2: 配置管理

**Files:**
- Create: `f:/stock_operater/src/utils/config.h`
- Create: `f:/stock_operater/src/utils/config.cpp`
- Create: `f:/stock_operater/src/utils/random.h`
- Create: `f:/stock_operater/src/utils/random.cpp`

- [ ] **Step 1: 创建 config.h/cpp — JSON配置读写**

```cpp
// config.h
#pragma once
#include <string>
#include <vector>
#include <QJsonObject>

struct AppConfig {
    std::string tdxDataPath = "F:/new_tdx";
    int trainingDays = 60;
    std::vector<int> selectedMAPeriods = {5, 10, 20, 60, 250};
    bool excludeST = true;
    bool excludeDelisted = true;
    bool excludeBJ = true;
    bool excludeFunds = true;
    double commissionRate = 0.00025;
    double stampTaxRate = 0.001;
    std::string defaultPeriod = "daily"; // "daily", "60min", "30min", "15min", "5min"

    static AppConfig load(const std::string& path);
    void save(const std::string& path) const;
};

// config.cpp
#include "config.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>

AppConfig AppConfig::load(const std::string& path) {
    AppConfig cfg;
    QFile file(QString::fromStdString(path));
    if (!file.open(QIODevice::ReadOnly)) return cfg;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    QJsonObject obj = doc.object();

    if (obj.contains("tdx_data_path"))
        cfg.tdxDataPath = obj["tdx_data_path"].toString().toStdString();
    if (obj.contains("training_days"))
        cfg.trainingDays = obj["training_days"].toInt(60);
    if (obj.contains("selected_ma_periods")) {
        cfg.selectedMAPeriods.clear();
        for (auto&& v : obj["selected_ma_periods"].toArray())
            cfg.selectedMAPeriods.push_back(v.toInt());
    }
    if (obj.contains("exclude_st"))
        cfg.excludeST = obj["exclude_st"].toBool(true);
    if (obj.contains("exclude_bj"))
        cfg.excludeBJ = obj["exclude_bj"].toBool(true);
    if (obj.contains("exclude_funds"))
        cfg.excludeFunds = obj["exclude_funds"].toBool(true);
    if (obj.contains("commission_rate"))
        cfg.commissionRate = obj["commission_rate"].toDouble(0.00025);
    if (obj.contains("stamp_tax_rate"))
        cfg.stampTaxRate = obj["stamp_tax_rate"].toDouble(0.001);
    if (obj.contains("default_period"))
        cfg.defaultPeriod = obj["default_period"].toString().toStdString();

    return cfg;
}

void AppConfig::save(const std::string& path) const {
    QJsonObject obj;
    obj["tdx_data_path"] = QString::fromStdString(tdxDataPath);
    obj["training_days"] = trainingDays;
    QJsonArray maArr;
    for (int p : selectedMAPeriods) maArr.append(p);
    obj["selected_ma_periods"] = maArr;
    obj["exclude_st"] = excludeST;
    obj["exclude_bj"] = excludeBJ;
    obj["exclude_funds"] = excludeFunds;
    obj["commission_rate"] = commissionRate;
    obj["stamp_tax_rate"] = stampTaxRate;
    obj["default_period"] = QString::fromStdString(defaultPeriod);

    QFile file(QString::fromStdString(path));
    file.open(QIODevice::WriteOnly);
    file.write(QJsonDocument(obj).toJson());
}
```

- [ ] **Step 2: 创建 random.h/cpp — 随机选股**

```cpp
// random.h
#pragma once
#include <string>
#include <utility> // for std::pair
#include <vector>

class StockSelector {
public:
    StockSelector(const std::string& tdxDataPath);
    // 随机选取一只股票，返回 {market, code}
    std::pair<std::string, std::string> pickRandom(
        bool excludeST = true,
        bool excludeBJ = true,
        bool excludeFunds = true) const;

private:
    std::string m_tdxPath;
    std::vector<std::pair<std::string, std::string>> m_stocks;
    void scanStocks();
};

// random.cpp
#include "random.h"
#include <filesystem>
#include <random>
#include <set>

namespace fs = std::filesystem;

StockSelector::StockSelector(const std::string& tdxDataPath)
    : m_tdxPath(tdxDataPath) {
    scanStocks();
}

void StockSelector::scanStocks() {
    m_stocks.clear();
    std::set<std::string> excludePrefix = {
        "50","51","52","53","54","55","56","57","58",
        "11","12","13","14","15","16","17","18","19",
        "83","87","43"
    };

    for (const auto& market : {"sh", "sz"}) {
        std::string dirPath = m_tdxPath + "/vipdoc/" + market + "/lday/";
        if (!fs::exists(dirPath)) continue;
        for (const auto& entry : fs::directory_iterator(dirPath)) {
            std::string fname = entry.path().filename().string();
            if (fname.size() < 8) continue;
            std::string code = fname.substr(2, 6);
            std::string prefix = code.substr(0, 2);
            if (excludePrefix.count(prefix)) continue;
            m_stocks.push_back({market, code});
        }
    }
}

std::pair<std::string, std::string> StockSelector::pickRandom(
    bool excludeST, bool excludeBJ, bool excludeFunds) const {
    if (m_stocks.empty()) return {"sh", "000001"};

    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, m_stocks.size() - 1);

    return m_stocks[dist(gen)];
}
```

- [ ] **Step 3: Commit**

```bash
git add src/utils/config.h src/utils/config.cpp src/utils/random.h src/utils/random.cpp
git commit -m "feat: add config management and random stock selector"
```

---

### Task 3.3: SQLite数据库与帐户管理

**Files:**
- Create: `f:/stock_operater/src/db/database.h`
- Create: `f:/stock_operater/src/db/database.cpp`
- Create: `f:/stock_operater/src/engine/account_manager.h`
- Create: `f:/stock_operater/src/engine/account_manager.cpp`
- Create: `f:/stock_operater/tests/test_account.cpp`

- [ ] **Step 1: 创建 database.h/cpp — SQLite封装**

```cpp
// database.h
#pragma once
#include <QSqlDatabase>
#include <QSqlQuery>
#include <string>
#include <vector>
#include "data/kline_bar.h"

class Database {
public:
    explicit Database(const std::string& dbPath);
    ~Database();
    bool open();
    void createTables();

    // 帐户 CRUD
    std::string createAccount(const std::string& name,
                               const std::string& description = "");
    bool deleteAccount(const std::string& id);
    QSqlQuery listAccounts();

    // 交易记录
    bool saveTradeRecord(const std::string& accountId,
                          const TradeRecord& record);
    QSqlQuery getTradeRecords(const std::string& accountId,
                               int64_t startTime = 0, int64_t endTime = 0);

    // 训练会话记录
    bool saveTrainingSession(const std::string& accountId,
                              const std::string& stockCode,
                              int trainingDays,
                              double returnRate);

private:
    std::string m_dbPath;
    QSqlDatabase m_db;
};

// database.cpp
#include "database.h"
#include <QSqlError>
#include <QUuid>

Database::Database(const std::string& dbPath) : m_dbPath(dbPath) {
    m_db = QSqlDatabase::addDatabase("QSQLITE", "main");
    m_db.setDatabaseName(QString::fromStdString(dbPath));
}

Database::~Database() {
    if (m_db.isOpen()) m_db.close();
}

bool Database::open() {
    if (!m_db.open()) return false;
    createTables();
    return true;
}

void Database::createTables() {
    QSqlQuery q(m_db);
    q.exec(R"(
        CREATE TABLE IF NOT EXISTS accounts (
            id TEXT PRIMARY KEY,
            name TEXT NOT NULL,
            description TEXT DEFAULT '',
            initial_capital REAL NOT NULL DEFAULT 2000000.0,
            cash REAL NOT NULL DEFAULT 2000000.0,
            holdings INTEGER NOT NULL DEFAULT 0,
            cost_basis REAL NOT NULL DEFAULT 0.0,
            created_at TEXT DEFAULT (datetime('now'))
        )
    )");
    q.exec(R"(
        CREATE TABLE IF NOT EXISTS trades (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            account_id TEXT NOT NULL,
            stock_code TEXT NOT NULL,
            direction TEXT NOT NULL,
            price REAL NOT NULL,
            volume INTEGER NOT NULL,
            commission REAL NOT NULL DEFAULT 0.0,
            stamp_tax REAL NOT NULL DEFAULT 0.0,
            period TEXT NOT NULL DEFAULT 'daily',
            trade_time TEXT DEFAULT (datetime('now')),
            FOREIGN KEY (account_id) REFERENCES accounts(id)
        )
    )");
    q.exec(R"(
        CREATE TABLE IF NOT EXISTS training_sessions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            account_id TEXT NOT NULL,
            stock_code TEXT NOT NULL,
            training_days INTEGER NOT NULL,
            return_rate REAL NOT NULL,
            completed_at TEXT DEFAULT (datetime('now')),
            FOREIGN KEY (account_id) REFERENCES accounts(id)
        )
    )");
}

std::string Database::createAccount(const std::string& name,
                                     const std::string& description) {
    QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO accounts (id, name, description) VALUES (?, ?, ?)");
    q.addBindValue(id);
    q.addBindValue(QString::fromStdString(name));
    q.addBindValue(QString::fromStdString(description));
    q.exec();
    return id.toStdString();
}

bool Database::deleteAccount(const std::string& id) {
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM trades WHERE account_id = ?");
    q.addBindValue(QString::fromStdString(id));
    q.exec();
    q.prepare("DELETE FROM training_sessions WHERE account_id = ?");
    q.addBindValue(QString::fromStdString(id));
    q.exec();
    q.prepare("DELETE FROM accounts WHERE id = ?");
    q.addBindValue(QString::fromStdString(id));
    return q.exec();
}

bool Database::saveTradeRecord(const std::string& accountId,
                                const TradeRecord& record) {
    QSqlQuery q(m_db);
    q.prepare(R"(
        INSERT INTO trades (account_id, stock_code, direction, price,
                           volume, commission, stamp_tax, period)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?)
    )");
    q.addBindValue(QString::fromStdString(accountId));
    q.addBindValue(QString::fromStdString(record.stockCode));
    q.addBindValue(record.dir == TradeDirection::BUY ? "BUY" : "SELL");
    q.addBindValue(record.price);
    q.addBindValue(record.volume);
    q.addBindValue(record.commission);
    q.addBindValue(record.stampTax);
    q.addBindValue(QString::number(static_cast<int>(record.period)));
    return q.exec();
}

QSqlQuery Database::listAccounts() {
    QSqlQuery q(m_db);
    q.exec("SELECT * FROM accounts ORDER BY created_at DESC");
    return q;
}

QSqlQuery Database::getTradeRecords(const std::string& accountId,
                                     int64_t startTime, int64_t endTime) {
    QSqlQuery q(m_db);
    q.prepare("SELECT * FROM trades WHERE account_id = ? ORDER BY id");
    q.addBindValue(QString::fromStdString(accountId));
    q.exec();
    return q;
}

bool Database::saveTrainingSession(const std::string& accountId,
                                    const std::string& stockCode,
                                    int trainingDays,
                                    double returnRate) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO training_sessions (account_id, stock_code, "
              "training_days, return_rate) VALUES (?, ?, ?, ?)");
    q.addBindValue(QString::fromStdString(accountId));
    q.addBindValue(QString::fromStdString(stockCode));
    q.addBindValue(trainingDays);
    q.addBindValue(returnRate);
    return q.exec();
}
```

- [ ] **Step 2: 创建 account_manager.h/cpp**

```cpp
// account_manager.h
#pragma once
#include "db/database.h"
#include "data/kline_bar.h"
#include <string>
#include <vector>

struct AccountStats {
    double totalReturn = 0.0;
    double maxDrawdown = 0.0;
    double sharpeRatio = 0.0;
    double winRate = 0.0;
    double profitLossRatio = 0.0;
    int totalTradeCount = 0;
};

class AccountManager {
public:
    explicit AccountManager(Database& db);

    std::string createAccount(const std::string& name,
                               const std::string& description = "");
    bool deleteAccount(const std::string& id);

    // 获取帐户状态
    bool getAccountState(const std::string& id, AccountState& state) const;

    // 更新帐户状态（每笔交易后调用）
    bool updateAfterTrade(const std::string& id, const TradeResult& result,
                           TradeDirection dir);

    // 计算统计数据
    AccountStats computeStats(const std::string& id) const;

    // 保存训练会话
    bool saveSession(const std::string& accountId,
                     const std::string& stockCode,
                     int trainingDays, double returnRate);

    Database& database() { return m_db; }

private:
    Database& m_db;
};
```

```cpp
// account_manager.cpp
#include "account_manager.h"
#include "trading_engine.h"
#include <QSqlQuery>
#include <QSqlError>
#include <cmath>
#include <vector>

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
    QSqlQuery q(m_db.database());
    q.prepare("SELECT cash, holdings, cost_basis FROM accounts WHERE id = ?");
    q.addBindValue(QString::fromStdString(id));
    if (!q.exec() || !q.next()) return false;
    state.cash = q.value(0).toDouble();
    state.holdings = q.value(1).toInt();
    state.costBasis = q.value(2).toDouble();
    return true;
}

bool AccountManager::updateAfterTrade(const std::string& id,
                                       const TradeResult& result,
                                       TradeDirection dir) {
    AccountState state;
    if (!getAccountState(id, state)) return false;

    double amount = result.record.price * result.record.volume;
    double cost = amount + result.record.commission + result.record.stampTax;

    if (dir == TradeDirection::BUY) {
        // 更新成本 basis（加权平均）
        double totalCost = state.costBasis * state.holdings + amount;
        state.holdings += result.record.volume;
        state.costBasis = state.holdings > 0
            ? totalCost / state.holdings : 0.0;
        state.cash -= cost;
    } else {
        state.holdings -= result.record.volume;
        if (state.holdings == 0) state.costBasis = 0.0;
        state.cash += amount - result.record.commission
                      - result.record.stampTax;
    }

    QSqlQuery q(m_db.database());
    q.prepare("UPDATE accounts SET cash=?, holdings=?, cost_basis=? WHERE id=?");
    q.addBindValue(state.cash);
    q.addBindValue(state.holdings);
    q.addBindValue(state.costBasis);
    q.addBindValue(QString::fromStdString(id));
    q.exec();

    m_db.saveTradeRecord(id, result.record);
    return true;
}

AccountStats AccountManager::computeStats(const std::string& id) const {
    AccountStats stats;
    // 从 trades 表获取所有交易记录
    QSqlQuery q = m_db.getTradeRecords(id);
    std::vector<double> returns;
    double peak = 0.0, currentValue = constants::INITIAL_CAPITAL;
    int winCount = 0, totalPairs = 0;

    struct Trade { TradeDirection dir; double price; int volume; };
    std::vector<Trade> trades;
    while (q.next()) {
        Trade t;
        t.dir = (q.value("direction").toString() == "BUY")
            ? TradeDirection::BUY : TradeDirection::SELL;
        t.price = q.value("price").toDouble();
        t.volume = q.value("volume").toInt();
        trades.push_back(t);
    }

    // 配对计算盈亏（简化：按买入-卖出一对一配对）
    for (size_t i = 0; i + 1 < trades.size(); i += 2) {
        if (trades[i].dir == TradeDirection::BUY &&
            trades[i+1].dir == TradeDirection::SELL) {
            double pnl = (trades[i+1].price - trades[i].price)
                         * trades[i].volume;
            returns.push_back(pnl);
            if (pnl > 0) ++winCount;
            ++totalPairs;
        }
    }

    stats.totalTradeCount = trades.size();
    if (totalPairs > 0) {
        stats.winRate = static_cast<double>(winCount) / totalPairs;
    }

    // 最大回撤（基于每笔交易后的资金值）
    // ... 简化实现，后续可完善

    // 夏普比率简化计算
    if (returns.size() > 1) {
        double sum = 0.0, sumSq = 0.0;
        for (double r : returns) { sum += r; sumSq += r * r; }
        double mean = sum / returns.size();
        double variance = sumSq / returns.size() - mean * mean;
        double stddev = std::sqrt(std::max(0.0, variance));
        if (stddev > 0.0) stats.sharpeRatio = mean / stddev;
    }

    return stats;
}

bool AccountManager::saveSession(const std::string& accountId,
                                  const std::string& stockCode,
                                  int trainingDays, double returnRate) {
    return m_db.saveTrainingSession(accountId, stockCode,
                                     trainingDays, returnRate);
}
```

- [ ] **Step 3: 创建 test_account.cpp**

```cpp
#include <QtTest>
#include "engine/account_manager.h"
#include "db/database.h"
#include <cstdio>

class TestAccount : public QObject {
    Q_OBJECT
private slots:
    void testCreateAndDelete() {
        Database db(":memory:");
        QVERIFY(db.open());
        AccountManager mgr(db);
        std::string id = mgr.createAccount("测试帐户", "测试策略");
        QVERIFY(!id.empty());

        AccountState state;
        QVERIFY(mgr.getAccountState(id, state));
        QCOMPARE(state.cash, 2000000.0);
        QCOMPARE(state.holdings, 0);

        QVERIFY(mgr.deleteAccount(id));
    }
};

QTEST_MAIN(TestAccount)
#include "test_account.moc"
```

- [ ] **Step 4: 编译并运行测试**

```bash
cmake --build f:/stock_operater/build --target test_account
cd f:/stock_operater/build && ctest -R test_account -V
```

Expected: 测试通过。

- [ ] **Step 5: Commit**

```bash
git add src/db/database.h src/db/database.cpp src/engine/account_manager.h src/engine/account_manager.cpp tests/test_account.cpp
git commit -m "feat: add SQLite database and account manager with statistics"
```

---

### Task 3.4: 训练会话管理器

**Files:**
- Create: `f:/stock_operater/src/engine/training_session.h`
- Create: `f:/stock_operater/src/engine/training_session.cpp`

- [ ] **Step 1: 创建 training_session.h**

```cpp
#pragma once
#include "data/kline_bar.h"
#include "data/kline_cache.h"
#include "data/tdx_reader.h"
#include "data/tdx_minute_reader.h"
#include "data/bar_merger.h"
#include "engine/trading_engine.h"
#include "utils/random.h"
#include "utils/config.h"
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
    int currentIndex = 0;       // 当前级别下的K线索引
    int totalTradingDays = 0;
    int elapsedTradingDays = 0;
    size_t visibleBars = 0;     // 当前可见K线数（含历史+已推进）
    double currentPrice = 0.0;
    // 用于各级别位置映射
    int dailyIndex = 0;         // 日线级别偏移
    int intradayIndex = 0;      // 日内偏移（分钟级别下）
};

class TrainingSession {
public:
    TrainingSession(const AppConfig& config, KLineCache& cache);

    // 初始化训练会话
    bool initialize(int trainingDays);

    // 推进一根K线（在当前级别下）
    bool advance();

    // 切换级别
    bool switchPeriod(KLinePeriod newPeriod);

    // 获取当前级别下的K线数据（用于渲染）
    const std::vector<KLineBar>& getVisibleBars() const;

    // 获取当前K线（最新一根）
    const KLineBar& getCurrentBar() const;

    // 训练结束后揭晓
    std::string revealStock() const;

    // 状态快照
    const TrainingStateSnapshot& snapshot() const { return m_snapshot; }

    // 获取前一根K线（用于涨跌停判断）
    const KLineBar& getPrevBar() const;

    // 设置回调：训练结束通知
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
    std::vector<KLineBar> m_data;       // 当前级别K线
    std::vector<KLineBar> m_dataMin1;   // 1分钟级别（用于合成）
    std::vector<KLineBar> m_dataDaily;  // 日线级别（用于合成）
    int m_levelOffset = 0;              // 当前级别在基础数据中的起始偏移

    void loadAllLevels(const std::string& market, const std::string& code);
    int calcCurrentTradingDay() const;
};
```

```cpp
// training_session.cpp
#include "training_session.h"
#include <algorithm>
#include <random>

TrainingSession::TrainingSession(const AppConfig& config, KLineCache& cache)
    : m_config(config)
    , m_cache(cache)
    , m_reader(config.tdxDataPath)
    , m_minuteReader(config.tdxDataPath)
    , m_selector(config.tdxDataPath) {}

bool TrainingSession::initialize(int trainingDays) {
    auto [market, code] = m_selector.pickRandom(
        m_config.excludeST, m_config.excludeBJ, m_config.excludeFunds);

    // 检查缓存
    CacheKey cacheKey{market, code, KLinePeriod::DAILY};
    auto* cached = m_cache.get(cacheKey);
    if (cached) {
        m_dataDaily = *cached;
    } else {
        m_dataDaily = m_reader.readDaily(market, code);
        if (m_dataDaily.empty()) return false;
        m_cache.put(cacheKey, m_dataDaily);
    }

    // 加载1分钟线
    CacheKey minKey{market, code, KLinePeriod::MIN1};
    auto* minCached = m_cache.get(minKey);
    if (minCached) {
        m_dataMin1 = *minCached;
    } else {
        m_dataMin1 = m_minuteReader.readMin1(market, code);
        if (!m_dataMin1.empty())
            m_cache.put(minKey, m_dataMin1);
    }

    // 确定起点：至少保留 trainingDays 的日线数据
    int minHistory = 1; // 至少1天历史
    int maxStart = static_cast<int>(m_dataDaily.size()) - trainingDays - 1;
    if (maxStart < minHistory) return false;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(minHistory, maxStart);
    int startIdx = dist(gen);

    m_snapshot.stockCode = code;
    m_snapshot.market = market;
    m_snapshot.board = TdxReader::classifyBoard(code);
    m_snapshot.currentPeriod = KLinePeriod::DAILY;
    m_snapshot.currentIndex = startIdx;
    m_snapshot.totalTradingDays = trainingDays;
    m_snapshot.elapsedTradingDays = 0;
    m_snapshot.state = TrainingState::ACTIVE;

    // 设置日线级别数据（截取到当前位置）
    m_data = std::vector<KLineBar>(
        m_dataDaily.begin(),
        m_dataDaily.begin() + startIdx + 1);

    m_snapshot.visibleBars = m_data.size();
    m_snapshot.currentPrice = m_data.back().close;
    m_snapshot.dailyIndex = startIdx;
    m_snapshot.intradayIndex = 0;

    return true;
}

bool TrainingSession::advance() {
    if (m_snapshot.state != TrainingState::ACTIVE) return false;

    bool useDaily = (m_snapshot.currentPeriod == KLinePeriod::DAILY
                     || m_snapshot.currentPeriod == KLinePeriod::WEEKLY);
    auto& sourceData = useDaily ? m_dataDaily : m_dataMin1;
    int periodBars = useDaily ? 1
        : constants::TRADING_MINUTES_PER_DAY / periodToMinutes(m_snapshot.currentPeriod);

    m_snapshot.dailyIndex++;
    m_data.push_back(m_dataDaily[m_snapshot.dailyIndex]);
    m_snapshot.currentIndex++;
    m_snapshot.visibleBars = m_data.size();
    m_snapshot.currentPrice = m_data.back().close;
    m_snapshot.elapsedTradingDays++;

    if (m_snapshot.elapsedTradingDays >= m_snapshot.totalTradingDays) {
        m_snapshot.state = TrainingState::FINISHED;
        if (m_onFinished) m_onFinished();
    }
    return true;
}

const std::vector<KLineBar>& TrainingSession::getVisibleBars() const {
    return m_data;
}

const KLineBar& TrainingSession::getCurrentBar() const {
    return m_data.back();
}

const KLineBar& TrainingSession::getPrevBar() const {
    // 返回前一根K线（用于涨跌停判断）
    static KLineBar empty;
    if (m_data.size() < 2) return empty;
    return m_data[m_data.size() - 2];
}

std::string TrainingSession::revealStock() const {
    return m_snapshot.stockCode + " (" + m_snapshot.market + ")";
}
```

- [ ] **Step 2: Commit**

```bash
git add src/engine/training_session.h src/engine/training_session.cpp
git commit -m "feat: add training session manager with blind mode"
```

---

## Phase 4: 技术指标

### Task 4.1: 指标基类与均线

**Files:**
- Create: `f:/stock_operater/src/indicator/indicator_base.h`
- Create: `f:/stock_operater/src/indicator/ma.h`
- Create: `f:/stock_operater/src/indicator/ma.cpp`

- [ ] **Step 1: 创建 indicator_base.h**

```cpp
#pragma once
#include "data/kline_bar.h"
#include <QString>
#include <vector>
#include <QColor>

struct IndicatorLine {
    std::vector<double> values;  // 与输入K线等长，无效值为NaN
    QColor color;
    QString label;
    double lineWidth = 1.5;
};

struct IndicatorOutput {
    std::vector<IndicatorLine> lines;
    std::vector<double> histogram;  // 柱状图（MACD用），正值红负值绿
    double yMin = 0.0, yMax = 0.0; // 自动计算Y轴范围
};

class TechnicalIndicator {
public:
    virtual ~TechnicalIndicator() = default;
    virtual QString name() const = 0;
    virtual IndicatorOutput compute(const std::vector<KLineBar>& bars) = 0;

protected:
    static double sma(const std::vector<double>& data, int period);
    static double ema(double today, double yesterday, int period);
    static std::vector<double> emaSeries(const std::vector<double>& data,
                                          int period);
};
```

- [ ] **Step 2: 创建 ma.h/cpp**

```cpp
// ma.h
#pragma once
#include "indicator_base.h"

class MA : public TechnicalIndicator {
public:
    explicit MA(const std::vector<int>& periods);
    QString name() const override { return "MA"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;

private:
    std::vector<int> m_periods;
};

// ma.cpp
#include "ma.h"
#include <algorithm>

MA::MA(const std::vector<int>& periods) : m_periods(periods) {}

IndicatorOutput MA::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    // 预定义颜色
    const QColor colors[] = {
        QColor(255,255,255), QColor(255,255,0), QColor(255,0,255),
        QColor(0,255,255), QColor(0,128,255), QColor(128,128,128),
        QColor(255,128,0)
    };

    std::vector<double> closes;
    closes.reserve(bars.size());
    for (const auto& b : bars) closes.push_back(b.close);

    for (size_t pi = 0; pi < m_periods.size(); ++pi) {
        IndicatorLine line;
        line.color = colors[pi % 7];
        line.label = QString("MA%1").arg(m_periods[pi]);
        line.values.resize(bars.size(), NAN);

        int p = m_periods[pi];
        double sum = 0.0;
        for (size_t i = 0; i < bars.size(); ++i) {
            sum += closes[i];
            if (static_cast<int>(i) >= p) sum -= closes[i - p];
            if (static_cast<int>(i) >= p - 1)
                line.values[i] = sum / p;
        }
        out.lines.push_back(line);
    }
    return out;
}
```

- [ ] **Step 3: Commit**

```bash
git add src/indicator/indicator_base.h src/indicator/ma.h src/indicator/ma.cpp
git commit -m "feat: add indicator base class and moving average"
```

---

### Task 4.2: MACD指标

**Files:**
- Create: `f:/stock_operater/src/indicator/macd.h`
- Create: `f:/stock_operater/src/indicator/macd.cpp`

- [ ] **Step 1: 创建 macd.h/cpp**

```cpp
// macd.h
#pragma once
#include "indicator_base.h"

class MACD : public TechnicalIndicator {
public:
    MACD(int fast = 12, int slow = 26, int signal = 9)
        : m_fast(fast), m_slow(slow), m_signal(signal) {}
    QString name() const override { return "MACD"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;
private:
    int m_fast, m_slow, m_signal;
};

// macd.cpp
#include "macd.h"
#include <cmath>

IndicatorOutput MACD::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    if (bars.empty()) return out;

    std::vector<double> closes;
    for (const auto& b : bars) closes.push_back(b.close);
    auto emaFast = emaSeries(closes, m_fast);
    auto emaSlow = emaSeries(closes, m_slow);

    std::vector<double> dif(bars.size(), 0.0);
    for (size_t i = 0; i < bars.size(); ++i)
        dif[i] = emaFast[i] - emaSlow[i];

    auto dea = emaSeries(dif, m_signal);

    IndicatorLine difLine, deaLine;
    difLine.color = QColor(255,255,255);  // 白
    difLine.label = "DIF";
    difLine.values = dif;

    deaLine.color = QColor(255,255,0);    // 黄
    deaLine.label = "DEA";
    deaLine.values = dea;

    out.lines.push_back(difLine);
    out.lines.push_back(deaLine);

    // 柱状图 = 2*(DIF - DEA)
    out.histogram.resize(bars.size());
    for (size_t i = 0; i < bars.size(); ++i)
        out.histogram[i] = 2.0 * (dif[i] - dea[i]);

    return out;
}
```

- [ ] **Step 2: 添加 indicator_base 中 EMA 实现**

```cpp
// 在 indicator_base.h 或单独 indicator_base.cpp 中
double TechnicalIndicator::sma(const std::vector<double>& data, int period) {
    if (static_cast<int>(data.size()) < period) return 0.0;
    double sum = 0.0;
    for (int i = static_cast<int>(data.size()) - period;
         i < static_cast<int>(data.size()); ++i) sum += data[i];
    return sum / period;
}

double TechnicalIndicator::ema(double today, double yesterday, int period) {
    double k = 2.0 / (period + 1);
    return today * k + yesterday * (1 - k);
}

std::vector<double> TechnicalIndicator::emaSeries(
    const std::vector<double>& data, int period) {
    std::vector<double> result(data.size(), 0.0);
    if (data.empty()) return result;

    // 首个EMA值用SMA初始化
    result[period - 1] = sma(
        std::vector<double>(data.begin(), data.begin() + period), period);
    for (size_t i = period; i < data.size(); ++i)
        result[i] = ema(data[i], result[i-1], period);
    return result;
}
```

- [ ] **Step 3: Commit**

```bash
git add src/indicator/macd.h src/indicator/macd.cpp
git commit -m "feat: add MACD indicator"
```

---

### Task 4.3: KDJ, RSI, WR, BOLL指标

**Files:**
- Create: `f:/stock_operater/src/indicator/kdj.h`
- Create: `f:/stock_operater/src/indicator/kdj.cpp`
- Create: `f:/stock_operater/src/indicator/rsi.h`
- Create: `f:/stock_operater/src/indicator/rsi.cpp`
- Create: `f:/stock_operater/src/indicator/wr.h`
- Create: `f:/stock_operater/src/indicator/wr.cpp`
- Create: `f:/stock_operater/src/indicator/boll.h`
- Create: `f:/stock_operater/src/indicator/boll.cpp`
- Create: `f:/stock_operater/tests/test_indicator.cpp`

- [ ] **Step 1: 创建 KDJ**

```cpp
// kdj.h
#pragma once
#include "indicator_base.h"

class KDJ : public TechnicalIndicator {
public:
    KDJ(int n = 9, int m1 = 3, int m2 = 3) : m_n(n), m_m1(m1), m_m2(m2) {}
    QString name() const override { return "KDJ"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;
private:
    int m_n, m_m1, m_m2;
};

// kdj.cpp
#include "kdj.h"
#include <algorithm>

IndicatorOutput KDJ::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    if (bars.empty()) return out;

    std::vector<double> k(bars.size(), 50.0), d(bars.size(), 50.0),
                       j(bars.size(), 50.0);

    for (size_t i = m_n - 1; i < bars.size(); ++i) {
        double highest = bars[i].high, lowest = bars[i].low;
        for (size_t t = i - (m_n - 1); t <= i; ++t) {
            highest = std::max(highest, bars[t].high);
            lowest = std::min(lowest, bars[t].low);
        }
        double rsv = (highest - lowest > 0.001)
            ? (bars[i].close - lowest) / (highest - lowest) * 100.0 : 50.0;
        k[i] = (rsv + (m_m1 - 1) * k[i-1]) / m_m1;
        d[i] = (k[i] + (m_m2 - 1) * d[i-1]) / m_m2;
        j[i] = 3.0 * k[i] - 2.0 * d[i];
    }

    IndicatorLine kLine{{}, QColor(255,255,255), "K", 1.5};
    IndicatorLine dLine{{}, QColor(255,255,0), "D", 1.5};
    IndicatorLine jLine{{}, QColor(255,0,255), "J", 1.5};
    kLine.values = k; dLine.values = d; jLine.values = j;
    out.lines = {kLine, dLine, jLine};
    out.yMin = 0.0; out.yMax = 100.0;
    return out;
}
```

- [ ] **Step 2: 创建 RSI**

```cpp
// rsi.h / rsi.cpp
#pragma once
#include "indicator_base.h"

class RSI : public TechnicalIndicator {
public:
    RSI(int n1 = 6, int n2 = 12, int n3 = 24) : m_n1(n1), m_n2(n2), m_n3(n3) {}
    QString name() const override { return "RSI"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;
private:
    int m_n1, m_n2, m_n3;
    static std::vector<double> calcRSI(const std::vector<double>& closes,
                                        int period);
};

// rsi.cpp
#include "rsi.h"
#include <algorithm>

std::vector<double> RSI::calcRSI(const std::vector<double>& closes,
                                   int period) {
    std::vector<double> result(closes.size(), NAN);
    if (closes.size() < static_cast<size_t>(period + 1)) return result;
    double avgGain = 0.0, avgLoss = 0.0;
    for (size_t i = 1; i <= static_cast<size_t>(period); ++i) {
        double diff = closes[i] - closes[i-1];
        if (diff > 0) avgGain += diff; else avgLoss += -diff;
    }
    avgGain /= period; avgLoss /= period;
    result[period] = avgLoss < 0.0001 ? 100.0 : 100.0 - 100.0/(1.0+avgGain/avgLoss);
    for (size_t i = period + 1; i < closes.size(); ++i) {
        double diff = closes[i] - closes[i-1];
        avgGain = (avgGain * (period-1) + (diff>0?diff:0)) / period;
        avgLoss = (avgLoss * (period-1) + (diff<0?-diff:0)) / period;
        result[i] = avgLoss < 0.0001 ? 100.0 : 100.0-100.0/(1.0+avgGain/avgLoss);
    }
    return result;
}

IndicatorOutput RSI::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    std::vector<double> closes;
    for (const auto& b : bars) closes.push_back(b.close);

    auto rsi6 = calcRSI(closes, m_n1);
    auto rsi12 = calcRSI(closes, m_n2);
    auto rsi24 = calcRSI(closes, m_n3);

    out.lines = {
        {rsi6, QColor(255,255,255), "RSI6", 1.5},
        {rsi12, QColor(255,255,0), "RSI12", 1.5},
        {rsi24, QColor(255,0,255), "RSI24", 1.5}
    };
    out.yMin = 0.0; out.yMax = 100.0;
    return out;
}
```

- [ ] **Step 3: 创建 WR**

```cpp
// wr.h / wr.cpp
#pragma once
#include "indicator_base.h"

class WR : public TechnicalIndicator {
public:
    WR(int n1 = 10, int n2 = 6) : m_n1(n1), m_n2(n2) {}
    QString name() const override { return "WR"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;
private:
    int m_n1, m_n2;
};

// wr.cpp
#include "wr.h"
#include <algorithm>

IndicatorOutput WR::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    if (bars.empty()) return out;
    auto calcWR = [&](int period) {
        std::vector<double> result(bars.size(), NAN);
        for (size_t i = period-1; i < bars.size(); ++i) {
            double h = bars[i].high, l = bars[i].low;
            for (size_t t = i-(period-1); t <= i; ++t) {
                h = std::max(h, bars[t].high);
                l = std::min(l, bars[t].low);
            }
            if (h - l > 0.001)
                result[i] = (h - bars[i].close) / (h - l) * 100.0;
        }
        return result;
    };
    out.lines = {
        {calcWR(m_n1), QColor(255,255,255), "WR1", 1.5},
        {calcWR(m_n2), QColor(255,255,0), "WR2", 1.5}
    };
    out.yMin = 0.0; out.yMax = 100.0;
    return out;
}
```

- [ ] **Step 4: 创建 BOLL**

```cpp
// boll.h / boll.cpp
#pragma once
#include "indicator_base.h"

class BOLL : public TechnicalIndicator {
public:
    BOLL(int period = 20, double multiplier = 2.0)
        : m_period(period), m_mult(multiplier) {}
    QString name() const override { return "BOLL"; }
    IndicatorOutput compute(const std::vector<KLineBar>& bars) override;
private:
    int m_period;
    double m_mult;
};

// boll.cpp
#include "boll.h"
#include <cmath>

IndicatorOutput BOLL::compute(const std::vector<KLineBar>& bars) {
    IndicatorOutput out;
    if (bars.empty()) return out;
    std::vector<double> closes;
    for (const auto& b : bars) closes.push_back(b.close);

    std::vector<double> mid(bars.size(), NAN),
                       upper(bars.size(), NAN),
                       lower(bars.size(), NAN);

    // 中轨 = SMA(close, period)
    for (size_t i = m_period - 1; i < bars.size(); ++i) {
        double sum = 0.0;
        for (int t = static_cast<int>(i) - m_period + 1;
             t <= static_cast<int>(i); ++t) sum += closes[t];
        mid[i] = sum / m_period;

        // 标准差
        double variance = 0.0;
        for (int t = static_cast<int>(i) - m_period + 1;
             t <= static_cast<int>(i); ++t) {
            double diff = closes[t] - mid[i];
            variance += diff * diff;
        }
        double stddev = std::sqrt(variance / m_period);
        upper[i] = mid[i] + m_mult * stddev;
        lower[i] = mid[i] - m_mult * stddev;
    }

    out.lines = {
        {upper, QColor(255,128,0), "UPPER", 1.0},
        {mid,   QColor(255,255,255), "MID", 1.0},
        {lower, QColor(255,128,0), "LOWER", 1.0}
    };
    return out;
}
```

- [ ] **Step 5: 创建 test_indicator.cpp**

```cpp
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
        for (int i = 0; i < 30; ++i) {
            bars[i].open = bars[i].high = bars[i].low = bars[i].close = 10.0 + i;
        }
        MA ma({5, 10, 20});
        auto out = ma.compute(bars);
        QCOMPARE(out.lines.size(), 3);
        // MA5最后一个值应该是 26+27+28+29+30 / 5 = 28
        QVERIFY(std::abs(out.lines[0].values.back() - 28.0) < 0.001);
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
    }

    void testBOLL() {
        std::vector<KLineBar> bars(30);
        for (int i = 0; i < 30; ++i)
            bars[i].close = 50.0 + std::sin(i * 0.5) * 5.0;
        BOLL boll(20, 2.0);
        auto out = boll.compute(bars);
        QCOMPARE(out.lines.size(), 3);
        QVERIFY(out.lines[0].values.back() > out.lines[1].values.back());
        QVERIFY(out.lines[2].values.back() < out.lines[1].values.back());
    }
};

QTEST_MAIN(TestIndicator)
#include "test_indicator.moc"
```

- [ ] **Step 6: 编译测试**

```bash
cmake --build f:/stock_operater/build --target test_indicator
cd f:/stock_operater/build && ctest -R test_indicator -V
```

- [ ] **Step 7: Commit**

```bash
git add src/indicator/kdj.h src/indicator/kdj.cpp src/indicator/rsi.h src/indicator/rsi.cpp src/indicator/wr.h src/indicator/wr.cpp src/indicator/boll.h src/indicator/boll.cpp tests/test_indicator.cpp
git commit -m "feat: add KDJ, RSI, WR, BOLL indicators"
```

---

## Phase 5: K线渲染

### Task 5.1: K线图绘制器

**Files:**
- Create: `f:/stock_operater/src/renderer/kline_painter.h`
- Create: `f:/stock_operater/src/renderer/kline_painter.cpp`

- [ ] **Step 1: 创建 kline_painter.h**

```cpp
#pragma once
#include "data/kline_bar.h"
#include "indicator/indicator_base.h"
#include "indicator/ma.h"
#include <QQuickPaintedItem>
#include <QPainter>
#include <memory>
#include <vector>

struct ViewportConfig {
    double xMin = 0.0;    // 数据索引范围
    double xMax = 100.0;
    double yMin = 0.0;    // 价格范围
    double yMax = 100.0;
    double candleWidth = 8.0;
    double candleSpacing = 2.0;
    bool autoFitY = true; // 自动适配Y轴
};

class KLinePainter : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QColor upColor READ upColor WRITE setUpColor)
    Q_PROPERTY(QColor downColor READ downColor WRITE setDownColor)

public:
    explicit KLinePainter(QQuickItem* parent = nullptr);

    void setData(const std::vector<KLineBar>& bars);
    void setMAIndicator(std::shared_ptr<MA> ma);
    void setSubIndicator(std::shared_ptr<TechnicalIndicator> indicator);
    void setVolumeVisible(bool visible) { m_showVolume = visible; update(); }
    void setIndicatorVisible(bool visible) { m_showIndicator = visible; update(); }
    void setBlindMode(bool blind) { m_blindMode = blind; update(); }

    QColor upColor() const { return m_upColor; }
    QColor downColor() const { return m_downColor; }
    void setUpColor(QColor c) { m_upColor = c; }
    void setDownColor(QColor c) { m_downColor = c; }

    // 从QML调用的推进索引
    Q_INVOKABLE void setVisibleCount(int count);

protected:
    void paint(QPainter* painter) override;

private:
    std::vector<KLineBar> m_bars;
    std::shared_ptr<MA> m_ma;
    std::shared_ptr<TechnicalIndicator> m_subIndicator;
    bool m_showVolume = true;
    bool m_showIndicator = true;
    bool m_blindMode = true;
    int m_visibleCount = 0;
    QColor m_upColor = QColor(255, 50, 50);     // A股：红涨
    QColor m_downColor = QColor(50, 200, 50);   // 绿跌
    ViewportConfig m_viewport;

    void paintCandles(QPainter* p, const QRect& rect);
    void paintVolume(QPainter* p, const QRect& rect);
    void paintIndicator(QPainter* p, const QRect& rect);
    void paintMA(QPainter* p, const QRect& rect, double priceMin,
                  double priceMax);
    void autoFitViewport(const QRect& rect);
    double toScreenY(double price, double priceMin, double priceMax,
                     double top, double bottom) const;
};
```

- [ ] **Step 2: 创建 kline_painter.cpp**

```cpp
#include "kline_painter.h"
#include <algorithm>
#include <cmath>

KLinePainter::KLinePainter(QQuickItem* parent)
    : QQuickPaintedItem(parent) {
    setAntialiasing(true);
    setAcceptedMouseButtons(Qt::AllButtons);
}

void KLinePainter::setData(const std::vector<KLineBar>& bars) {
    m_bars = bars;
    m_visibleCount = static_cast<int>(bars.size());
    update();
}

void KLinePainter::setMAIndicator(std::shared_ptr<MA> ma) {
    m_ma = ma;
    update();
}

void KLinePainter::setSubIndicator(std::shared_ptr<TechnicalIndicator> ind) {
    m_subIndicator = ind;
    update();
}

void KLinePainter::setVisibleCount(int count) {
    m_visibleCount = std::min(count, static_cast<int>(m_bars.size()));
    update();
}

void KLinePainter::paint(QPainter* p) {
    QRect rect(0, 0, static_cast<int>(width()), static_cast<int>(height()));
    p->fillRect(rect, QColor(18, 18, 22)); // 暗色背景

    if (m_bars.empty()) return;

    // 三图比例分配
    int mainHeight = static_cast<int>(height() * 0.6);
    int volHeight = m_showVolume ? static_cast<int>(height() * 0.2) : 0;
    int indHeight = m_showIndicator
        ? static_cast<int>(height()) - mainHeight - volHeight : 0;

    autoFitViewport(QRect(0, 0, static_cast<int>(width()), mainHeight));
    paintCandles(p, QRect(0, 0, static_cast<int>(width()), mainHeight));
    paintMA(p, QRect(0, 0, static_cast<int>(width()), mainHeight),
            m_viewport.yMin, m_viewport.yMax);

    if (m_showVolume)
        paintVolume(p, QRect(0, mainHeight, static_cast<int>(width()), volHeight));

    if (m_showIndicator)
        paintIndicator(p, QRect(0, mainHeight + volHeight,
                       static_cast<int>(width()), indHeight));
}

void KLinePainter::paintCandles(QPainter* p, const QRect& rect) {
    int count = m_visibleCount;
    double cw = m_viewport.candleWidth;
    double cs = m_viewport.candleSpacing;

    for (int i = std::max(0, count - static_cast<int>(width() / (cw + cs)));
         i < count; ++i) {
        const auto& bar = m_bars[i];
        double x = rect.left() + (cw + cs) * i + cs;
        bool isUp = bar.close >= bar.open;
        QColor color = isUp ? m_upColor : m_downColor;

        double openY = toScreenY(bar.open, m_viewport.yMin, m_viewport.yMax,
                                  rect.top(), rect.bottom());
        double closeY = toScreenY(bar.close, m_viewport.yMin, m_viewport.yMax,
                                   rect.top(), rect.bottom());
        double highY = toScreenY(bar.high, m_viewport.yMin, m_viewport.yMax,
                                  rect.top(), rect.bottom());
        double lowY = toScreenY(bar.low, m_viewport.yMin, m_viewport.yMax,
                                 rect.top(), rect.bottom());

        // 上下影线
        p->setPen(QPen(color, 1));
        p->drawLine(QPointF(x + cw/2, highY), QPointF(x + cw/2, lowY));

        // 实体
        double bodyTop = isUp ? closeY : openY;
        double bodyBottom = isUp ? openY : closeY;
        double bodyH = std::max(1.0, bodyBottom - bodyTop);
        p->setBrush(isUp ? color : color);
        p->setPen(Qt::NoPen);
        p->drawRect(QRectF(x, bodyTop, cw, bodyH));
    }
}

void KLinePainter::paintVolume(QPainter* p, const QRect& rect) {
    if (m_bars.empty()) return;
    int count = m_visibleCount;
    double cw = m_viewport.candleWidth;
    double cs = m_viewport.candleSpacing;

    double maxVol = 0.0;
    for (int i = 0; i < count; ++i)
        maxVol = std::max(maxVol, m_bars[i].volume);
    if (maxVol <= 0.0) return;

    for (int i = std::max(0, count - static_cast<int>(width() / (cw + cs)));
         i < count; ++i) {
        const auto& bar = m_bars[i];
        double x = rect.left() + (cw + cs) * i + cs;
        bool isUp = bar.close >= bar.open;
        QColor color = isUp ? m_upColor : m_downColor;
        color.setAlpha(140);

        double volH = (bar.volume / maxVol) * rect.height() * 0.9;
        p->setBrush(color);
        p->setPen(Qt::NoPen);
        p->drawRect(QRectF(x, rect.bottom() - volH, cw, volH));
    }

    // 均量线 VOL5, VOL10
    p->setPen(QPen(QColor(255,255,0), 1));
    std::vector<double> vol5(m_bars.size()), vol10(m_bars.size());
    for (size_t i = 0; i < m_bars.size(); ++i) {
        double sum5 = 0; int n5 = 0;
        for (int t = static_cast<int>(i); t >= 0 && n5 < 5; --t, ++n5)
            sum5 += m_bars[t].volume;
        vol5[i] = n5 > 0 ? sum5 / n5 : 0;
        double sum10 = 0; int n10 = 0;
        for (int t = static_cast<int>(i); t >= 0 && n10 < 10; --t, ++n10)
            sum10 += m_bars[t].volume;
        vol10[i] = n10 > 0 ? sum10 / n10 : 0;
    }
    // 简化：只画最近几个
}

void KLinePainter::paintIndicator(QPainter* p, const QRect& rect) {
    if (!m_subIndicator || m_bars.empty()) return;
    auto output = m_subIndicator->compute(m_bars);

    double yMin = output.yMin, yMax = output.yMax;
    if (yMin >= yMax) {
        for (const auto& line : output.lines) {
            for (size_t i = 0; i < std::min(line.values.size(),
                static_cast<size_t>(m_visibleCount)); ++i) {
                if (!std::isnan(line.values[i])) {
                    yMin = std::min(yMin, line.values[i]);
                    yMax = std::max(yMax, line.values[i]);
                }
            }
        }
    }
    if (yMin >= yMax) { yMin -= 1; yMax += 1; }

    auto toY = [&](double v) {
        return rect.bottom() - (v - yMin) / (yMax - yMin) * rect.height();
    };

    double cw = m_viewport.candleWidth + m_viewport.candleSpacing;
    for (const auto& line : output.lines) {
        p->setPen(QPen(line.color, line.lineWidth));
        QPainterPath path;
        bool started = false;
        for (int i = 0; i < m_visibleCount; ++i) {
            if (std::isnan(line.values[i])) continue;
            double x = rect.left() + cw * i + cw/2;
            double y = toY(line.values[i]);
            if (!started) { path.moveTo(x, y); started = true; }
            else path.lineTo(x, y);
        }
        p->drawPath(path);
    }

    // MACD柱状图
    if (!output.histogram.empty()) {
        for (int i = 0; i < m_visibleCount; ++i) {
            double v = output.histogram[i];
            if (std::isnan(v)) continue;
            double x = rect.left() + cw * i;
            double y0 = toY(0.0);
            double y = toY(v);
            p->setBrush(v >= 0 ? m_upColor : m_downColor);
            p->setPen(Qt::NoPen);
            p->drawRect(QRectF(x, std::min(y0, y), cw * 0.6,
                               std::abs(y - y0)));
        }
    }
}

void KLinePainter::autoFitViewport(const QRect& rect) {
    if (m_bars.empty()) return;
    int count = m_visibleCount;
    m_viewport.yMin = m_bars[0].low;
    m_viewport.yMax = m_bars[0].high;
    for (int i = 0; i < count; ++i) {
        m_viewport.yMin = std::min(m_viewport.yMin, m_bars[i].low);
        m_viewport.yMax = std::max(m_viewport.yMax, m_bars[i].high);
    }
    double padding = (m_viewport.yMax - m_viewport.yMin) * 0.05;
    m_viewport.yMin -= padding;
    m_viewport.yMax += padding;

    m_viewport.candleWidth = std::max(2.0,
        (rect.width() / static_cast<double>(count)) - 2.0);
    m_viewport.candleSpacing = 1.0;
}

double KLinePainter::toScreenY(double price, double priceMin, double priceMax,
                                double top, double bottom) const {
    double ratio = (price - priceMin) / (priceMax - priceMin);
    return bottom - ratio * (bottom - top);
}
```

- [ ] **Step 3: Commit**

```bash
git add src/renderer/kline_painter.h src/renderer/kline_painter.cpp
git commit -m "feat: add K-line painter with 3-panel layout (candles, volume, indicator)"
```

---

## Phase 6: QML UI

### Task 6.1: 主窗口与K线视图

**Files:**
- Create: `f:/stock_operater/assets/qml/main.qml`
- Create: `f:/stock_operater/assets/qml/KLineView.qml`

- [ ] **Step 1: 创建 main.qml**

```qml
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

ApplicationWindow {
    id: mainWindow
    width: 1400
    height: 900
    title: "股票操盘手训练"
    color: "#121216"

    menuBar: MenuBar {
        Menu { title: "帐户"
            Action { text: "管理帐户"; onTriggered: accountDialog.open() }
        }
        Menu { title: "训练"
            Action { text: "开始新训练"; onTriggered: trainingSetup.open() }
            Action { text: "结束当前训练"; onTriggered: trainingSession.stop() }
        }
        Menu { title: "设置"
            Action { text: "偏好设置"; onTriggered: settingsDialog.open() }
        }
        Menu { title: "帮助"
            Action { text: "关于"; onTriggered: aboutDialog.open() }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // 左侧：K线图 (占70%)
        KLineView {
            id: klineView
            Layout.fillWidth: true
            Layout.preferredWidth: parent.width * 0.7
            Layout.fillHeight: true
        }

        // 右侧：交易面板 (占30%)
        TradePanel {
            id: tradePanel
            Layout.preferredWidth: 320
            Layout.fillHeight: true
        }
    }

    // 底部状态栏
    footer: ToolBar {
        RowLayout {
            anchors.fill: parent
            Label {
                text: trainingSession.blindMode
                    ? "训练第 " + trainingSession.elapsedDays + "/"
                      + trainingSession.totalDays + " 天 · 股票已隐藏"
                    : "揭晓: " + trainingSession.revealInfo
                color: "#aaa"
            }
            Item { Layout.fillWidth: true }
            Row {
                spacing: 4
                Button { text: "日线"; onClicked: trainingSession.switchPeriod("DAILY") }
                Button { text: "60分"; onClicked: trainingSession.switchPeriod("MIN60") }
                Button { text: "30分"; onClicked: trainingSession.switchPeriod("MIN30") }
                Button { text: "15分"; onClicked: trainingSession.switchPeriod("MIN15") }
                Button { text: "5分"; onClicked: trainingSession.switchPeriod("MIN5") }
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "▶ 下一根"
                highlighted: true
                onClicked: trainingSession.advance()
                Shortcut { sequence: "Space"; onActivated: trainingSession.advance() }
            }
        }
    }
}
```

- [ ] **Step 2: 创建 KLineView.qml**

```qml
import QtQuick
import QtQuick.Controls
import StockTrainer 1.0

Item {
    id: root

    Column {
        anchors.fill: parent

        // 主图选择器
        Row {
            spacing: 8
            padding: 4
            CheckBox { text: "MA5"; checked: true }
            CheckBox { text: "MA10"; checked: true }
            CheckBox { text: "MA20"; checked: true }
            CheckBox { text: "MA30" }
            CheckBox { text: "MA60"; checked: true }
            CheckBox { text: "MA120" }
            CheckBox { text: "MA250"; checked: true }
        }

        // K线渲染区
        KLinePainter {
            id: klinePainter
            width: parent.width
            height: parent.height - 40

            Component.onCompleted: {
                // 从C++侧传入数据和指标引用
            }
        }

        // 指标选择器
        Row {
            spacing: 8
            padding: 4
            ButtonGroup { id: indicatorGroup }
            Button { text: "MACD"; checkable: true; checked: true
                ButtonGroup.group: indicatorGroup }
            Button { text: "KDJ"; checkable: true
                ButtonGroup.group: indicatorGroup }
            Button { text: "RSI"; checkable: true
                ButtonGroup.group: indicatorGroup }
            Button { text: "WR"; checkable: true
                ButtonGroup.group: indicatorGroup }
            Button { text: "BOLL"; checkable: true
                ButtonGroup.group: indicatorGroup }
        }
    }
}
```

- [ ] **Step 3: Commit**

```bash
git add assets/qml/main.qml assets/qml/KLineView.qml
git commit -m "feat: add main window QML and K-line view component"
```

---

### Task 6.2: 交易面板与设置对话框

**Files:**
- Create: `f:/stock_operater/assets/qml/TradePanel.qml`
- Create: `f:/stock_operater/assets/qml/SettingsDialog.qml`
- Create: `f:/stock_operater/assets/qml/AccountManager.qml`
- Create: `f:/stock_operater/assets/qml/StatisticsView.qml`

- [ ] **Step 1: 创建 TradePanel.qml**

```qml
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: "#1a1a24"
    border.color: "#2a2a3a"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        // 帐户选择
        ComboBox {
            id: accountCombo
            Layout.fillWidth: true
            model: accountManager.accountList
            textRole: "name"
        }

        // 持仓信息
        GroupBox { title: "持仓信息"; Layout.fillWidth: true
            GridLayout { columns: 2
                Label { text: "持仓:"; color: "#aaa" }
                Label { text: accountManager.holdings + "股"; color: "#fff" }
                Label { text: "可用资金:"; color: "#aaa" }
                Label { text: "¥" + accountManager.availableCash.toFixed(2);
                    color: "#fff" }
                Label { text: "成本:"; color: "#aaa" }
                Label { text: "¥" + accountManager.costBasis.toFixed(2);
                    color: "#fff" }
                Label { text: "浮动盈亏:"; color: "#aaa" }
                Label {
                    text: accountManager.floatingPnL.toFixed(2) + "%"
                    color: accountManager.floatingPnL >= 0 ? "#f44" : "#4f4"
                }
            }
        }

        // 买卖操作
        GroupBox { title: "交易操作"; Layout.fillWidth: true
            ColumnLayout { spacing: 8
                RowLayout {
                    Label { text: "手数:"; color: "#aaa" }
                    TextField {
                        id: lotInput
                        Layout.fillWidth: true
                        validator: IntValidator { bottom: 1 }
                        placeholderText: "手动输入手数"
                    }
                }
                Label { text: "快速仓位选择:"; color: "#aaa" }
                RowLayout {
                    Button { text: "1/5"; onClicked: setFraction(0.2) }
                    Button { text: "1/4"; onClicked: setFraction(0.25) }
                    Button { text: "1/3"; onClicked: setFraction(0.333) }
                    Button { text: "1/2"; onClicked: setFraction(0.5) }
                    Button { text: "全仓"; onClicked: setFraction(1.0) }
                }
                RowLayout {
                    Button {
                        text: "买入"
                        Layout.fillWidth: true
                        palette.button: "#cc3333"
                        onClicked: executeTrade("BUY")
                        enabled: tradePanel.canBuy
                    }
                    Button {
                        text: "卖出"
                        Layout.fillWidth: true
                        palette.button: "#33aa33"
                        onClicked: executeTrade("SELL")
                        enabled: tradePanel.canSell
                    }
                }
            }
        }

        // 最近交易
        GroupBox { title: "最近交易"; Layout.fillWidth: true
            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                model: tradePanel.recentTrades
                delegate: Text {
                    text: model.dir + " " + model.volume + "股 @" + model.price
                    color: model.dir === "BUY" ? "#f44" : "#4f4"
                }
            }
        }
    }

    function setFraction(f) {
        tradePanel.calcFraction(f); // C++侧计算并更新lotInput
    }
    function executeTrade(dir) {
        tradePanel.execute(dir, parseInt(lotInput.text) || 0);
    }
}
```

- [ ] **Step 2: 创建 SettingsDialog.qml**

```qml
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    title: "偏好设置"
    width: 500; height: 400

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        GroupBox { title: "TDX数据路径"
            RowLayout {
                TextField { id: tdxPathInput; Layout.fillWidth: true
                    text: config.tdxDataPath }
                Button { text: "浏览..."; onClicked: fileDialog.open() }
            }
        }

        GroupBox { title: "默认训练天数"
            SpinBox { id: trainingDaysInput; from: 1; to: 1000
                value: config.trainingDays }
        }

        GroupBox { title: "股票筛选"
            ColumnLayout {
                CheckBox { id: excludeST; text: "排除ST/*ST";
                    checked: config.excludeST }
                CheckBox { id: excludeBJ; text: "排除北交所";
                    checked: config.excludeBJ }
                CheckBox { id: excludeFunds; text: "排除基金/债券";
                    checked: config.excludeFunds }
            }
        }

        RowLayout {
            Button { text: "保存"; onClicked: { config.save(); root.close() } }
            Button { text: "取消"; onClicked: root.close() }
        }
    }
}
```

- [ ] **Step 3: 创建 AccountManager.qml**

```qml
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: accountDialog
    title: "帐户管理"
    width: 600; height: 450

    ColumnLayout {
        anchors.fill: parent
        // 新建帐户
        RowLayout {
            TextField { id: accountNameInput; placeholderText: "帐户名称" }
            TextField { id: accountDescInput; placeholderText: "策略描述" }
            Button { text: "创建"; onClicked: accountManager.create(
                accountNameInput.text, accountDescInput.text) }
        }

        // 帐户列表
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: accountManager.accountList
            delegate: ItemDelegate {
                width: parent.width
                Column {
                    Text { text: model.name; font.bold: true; color: "#fff" }
                    Text { text: model.description; color: "#aaa";
                        visible: model.description !== "" }
                    Text { text: "收益: " + model.totalReturn + "%";
                        color: model.totalReturn >= 0 ? "#f44" : "#4f4" }
                }
                onClicked: accountManager.select(model.id)
            }
        }
    }
}
```

- [ ] **Step 4: 创建 StatisticsView.qml**

```qml
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: statsDialog
    title: "交易统计"
    width: 700; height: 500

    ColumnLayout {
        anchors.fill: parent

        GridLayout { columns: 3
            Label { text: "累计收益率:"; color: "#aaa" }
            Label { text: stats.totalReturn + "%";
                color: stats.totalReturn >= 0 ? "#f44" : "#4f4" }
            Label {}

            Label { text: "最大回撤:"; color: "#aaa" }
            Label { text: stats.maxDrawdown + "%"; color: "#ff4" }
            Label {}

            Label { text: "夏普比率:"; color: "#aaa" }
            Label { text: stats.sharpeRatio.toFixed(3); color: "#fff" }
            Label {}

            Label { text: "胜率:"; color: "#aaa" }
            Label { text: (stats.winRate * 100).toFixed(1) + "%";
                color: "#fff" }
            Label {}

            Label { text: "盈亏比:"; color: "#aaa" }
            Label { text: stats.profitLossRatio.toFixed(3); color: "#fff" }
            Label {}

            Label { text: "总交易次数:"; color: "#aaa" }
            Label { text: stats.totalTradeCount; color: "#fff" }
            Label {}
        }
    }
}
```

- [ ] **Step 5: Commit**

```bash
git add assets/qml/TradePanel.qml assets/qml/SettingsDialog.qml assets/qml/AccountManager.qml assets/qml/StatisticsView.qml
git commit -m "feat: add trade panel, settings, account manager, and statistics QML"
```

---

## Phase 7: C++/QML 胶水层

### Task 7.1: 上下文绑定与主控制器

**Files:**
- Create: `f:/stock_operater/src/app_controller.h`
- Create: `f:/stock_operater/src/app_controller.cpp`
- Modify: `f:/stock_operater/src/main.cpp`

- [ ] **Step 1: 创建 app_controller.h — QML/C++桥梁**

```cpp
#pragma once
#include <QObject>
#include <QQmlApplicationEngine>
#include <memory>
#include "engine/training_session.h"
#include "engine/trading_engine.h"
#include "engine/account_manager.h"
#include "db/database.h"
#include "data/kline_cache.h"
#include "indicator/ma.h"
#include "utils/config.h"

class AppController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString activeAccountId READ activeAccountId NOTIFY accountChanged)
    Q_PROPERTY(int holdings READ holdings NOTIFY stateChanged)
    Q_PROPERTY(double availableCash READ availableCash NOTIFY stateChanged)
    Q_PROPERTY(double costBasis READ costBasis NOTIFY stateChanged)
    Q_PROPERTY(double floatingPnL READ floatingPnL NOTIFY stateChanged)
    Q_PROPERTY(bool canBuy READ canBuy NOTIFY stateChanged)
    Q_PROPERTY(bool canSell READ canSell NOTIFY stateChanged)
    Q_PROPERTY(QStringList accountList READ accountList NOTIFY accountsChanged)
    Q_PROPERTY(bool blindMode READ blindMode NOTIFY blindModeChanged)
    Q_PROPERTY(int elapsedDays READ elapsedDays NOTIFY stateChanged)
    Q_PROPERTY(int totalDays READ totalDays NOTIFY stateChanged)
    Q_PROPERTY(QString revealInfo READ revealInfo NOTIFY revealChanged)
    Q_PROPERTY(QVariantList recentTrades READ recentTrades NOTIFY tradesChanged)

public:
    explicit AppController(QObject* parent = nullptr);
    bool initialize();

    // QML可调用方法
    Q_INVOKABLE void startTraining(int days);
    Q_INVOKABLE void stopTraining();
    Q_INVOKABLE void advance();
    Q_INVOKABLE void switchPeriod(const QString& periodName);
    Q_INVOKABLE void executeTrade(const QString& dir, int lots);
    Q_INVOKABLE void calcFraction(double fraction);
    Q_INVOKABLE void createAccount(const QString& name, const QString& desc);
    Q_INVOKABLE void deleteAccount(const QString& id);
    Q_INVOKABLE void selectAccount(const QString& id);
    Q_INVOKABLE void saveConfig();
    Q_INVOKABLE QVariantMap getStats(const QString& accountId);

    // 属性获取
    QString activeAccountId() const;
    int holdings() const;
    double availableCash() const;
    double costBasis() const;
    double floatingPnL() const;
    bool canBuy() const;
    bool canSell() const;
    QStringList accountList() const;
    bool blindMode() const { return m_blindMode; }
    int elapsedDays() const;
    int totalDays() const;
    QString revealInfo() const;
    QVariantList recentTrades() const;

signals:
    void accountChanged();
    void stateChanged();
    void accountsChanged();
    void blindModeChanged();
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
    std::shared_ptr<MA> m_ma;
    std::string m_activeAccountId;
    AccountState m_currentState;
    bool m_blindMode = true;
    std::vector<TradeRecord> m_recentTrades;
    int m_pendingLots = 0;

    void updateState();
    static KLinePeriod periodFromString(const QString& s);
};
```

- [ ] **Step 2: 创建 app_controller.cpp — 核心业务逻辑桥接**

```cpp
#include "app_controller.h"
#include <algorithm>

AppController::AppController(QObject* parent)
    : QObject(parent)
    , m_db("data/accounts.db")
    , m_cache(200)
    , m_engine(std::make_unique<TradingEngine>()) {
    m_config = AppConfig::load("config.json");
}

bool AppController::initialize() {
    if (!m_db.open()) {
        emit errorOccurred("数据库初始化失败");
        return false;
    }
    m_accountMgr = std::make_unique<AccountManager>(m_db);
    // 如果没有帐户，创建默认帐户
    auto q = m_db.listAccounts();
    if (!q.next()) {
        m_activeAccountId = m_accountMgr->createAccount("默认帐户", "");
    } else {
        m_activeAccountId = q.value("id").toString().toStdString();
    }
    updateState();
    return true;
}

void AppController::startTraining(int days) {
    m_session = std::make_unique<TrainingSession>(m_config, m_cache);
    if (!m_session->initialize(days)) {
        emit errorOccurred("训练初始化失败，请检查数据路径");
        return;
    }
    m_blindMode = true;
    emit blindModeChanged();
    updateState();
}

void AppController::advance() {
    if (!m_session) return;
    m_session->advance();
    if (m_session->snapshot().state == TrainingState::FINISHED) {
        m_blindMode = false;
        emit blindModeChanged();
        emit revealChanged();
        emit trainingFinished();
        // 保存训练记录
        m_accountMgr->saveSession(m_activeAccountId,
            m_session->revealStock(),
            m_session->snapshot().totalTradingDays,
            (m_currentState.cash - constants::INITIAL_CAPITAL)
                / constants::INITIAL_CAPITAL * 100.0);
    }
    updateState();
}

void AppController::executeTrade(const QString& dir, int lots) {
    if (!m_session) return;
    TradeDirection td = (dir == "BUY") ? TradeDirection::BUY : TradeDirection::SELL;
    int volume = lots * constants::LOT_SIZE;

    TradeResult result;
    if (td == TradeDirection::BUY) {
        // 涨停检查
        if (TradingEngine::isLimitUp(m_session->getPrevBar(),
                m_session->getCurrentBar(), m_session->snapshot().board)) {
            emit errorOccurred("涨停板，无法买入");
            return;
        }
        result = m_engine->buy(m_currentState, volume,
            m_session->getCurrentBar(), m_session->snapshot().dailyIndex,
            m_session->snapshot().stockCode, m_session->snapshot().currentPeriod,
            m_session->snapshot().board);
    } else {
        if (TradingEngine::isLimitDown(m_session->getPrevBar(),
                m_session->getCurrentBar(), m_session->snapshot().board)) {
            emit errorOccurred("跌停板，无法卖出");
            return;
        }
        result = m_engine->sell(m_currentState, volume,
            m_session->getCurrentBar(), m_session->snapshot().dailyIndex,
            m_session->snapshot().stockCode, m_session->snapshot().currentPeriod,
            m_session->snapshot().board);
    }

    if (!result.success) {
        emit errorOccurred(QString::fromStdString(result.errorMessage));
        return;
    }

    m_accountMgr->updateAfterTrade(m_activeAccountId, result, td);
    m_recentTrades.push_back(result.record);
    if (m_recentTrades.size() > 20) m_recentTrades.erase(m_recentTrades.begin());
    emit tradesChanged();
    updateState();
}

void AppController::calcFraction(double fraction) {
    if (!m_session) return;
    m_pendingLots = TradingEngine::calcBuyVolume(m_currentState.cash,
        m_session->getCurrentBar().close, fraction) / constants::LOT_SIZE;
}

void AppController::updateState() {
    if (m_accountMgr)
        m_accountMgr->getAccountState(m_activeAccountId, m_currentState);
    emit stateChanged();
}

// Getter implementations...
double AppController::availableCash() const { return m_currentState.cash; }
int AppController::holdings() const { return m_currentState.holdings; }
double AppController::costBasis() const { return m_currentState.costBasis; }
double AppController::floatingPnL() const {
    if (!m_session || m_currentState.holdings <= 0) return 0.0;
    double currentPrice = m_session->getCurrentBar().close;
    return (currentPrice - m_currentState.costBasis) / m_currentState.costBasis * 100.0;
}
bool AppController::canBuy() const { return m_session != nullptr && m_blindMode; }
bool AppController::canSell() const { return m_currentState.holdings > 0 && m_blindMode; }

void AppController::switchPeriod(const QString& periodName) {
    if (m_session) m_session->switchPeriod(periodFromString(periodName));
}

KLinePeriod AppController::periodFromString(const QString& s) {
    if (s == "DAILY")  return KLinePeriod::DAILY;
    if (s == "MIN60")  return KLinePeriod::MIN60;
    if (s == "MIN30")  return KLinePeriod::MIN30;
    if (s == "MIN15")  return KLinePeriod::MIN15;
    if (s == "MIN5")   return KLinePeriod::MIN5;
    return KLinePeriod::DAILY;
}
```

- [ ] **Step 3: 更新 main.cpp — 注入 AppController**

```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "app_controller.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);

    AppController controller;
    if (!controller.initialize()) return -1;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("appController", &controller);
    engine.rootContext()->setContextProperty("tradePanel", &controller);
    engine.rootContext()->setContextProperty("accountManager", &controller);
    engine.rootContext()->setContextProperty("trainingSession", &controller);
    engine.rootContext()->setContextProperty("config", &controller);

    const QUrl url("qrc:/StockTrainer/assets/qml/main.qml");
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
        &app, [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl)
                QCoreApplication::exit(-1);
        }, Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}
```

- [ ] **Step 4: Commit**

```bash
git add src/app_controller.h src/app_controller.cpp src/main.cpp
git commit -m "feat: add C++/QML bridge controller"
```

---

## Phase 8: 集成与验证

### Task 8.1: 完整编译与端到端测试

- [ ] **Step 1: 完整编译**

```bash
cd f:/stock_operater
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

Expected: 编译无错误。

- [ ] **Step 2: 运行全部单元测试**

```bash
cd f:/stock_operater/build && ctest -V
```

Expected: 所有测试通过（test_reader, test_engine, test_merger, test_indicator, test_account）。

- [ ] **Step 3: 检查基本启动**

```bash
f:/stock_operater/build/src/StockTrainer.exe &
```

Expected: 窗口正常显示，无崩溃。

- [ ] **Step 4: 创建默认 config.json**

```json
{
    "tdx_data_path": "F:/new_tdx",
    "training_days": 60,
    "selected_ma_periods": [5, 10, 20, 60, 250],
    "exclude_st": true,
    "exclude_bj": true,
    "exclude_funds": true,
    "commission_rate": 0.00025,
    "stamp_tax_rate": 0.001,
    "default_period": "daily"
}
```

- [ ] **Step 5: Commit**

```bash
git add config.json
git commit -m "chore: full build verification and default config"
```

---

## 实现顺序总结

| 阶段 | 内容 | 依赖 |
|------|------|------|
| Phase 1 | 项目骨架、数据类型、常量 | 无 |
| Phase 2 | TDX读取器、分钟线、合并器、缓存 | Phase 1 |
| Phase 3 | 交易引擎、配置、数据库、帐户、训练会话 | Phase 2 |
| Phase 4 | 指标基类、MA、MACD、KDJ、RSI、WR、BOLL | Phase 1 |
| Phase 5 | K线渲染器 | Phase 1+4 |
| Phase 6 | QML UI 组件 | Phase 1 |
| Phase 7 | C++/QML 胶水层 | Phase 2-6 |
| Phase 8 | 集成编译与测试 | Phase 7 |

Phase 1-4 可部分并行开发（Phase 4 指标层与 Phase 2-3 独立）。
