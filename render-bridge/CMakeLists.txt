cmake_minimum_required(VERSION 3.28)
project(render-bridge LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(render-bridge STATIC
    src/RenderBridge.cpp
    src/VulkanRenderer.cpp
    src/FramePacer.cpp
)

target_include_directories(render-bridge PUBLIC include)
target_link_libraries(render-bridge PUBLIC
    appex::engine-core
    Vulkan::Vulkan
)

if(BUILD_POC)
    find_package(glfw3 QUIET)
    if(glfw3_FOUND)
        add_executable(vulkan-poc
            poc/VulkanPoc.cpp
        )
        target_link_libraries(vulkan-poc PRIVATE
            render-bridge
            Vulkan::Vulkan
            glfw3
        )
    else()
        message(WARNING "glfw3 not found. Vulkan PoC will not be built.")
    endif()
endif()

if(BUILD_TESTS)
    enable_testing()
    add_test(NAME render-bridge-tests COMMAND render-bridge-tests)
endif()
