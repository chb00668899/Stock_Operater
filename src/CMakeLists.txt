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

set_target_properties(StockTrainer PROPERTIES
    WIN32_EXECUTABLE TRUE
)
target_include_directories(StockTrainer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(StockTrainer PRIVATE
    Qt6::Core Qt6::Quick Qt6::Qml Qt6::Sql Qt6::Widgets Qt6::QuickControls2
)

# Post-build: copy QML files, config, qt.conf, and run.bat to output directory
add_custom_command(TARGET StockTrainer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/qt.conf"
        "$<TARGET_FILE_DIR:StockTrainer>/qt.conf"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/config.json"
        "$<TARGET_FILE_DIR:StockTrainer>/config.json"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/qml"
        "$<TARGET_FILE_DIR:StockTrainer>/qml"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/run.bat.in"
        "$<TARGET_FILE_DIR:StockTrainer>/run.bat"
)

qt_add_qml_module(StockTrainer
    URI StockTrainer
    VERSION 1.0
    QML_FILES
        qml/main.qml
        qml/KLineView.qml
        qml/TradePanel.qml
        qml/AccountManager.qml
        qml/StatisticsView.qml
        qml/SettingsDialog.qml
)
