qt_policy(SET QTP0001 NEW)

qt_add_executable(StockTrainer
    main.cpp
    app_controller.cpp
    app_controller.h
    data/tdx_reader.cpp
    data/tdx_minute_reader.cpp
    data/kline_cache.cpp
    data/bar_merger.cpp
    engine/trading_engine.cpp
    engine/training_session.cpp
    engine/account_manager.cpp
    indicator/indicator_base.cpp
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
    Qt6::Core Qt6::Quick Qt6::Qml Qt6::Sql Qt6::Widgets Qt6::QuickControls2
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
