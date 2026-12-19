cmake_minimum_required(VERSION 3.16)
project(SaeroYer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Qt 6: Charts ve SerialPort ayri bilesenlerdir, kurulumda isaretlenmis olmali
find_package(Qt6 REQUIRED COMPONENTS Widgets SerialPort Charts)

add_executable(SaeroYer
    main.cpp
    mainwindow.h
    mainwindow.cpp
    telemetryparser.h
    telemetryparser.cpp
)

target_link_libraries(SaeroYer PRIVATE Qt6::Widgets Qt6::SerialPort Qt6::Charts)
