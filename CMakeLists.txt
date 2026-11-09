cmake_minimum_required(VERSION 3.31)
project(cutil VERSION 0.0.3 LANGUAGES C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/cutil.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/include/cutil.h"
    @ONLY
)

set(CFLAGS
    -pipe
    -Wall
    -Werror=format-security
    -fexceptions
    -fasynchronous-unwind-tables
    -fstack-protector-strong
    -fstack-clash-protection
    -flto
)

if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
    list(APPEND CFLAGS -mbranch-protection=standard)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64)$")
    list(APPEND CFLAGS -fcf-protection=full)
endif()

set(LDFLAGS
    -flto
    -Wl,-z,relro
    -Wl,-z,now
    -Wl,-z,noexecstack
    -Wl,-z,defs
    -Wl,-z,pack-relative-relocs
)

string(TOUPPER "${CMAKE_BUILD_TYPE}" UPPER_BUILD_TYPE)
if(CMAKE_BUILD_TYPE AND NOT "${UPPER_BUILD_TYPE}" STREQUAL "DEBUG")
    list(APPEND CFLAGS -Wp,-D_FORTIFY_SOURCE=3)
endif()

add_library(cutil SHARED src/cutil.c src/string.c src/stack.c src/error.c)

set_target_properties(cutil PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)
target_compile_options(cutil PRIVATE ${CFLAGS})
target_link_options(cutil PRIVATE ${LDFLAGS})

target_include_directories(cutil
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    PUBLIC
        "${CMAKE_CURRENT_BINARY_DIR}/include"
)

if(BUILD_TESTING)
    message(STATUS "Test suite inclusion enabled.")

    add_executable(cutil_test test/main.c)
    target_compile_options(cutil_test PRIVATE ${CFLAGS})
    target_link_options(cutil_test PRIVATE ${LDFLAGS} -pie)
    target_link_libraries(cutil_test PRIVATE cutil)
endif()
