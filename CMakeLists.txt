cmake_minimum_required(VERSION 4.4)
project(luau_experiment CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(luau_experiment
    src/main.cpp
)

target_include_directories(luau_experiment PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
