cmake_minimum_required(VERSION 3.16)

project(lessjson VERSION 0.1.0 LANGUAGES CXX)

set(LESSJSON_CXX_STANDARD 17 CACHE STRING "C++ standard")
set(LESSJSON_BUILD_TESTS OFF CACHE BOOL "Build Catch2 test suite")

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD ${LESSJSON_CXX_STANDARD})
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Library ---

add_library(lessjson
  src/json_reader.cpp
  src/json_writer.cpp
  src/formatting.cpp
)

target_include_directories(lessjson
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_options(lessjson PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang>:
    -Wall;-Wextra;-Wpedantic;-Wshadow;-Wnon-virtual-dtor;-Wformat=2;-fstack-protector-strong;-Wno-unused-function>
)

# --- Tests (opt-in) ---

if(LESSJSON_BUILD_TESTS)
  if(NOT TARGET Catch2::Catch2WithMain)
    find_package(Catch2 3 REQUIRED)
  endif()

  enable_testing()

  add_executable(lessjson_tests tests/test_json.cpp)
  target_link_libraries(lessjson_tests PRIVATE lessjson Catch2::Catch2WithMain)
  target_include_directories(lessjson_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
  include(CTest)
  include(Catch)
  catch_discover_tests(lessjson_tests)
endif()

# --- Install ---

include(GNUInstallDirs)

install(TARGETS lessjson
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
