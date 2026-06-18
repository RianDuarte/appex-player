cmake_minimum_required(VERSION 3.28)
project(profile-manager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(profile-manager STATIC
    src/ProfileManager.cpp
)

target_include_directories(profile-manager PUBLIC include)
target_link_libraries(profile-manager PUBLIC appex::engine-core)
