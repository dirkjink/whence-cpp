# SPDX-FileCopyrightText: 2026 dirkjink
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libwhence/libwhence/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libwhence VERSION 0.1.0
  DESCRIPTION "Reads the third-party components that vcpkg installed for an application"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libwhence in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBWHENCE_BUILD_TESTS "Build libwhence unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBWHENCE_BUILD_API_DOCS "Add the target libwhence_api_docs (requires Doxygen)" OFF)
option(LIBWHENCE_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBWHENCE_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBWHENCE_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
endif()

include(GenerateExportHeader)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# --- Version compatibility ------------------------------------------------------
# Semantic versioning: a new major version may break the API and ABI, and so
# may every new minor version while the major version is 0. The soname and
# the installed package's compatibility follow that: libwhence.so.0.1 and
# SameMinorVersion during 0.x, libwhence.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libwhence_soversion 0.${PROJECT_VERSION_MINOR})
  set(libwhence_compatibility SameMinorVersion)
else()
  set(libwhence_soversion ${PROJECT_VERSION_MAJOR})
  set(libwhence_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libwhence.a / libwhence.so, imported as whence::whence.
add_library(libwhence)
add_library(whence::whence ALIAS libwhence)
set_target_properties(libwhence PROPERTIES
  OUTPUT_NAME               whence
  EXPORT_NAME               whence
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libwhenced.a next to libwhence.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libwhence_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libwhence/...> prefix.
generate_export_header(libwhence
  BASE_NAME        libwhence
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libwhence/export.hpp)
configure_file(libwhence/version.hpp.in ${PROJECT_BINARY_DIR}/libwhence/version.hpp @ONLY)

# All file sets are created here, in the package root, with explicit base dirs.
# A subdirectory that created one first would get its own directory as base
# dir and silently install its headers without the <libwhence/...> prefix.
target_sources(libwhence
  PRIVATE
    libwhence/cpp.cpp
    libwhence/libwhence.cpp
    libwhence/osv.cpp
    libwhence/private/cpp_text.cpp
    libwhence/private/files.cpp
    libwhence/private/json.cpp
    libwhence/private/sha256.cpp
    libwhence/report.cpp
  # Public API. Base dir is the package root, so the
  # include path is <libwhence/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libwhence/cpp.hpp
      libwhence/libwhence.hpp
      libwhence/osv.hpp
      libwhence/report.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libwhence/export.hpp
      ${PROJECT_BINARY_DIR}/libwhence/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libwhence/private/cpp_text.hpp
      libwhence/private/files.hpp
      libwhence/private/json.hpp
      libwhence/private/sha256.hpp)

target_compile_features(libwhence PUBLIC cxx_std_23)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libwhence PUBLIC LIBWHENCE_STATIC_DEFINE)
endif()

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libwhence_type libwhence TYPE)
if(BUILD_TESTING AND LIBWHENCE_BUILD_TESTS AND libwhence_type STREQUAL "STATIC_LIBRARY")
  set(libwhence_unit_tests ON)
else()
  set(libwhence_unit_tests OFF)
endif()

# libwhence_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libwhence/private/json.test.cpp -> target libwhence.private.json.test
function(libwhence_add_unit_test source)
  if(NOT libwhence_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libwhence)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libwhence_add_unit_test(libwhence/libwhence.test.cpp)
libwhence_add_unit_test(libwhence/cpp.test.cpp)
libwhence_add_unit_test(libwhence/osv.test.cpp)
libwhence_add_unit_test(libwhence/report.test.cpp)
libwhence_add_unit_test(libwhence/private/cpp_text.test.cpp)
libwhence_add_unit_test(libwhence/private/json.test.cpp)
libwhence_add_unit_test(libwhence/private/sha256.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (https://dirkjink.github.io/cmake-canonical/spec/testing/, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   fuzz/regression_main.cpp, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBWHENCE_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libwhence/private/json.fuzz.cpp -> target libwhence.private.json.fuzz
function(libwhence_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBWHENCE_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libwhence)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libwhence_unit_tests)
    add_executable(${name} ${source} ${PROJECT_SOURCE_DIR}/fuzz/regression_main.cpp)
    target_link_libraries(${name} PRIVATE libwhence)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libwhence_add_fuzz_target(libwhence/libwhence.fuzz.cpp)
libwhence_add_fuzz_target(libwhence/osv.fuzz.cpp)
libwhence_add_fuzz_target(libwhence/private/json.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBWHENCE_BUILD_API_DOCS)
  include(cmake/libwhence-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
install(TARGETS libwhence EXPORT libwhence-targets
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libwhence-targets
  NAMESPACE   whence::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libwhence)
configure_package_config_file(cmake/libwhence-config.cmake.in
  ${PROJECT_BINARY_DIR}/libwhence-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libwhence)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libwhence-config-version.cmake
  COMPATIBILITY ${libwhence_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libwhence-config.cmake
    ${PROJECT_BINARY_DIR}/libwhence-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libwhence)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libwhence)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBWHENCE_BUILD_TESTS)
  if(NOT libwhence_unit_tests)
    message(STATUS "libwhence: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
