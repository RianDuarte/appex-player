cmake_minimum_required(VERSION 3.28)
project(vm-manager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(vm-manager STATIC
    src/VmManager.cpp
    src/VirtualMemory.cpp
    src/VirtualCpu.cpp
    src/VmExitHandler.cpp
    src/BootManager.cpp
    src/HealthMonitor.cpp
    src/VirtioDevice.cpp
    src/VirtioMmioDevice.cpp
    src/VirtioBlock.cpp
    src/VirtioSerial.cpp
    src/VirtioNet.cpp
)

target_include_directories(vm-manager PUBLIC include)
target_link_libraries(vm-manager PUBLIC
    appex::engine-core
    hypervisor-manager
)

if(BUILD_POC)
    add_executable(whpx-poc
        poc/WhpxPoc.cpp
    )
    target_link_libraries(whpx-poc PRIVATE vm-manager)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_executable(vm-manager-tests
        tests/VmManagerTest.cpp
    )
    target_link_libraries(vm-manager-tests PRIVATE vm-manager engine-core)
    target_include_directories(vm-manager-tests PRIVATE ${CMAKE_SOURCE_DIR}/engine-core/include)
    add_test(NAME vm-manager-tests COMMAND vm-manager-tests)
endif()
