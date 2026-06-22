cmake_minimum_required(VERSION 3.18.1)

project("fallalgo")

add_library(
    fallalgo
    SHARED
    gate.c
)

set_target_properties(fallalgo PROPERTIES
    OUTPUT_NAME "fallalgo"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/libs"
)

find_library(log-lib log)
target_link_libraries(fallalgo ${log-lib})

target_compile_options(fallalgo PRIVATE -Wall -Wextra -O2)