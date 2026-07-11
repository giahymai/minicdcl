cmake_minimum_required(VERSION 3.16)
project(minicdcl CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O2")
set(CMAKE_CXX_FLAGS_DEBUG   "-O0 -g -fsanitize=address,undefined")

# --- core library ---
add_library(minicdcl_core
  src/solver.cpp
  src/dimacs.cpp
)
target_include_directories(minicdcl_core PUBLIC include)

# --- solver binary ---
add_executable(minicdcl src/main.cpp)
target_link_libraries(minicdcl PRIVATE minicdcl_core)

# --- encoders ---
add_executable(encode-coloring encode/coloring.cpp)

# --- tests ---
enable_testing()
add_executable(test_solver test/test_solver.cpp)
target_link_libraries(test_solver PRIVATE minicdcl_core)
add_test(NAME solver_tests COMMAND test_solver)
