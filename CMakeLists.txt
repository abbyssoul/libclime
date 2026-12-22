cmake_minimum_required(VERSION 3.15)
# A Conan build passes the version on the command line. Standalone builds can do the same.
set(CLIME_CORE_VERSION "0.6.2")
if(CLIME_VERSION)
  string(REGEX MATCH "^[0-9]+[.][0-9]+[.][0-9]+" CLIME_CORE_VERSION "${CLIME_VERSION}")
endif()
project(clime VERSION "${CLIME_CORE_VERSION}"
  DESCRIPTION "Command line arguments parser for modern C++"
  LANGUAGES CXX
)

# With a plain cmake invocation the toolchain first loads during project().
if(NOT CLIME_VERSION)
  set(CLIME_VERSION "${PROJECT_VERSION}")
endif()

option(COVERAGE "Generate coverage data" OFF)
option(SANITIZE "Enable 'sanitize' compiler flag" OFF)
option(PROFILE "Enable profile information" OFF)
option(PKG_CONFIG "Enable installation of pkgconfig file" OFF)
option(CLIME_BUILD_TESTS "Build unit tests (requires GTest)" ON)
option(CLIME_BUILD_EXAMPLES "Build examples" ON)

# A shared library on Windows exports every symbol: the sources carry no export annotations.
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

# Include common compile flag
include(cmake/compile_flags.cmake)
include(GNUInstallDirs)

find_package(libsolace CONFIG REQUIRED)
find_package(libtextparse CONFIG REQUIRED)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# Configure the project:
if(PKG_CONFIG)
  file(RELATIVE_PATH CLIME_PREFIX_RELATIVE "${CMAKE_INSTALL_FULL_LIBDIR}/pkgconfig" "${CMAKE_INSTALL_PREFIX}")
  configure_file(lib${PROJECT_NAME}.pc.in lib${PROJECT_NAME}.pc @ONLY)
endif()

# ---------------------------------
# Build project dependencies
# ---------------------------------
add_subdirectory(src)

# Test and example targets are EXCLUDE_FROM_ALL themselves. Their directories must not be: the Visual Studio
# generator leaves targets of an EXCLUDE_FROM_ALL directory out of the top-level solution, so
# `cmake --build --target test_clime` can not find them.
if (CLIME_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()

if (CLIME_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

# Install include headers
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# Install pkgconfig descriptor
if (PKG_CONFIG)
  install(FILES ${CMAKE_CURRENT_BINARY_DIR}/lib${PROJECT_NAME}.pc
      DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
endif()

# ---------------------------------
# Show build configuration status:
# ---------------------------------
message(STATUS "BUILD_TYPE: ${CMAKE_BUILD_TYPE}")
message(STATUS "CXXFLAGS: ${CMAKE_CXX_FLAGS}")
message(STATUS "SANITIZE: ${SANITIZE}")
message(STATUS "COVERAGE: ${COVERAGE}")
