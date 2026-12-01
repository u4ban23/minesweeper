cmake_minimum_required(VERSION 4.4)
project(minesweeper)

set(CMAKE_CXX_STANDARD 20)

find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_image CONFIG REQUIRED)

add_executable(minesweeper main.cpp)

target_link_libraries(minesweeper PRIVATE
        SDL3::SDL3
        SDL3_image::SDL3_image
)

file(COPY resources DESTINATION ${CMAKE_BINARY_DIR})