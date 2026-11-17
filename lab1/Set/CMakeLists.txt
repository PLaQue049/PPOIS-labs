cmake_minimum_required(VERSION 3.16)
project(lab1_sets LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTS "Собирать unit-тесты" ON)
option(ENABLE_COVERAGE "Собирать с инструментацией покрытия (GCC/Clang)" OFF)

# Библиотека: классы Set и Element и консольное меню (без main, чтобы её можно было тестировать).
add_library(sets_lib
    src/sets/Element.cpp
    src/sets/Set.cpp
    src/sets/Parser.cpp
    src/cli/Cli.cpp)
target_include_directories(sets_lib PUBLIC src)

if(MSVC)
    target_compile_options(sets_lib PUBLIC /W4 /utf-8)
else()
    target_compile_options(sets_lib PUBLIC -Wall -Wextra -Wpedantic -Wconversion)
endif()

if(ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(sets_lib PUBLIC --coverage -O0 -g)
    target_link_options(sets_lib PUBLIC --coverage)
endif()

# Консольное приложение.
add_executable(sets_app src/cli/main.cpp)
target_link_libraries(sets_app PRIVATE sets_lib)

# Unit-тесты.
if(BUILD_TESTS)
    enable_testing()
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.5.2)
    FetchContent_MakeAvailable(Catch2)

    add_executable(sets_tests
        tests/test_element.cpp
        tests/test_set.cpp
        tests/test_parser.cpp
        tests/test_cli.cpp)
    target_link_libraries(sets_tests PRIVATE sets_lib Catch2::Catch2WithMain)

    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
    include(Catch)
    catch_discover_tests(sets_tests)
endif()
