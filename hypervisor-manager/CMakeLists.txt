cmake_minimum_required(VERSION 3.28)
project(hypervisor-manager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(hypervisor-manager STATIC
    src/HypervisorManager.cpp
    src/WhpxBackend.cpp
    src/NativeBackend.cpp
)

target_include_directories(hypervisor-manager PUBLIC include)
target_link_libraries(hypervisor-manager PUBLIC appex::engine-core)
