cmake_minimum_required(VERSION 3.21)
project(sql_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SQL_ENGINE_SANITIZE    "Enable ASan + UBSan" OFF)
option(SQL_ENGINE_BUILD_TESTS "Build tests"         ON)
option(SQL_ENGINE_BUILD_BENCH "Build benchmarks"    ON)

add_library(sql_engine_flags INTERFACE)
target_compile_options(sql_engine_flags INTERFACE -Wall -Wextra -Wpedantic)
if(SQL_ENGINE_SANITIZE)
  target_compile_options(sql_engine_flags INTERFACE
    -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(sql_engine_flags INTERFACE -fsanitize=address,undefined)
endif()

add_subdirectory(src)

if(SQL_ENGINE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
if(SQL_ENGINE_BUILD_BENCH)
  add_subdirectory(bench)
endif()