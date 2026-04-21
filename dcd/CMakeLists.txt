cmake_minimum_required(VERSION 3.16)
project(DeadCodeDetector VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra
    $<$<CONFIG:Debug>:-g -fsanitize=address,undefined>
    $<$<CONFIG:Release>:-O2>)
add_link_options(
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>)

include_directories(include)

add_executable(dcd
    src/main.cpp
    src/lexer.cpp
    src/ast.cpp
    src/parser.cpp
    src/analyzer.cpp
)
