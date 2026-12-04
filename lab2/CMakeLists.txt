cmake_minimum_required(VERSION 3.16)
project(lab2_rental LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTS "Собирать unit-тесты" ON)
option(ENABLE_COVERAGE "Собирать с инструментацией покрытия (GCC/Clang)" OFF)

# Библиотека предметной области и консольного меню (без main, чтобы её можно было тестировать).
add_library(rental_lib
    src/Dates.cpp
    src/Money.cpp
    src/Contacts.cpp
    src/Documents.cpp
    src/Customer.cpp
    src/Items.cpp
    src/Inventory.cpp
    src/Pricing.cpp
    src/Booking.cpp
    src/Finance.cpp
    src/Contract.cpp
    src/Maintenance.cpp
    src/Staff.cpp
    src/Handover.cpp
    src/Feedback.cpp
    src/Reports.cpp
    src/Service.cpp)
target_include_directories(rental_lib PUBLIC include)

if(MSVC)
    target_compile_options(rental_lib PUBLIC /W4 /utf-8)
else()
    target_compile_options(rental_lib PUBLIC -Wall -Wextra -Wpedantic -Wconversion)
endif()

if(ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(rental_lib PUBLIC --coverage -O0 -g)
    target_link_options(rental_lib PUBLIC --coverage)
endif()

# Консольное приложение.
add_executable(rental_app src/main.cpp src/Cli.cpp)
target_link_libraries(rental_app PRIVATE rental_lib)

# Unit-тесты.
if(BUILD_TESTS)
    enable_testing()
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.5.2)
    FetchContent_MakeAvailable(Catch2)

    file(GLOB TEST_SOURCES CONFIGURE_DEPENDS tests/*.cpp)
    add_executable(rental_tests ${TEST_SOURCES} src/Cli.cpp)
    target_link_libraries(rental_tests PRIVATE rental_lib Catch2::Catch2WithMain)

    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
    include(Catch)
    catch_discover_tests(rental_tests)
endif()
