cmake_minimum_required(VERSION 3.28)
project(APPEXPlayer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(spdlog REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(protobuf REQUIRED)
find_package(Vulkan REQUIRED)

option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_POC "Build PoC executables" ON)
option(ENABLE_DX12 "Enable DirectX 12 backend" ON)

add_subdirectory(engine-core)
add_subdirectory(hypervisor-manager)
add_subdirectory(vm-manager)
add_subdirectory(render-bridge)
add_subdirectory(input-engine)
add_subdirectory(profile-manager)
add_subdirectory(telemetry)

# Main executable (development)
add_executable(appex
    src/main.cpp
)
target_link_libraries(appex PRIVATE engine-core vm-manager hypervisor-manager)
