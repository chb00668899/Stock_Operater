cmake_minimum_required(VERSION 3.20)
project(StockTrainer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(POLICY CMP0194)
  cmake_policy(SET CMP0194 NEW)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Quick Qml Sql Widgets QuickControls2 Test)

add_subdirectory(src)
add_subdirectory(tests)
