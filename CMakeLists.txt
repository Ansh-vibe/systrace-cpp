cmake_minimum_required(VERSION 3.16)
project(systrace CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra)

add_library(systrace_core
  src/parser.cpp src/stats.cpp src/anomaly.cpp src/analyzer.cpp src/report.cpp)
target_include_directories(systrace_core PUBLIC include)

add_executable(systrace src/main.cpp)
target_link_libraries(systrace PRIVATE systrace_core)

add_executable(systrace_naive tools/naive_main.cpp)
target_link_libraries(systrace_naive PRIVATE systrace_core)

add_executable(systrace_tests tests/test_main.cpp)
target_link_libraries(systrace_tests PRIVATE systrace_core)

enable_testing()
add_test(NAME systrace_tests COMMAND systrace_tests)
