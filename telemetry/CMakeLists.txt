cmake_minimum_required(VERSION 3.28)
project(telemetry LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(telemetry STATIC
    src/Telemetry.cpp
)

target_include_directories(telemetry PUBLIC include)
target_link_libraries(telemetry PUBLIC appex::engine-core)
