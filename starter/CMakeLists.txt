cmake_minimum_required(VERSION 3.16)
project(trl LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Checked build: address and undefined-behaviour sanitizers plus the standard
# library's own debug checks. Used by the "checked-build" CI job (GCC or Clang).
option(TRL_CHECKED "Build with sanitizers and libstdc++ debug mode" OFF)
if(TRL_CHECKED AND NOT MSVC)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer -D_GLIBCXX_DEBUG)
  add_link_options(-fsanitize=address,undefined)
endif()

# Windows gives programs a small stack (1 MB). Ask for 8 MB, like Linux.
if(WIN32)
  if(MSVC)
    add_link_options(/STACK:8388608)
  else()
    add_link_options(-Wl,--stack,8388608)
  endif()
endif()

add_library(trl_core
  src/lexer.cpp
  src/parser.cpp
  src/checker.cpp
  src/eval.cpp
  src/convert.cpp
  src/grains.cpp
  src/diagnostics.cpp
  src/report.cpp)
target_include_directories(trl_core PUBLIC include)
if(MSVC)
  target_compile_options(trl_core PRIVATE /W4)
else()
  target_compile_options(trl_core PRIVATE -Wall -Wextra)
endif()

add_executable(trl src/cli.cpp)
target_link_libraries(trl PRIVATE trl_core)

add_executable(compare_rejects tools/compare_rejects.cpp)

enable_testing()
foreach(name lexer parser checker golden_check eval convert runs fuzz mine)
  add_executable(test_${name} tests/test_${name}.cpp)
  target_link_libraries(test_${name} PRIVATE trl_core)
  target_include_directories(test_${name} PRIVATE tests)
  target_compile_definitions(test_${name} PRIVATE TRL_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
  add_test(NAME ${name} COMMAND test_${name})
  set_tests_properties(${name} PROPERTIES TIMEOUT 120)
endforeach()
