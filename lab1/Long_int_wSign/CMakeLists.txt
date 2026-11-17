cmake_minimum_required(VERSION 3.16)
project(lab1_bigint LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTS "Собирать unit-тесты" ON)
option(ENABLE_COVERAGE "Собирать с инструментацией покрытия (GCC/Clang)" OFF)

# Библиотека: класс BigInt и консольное меню (без main, чтобы её можно было тестировать).
add_library(bigint_lib
    src/bigint/BigInt.cpp
    src/cli/Cli.cpp)
target_include_directories(bigint_lib PUBLIC src)

if(MSVC)
    target_compile_options(bigint_lib PUBLIC /W4 /utf-8)
else()
    target_compile_options(bigint_lib PUBLIC -Wall -Wextra -Wpedantic -Wconversion)
endif()

if(ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(bigint_lib PUBLIC --coverage -O0 -g)
    target_link_options(bigint_lib PUBLIC --coverage)
endif()

# Консольное приложение.
add_executable(bigint_app src/cli/main.cpp)
target_link_libraries(bigint_app PRIVATE bigint_lib)

# Unit-тесты.
if(BUILD_TESTS)
    enable_testing()
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.5.2)
    FetchContent_MakeAvailable(Catch2)

    add_executable(bigint_tests
        tests/test_bigint.cpp
        tests/test_cli.cpp)
    target_link_libraries(bigint_tests PRIVATE bigint_lib Catch2::Catch2WithMain)

    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
    include(Catch)
    catch_discover_tests(bigint_tests)
endif()
