cmake_minimum_required(VERSION 3.28)
project(engine-core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(engine-core STATIC
    src/Engine.cpp
    src/ModuleManager.cpp
    src/EventBus.cpp
    src/ConfigManager.cpp
    src/Logger.cpp
    src/IpcServer.cpp
    src/AppexHyperClient.cpp
)

target_include_directories(engine-core PUBLIC include modules)
target_link_libraries(engine-core PUBLIC
    spdlog::spdlog
    nlohmann_json::nlohmann_json
)

# Create an alias for other modules to link against
add_library(appex::engine-core ALIAS engine-core)

if(BUILD_TESTS)
    enable_testing()
    add_executable(engine-core-tests
        tests/EventBusTest.cpp
        tests/ConfigManagerTest.cpp
    )
    target_link_libraries(engine-core-tests PRIVATE engine-core)
    add_test(NAME engine-core-tests COMMAND engine-core-tests)
endif()
