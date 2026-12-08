cmake_minimum_required(VERSION 3.16)
project(Stockline VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SQLite3 REQUIRED)

add_library(stockline_core
    src/Database.cpp
    src/Money.cpp
    src/ProductRepository.cpp
    src/SaleService.cpp)
target_include_directories(stockline_core PUBLIC include)

if(TARGET SQLite3::SQLite3)
    target_link_libraries(stockline_core PUBLIC SQLite3::SQLite3)
else()
    target_link_libraries(stockline_core PUBLIC SQLite::SQLite3)
endif()

add_executable(stockline src/main.cpp src/Console.cpp src/App.cpp)
target_link_libraries(stockline PRIVATE stockline_core)

enable_testing()
add_executable(stockline_tests tests/tests.cpp)
target_link_libraries(stockline_tests PRIVATE stockline_core)
add_test(NAME core COMMAND stockline_tests)

if(NOT MSVC)
    target_compile_options(stockline_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(stockline PRIVATE -Wall -Wextra -Wpedantic)
endif()