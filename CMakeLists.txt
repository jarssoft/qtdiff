cmake_minimum_required(VERSION 3.16)

project(imagediff LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Gui)

add_executable(imagediff main.cpp)
target_link_libraries(imagediff PRIVATE Qt6::Gui)
