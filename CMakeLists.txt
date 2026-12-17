cmake_minimum_required(VERSION 3.16)
project(train_signal_sim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

# Turn on warnings. Treat them seriously: fix them rather than ignore them.
add_compile_options(-Wall -Wextra -Wpedantic)

# The simulator logic lives in a library so the program and the tests share it.
add_library(train_sim_core
  src/Block.cpp
  src/Signal.cpp
  src/Train.cpp
  src/Interlocking.cpp
  src/Config.cpp
  src/CsvLogger.cpp
)
target_include_directories(train_sim_core PUBLIC include)

add_executable(train_sim src/main.cpp)
target_link_libraries(train_sim PRIVATE train_sim_core)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
option(BUILD_TESTS "Build the unit tests" ON)
if(BUILD_TESTS)
  # Use GoogleTest from the system if it is installed
  # (sudo apt install libgtest-dev), otherwise download it.
  find_package(GTest QUIET)
  if(GTest_FOUND)
    message(STATUS "Using installed GoogleTest")
  else()
    message(STATUS "GoogleTest not installed, downloading it")
    include(FetchContent)
    FetchContent_Declare(
      googletest
      URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
      DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
  endif()

  enable_testing()
  add_executable(unit_tests
    tests/test_signal.cpp
    tests/test_block.cpp
    tests/test_interlocking.cpp
    tests/test_config.cpp
  )
  target_link_libraries(unit_tests PRIVATE train_sim_core GTest::gtest_main)
  include(GoogleTest)
  gtest_discover_tests(unit_tests)

  # End-to-end check: the sample fault scenario runs with no safety violation.
  add_test(NAME example_fault_run
    COMMAND train_sim ${CMAKE_SOURCE_DIR}/config/fault_demo.cfg
            --log ${CMAKE_BINARY_DIR}/fault_demo_log.csv --quiet)
endif()

# Script check: replay the fault from that run's log (needs Python 3).
if(BUILD_TESTS)
  find_package(Python3 COMPONENTS Interpreter QUIET)
  set_tests_properties(example_fault_run PROPERTIES FIXTURES_SETUP fault_log)
  if(Python3_FOUND)
    add_test(NAME replay_fault_script
      COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/replay_fault.py
              --log ${CMAKE_BINARY_DIR}/fault_demo_log.csv
              --config ${CMAKE_SOURCE_DIR}/config/fault_demo.cfg
              --sim $<TARGET_FILE:train_sim>)
    set_tests_properties(replay_fault_script PROPERTIES FIXTURES_REQUIRED fault_log)
  endif()
endif()
