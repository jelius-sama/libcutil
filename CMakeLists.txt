cmake_minimum_required(VERSION 3.31)
project(cutil VERSION 0.0.1)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/cutil.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/include/cutil.h"
    @ONLY
)

add_library(cutil SHARED src/cutil.c src/version.c)

target_include_directories(cutil
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"

    PUBLIC
        "${CMAKE_CURRENT_BINARY_DIR}/include"
)

add_executable(cutil_test test/main.c)
target_link_libraries(cutil_test PRIVATE cutil)
