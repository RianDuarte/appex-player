cmake_minimum_required(VERSION 3.28)
project(input-engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(input-engine STATIC
    src/InputEngine.cpp
    src/RawInputHandler.cpp
    src/MouseProcessor.cpp
    src/AntiJitter.cpp
)

target_include_directories(input-engine PUBLIC include)
target_link_libraries(input-engine PUBLIC appex::engine-core)

if(BUILD_POC)
    add_executable(raw-input-poc
        poc/RawInputPoc.cpp
    )
    target_link_libraries(raw-input-poc PRIVATE input-engine)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_test(NAME input-engine-tests COMMAND input-engine-tests)
endif()
