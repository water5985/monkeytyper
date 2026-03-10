cmake_minimum_required(VERSION 3.30)
project(prcpp)
set(CMAKE_CXX_STANDARD 20)
include(FetchContent)
FetchContent_Declare(
        fmt
        GIT_REPOSITORY https://github.com/fmtlib/fmt
        GIT_TAG 11.1.4
)
FetchContent_Declare(
        SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.0.0
        GIT_SHALLOW ON
        EXCLUDE_FROM_ALL
        SYSTEM
)
FetchContent_MakeAvailable(fmt)
FetchContent_MakeAvailable(SFML)
add_executable(prcpp main.cpp)
target_link_libraries(prcpp fmt SFML::Graphics)