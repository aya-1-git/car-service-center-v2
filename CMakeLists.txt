cmake_minimum_required(VERSION 3.10)
project(CarServiceCenter)

set(CMAKE_CXX_STANDARD 17)

include_directories(
    .
    center
    ds
    entities
    ui
)

file(GLOB_RECURSE SOURCES
    "main.cpp"
    "center/*.cpp"
    "ds/*.cpp"
    "entities/*.cpp"
    "ui/*.cpp"
)

add_executable(CarServiceCenter ${SOURCES})

