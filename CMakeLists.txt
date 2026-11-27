cmake_minimum_required(VERSION 3.29)
project(cutil VERSION 0.0.4 LANGUAGES C)

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/cutil.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/include/cutil.h"
    @ONLY
)

add_library(cutil
    src/cutil.c
    src/string.c
    src/stack.c
    src/error.c
)

set_target_properties(cutil PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    POSITION_INDEPENDENT_CODE ON
)

target_include_directories(cutil
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    PUBLIC
        "${CMAKE_CURRENT_BINARY_DIR}/include"
)

# Keep strict warnings active when developing cutil standalone,
# without breaking downstream consumers using different compilers.
if(PROJECT_IS_TOP_LEVEL)
    target_compile_options(cutil PRIVATE
        -Wall
        -Wextra
        -Werror=format-security
    )
endif()

option(CUTIL_BUILD_TESTS "Build cutil test suite" ${PROJECT_IS_TOP_LEVEL})
if(CUTIL_BUILD_TESTS)
    enable_testing()
    add_executable(cutil_test test/main.c)
    set_target_properties(cutil_test PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_link_libraries(cutil_test PRIVATE cutil)
    add_test(NAME cutil_test COMMAND cutil_test)
endif()
