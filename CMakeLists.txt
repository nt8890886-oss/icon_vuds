cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 20)

project(XoayIcon)

# Lấy Geode SDK
include(FetchContent)
FetchContent_Declare(
    geode
    GIT_REPOSITORY https://github.com/geode-sdk/geode.git
    GIT_TAG main
)
FetchContent_MakeAvailable(geode)

# Thêm file code
add_library(${PROJECT_NAME} SHARED src/main.cpp)

# Cài đặt Geode
geode_mod(${PROJECT_NAME})
