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
        ${CMAKE_SOURCE_DIR}/src/indicator/indicator_base.cpp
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
        Qt6::Core Qt6::Gui Qt6::Test Qt6::Sql
    )
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endforeach()
