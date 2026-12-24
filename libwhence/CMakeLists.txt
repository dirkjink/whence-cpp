cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libwhence/libwhence/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libwhence VERSION 0.1.0
  DESCRIPTION "Greets by name; the library package of the template workspace"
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
  message(FATAL_ERROR "LIBWHENCE_FUZZING requires Clang (libFuzzer); use the preset fuzz with CXX=clang++")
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
    libwhence/libwhence.cpp
    libwhence/core/text.cpp
    libwhence/details/format.cpp
  # Public API and public-facing details. Base dir is the package root, so the
  # include path is <libwhence/...> in the build tree and after installation;
  # subdirectories are kept: <libwhence/core/text.hpp>.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libwhence/libwhence.hpp
      libwhence/core/text.hpp
      libwhence/details/format.hpp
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
      libwhence/private/platform_config.hpp
      libwhence/private/platform.hpp)

target_compile_features(libwhence PUBLIC cxx_std_20)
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
# libwhence/details/format.test.cpp -> target libwhence.details.format.test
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
libwhence_add_unit_test(libwhence/core/text.test.cpp)
libwhence_add_unit_test(libwhence/details/format.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   fuzz/regression_main.cpp, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBWHENCE_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libwhence/core/text.fuzz.cpp -> target libwhence.core.text.fuzz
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

libwhence_add_fuzz_target(libwhence/core/text.fuzz.cpp)

# --- Platform-specific implementation ---------------------------------------------
# The one place where a subdirectory gets its own CMakeLists.txt: it is added
# conditionally. It only contributes sources and unit tests to libwhence; target,
# file sets and properties stay here.
set(LIBWHENCE_PLATFORM "auto" CACHE STRING "Platform implementation: auto, posix or generic")
set_property(CACHE LIBWHENCE_PLATFORM PROPERTY STRINGS auto posix generic)
if(LIBWHENCE_PLATFORM STREQUAL "auto")
  if(UNIX)
    set(libwhence_platform posix)
  else()
    set(libwhence_platform generic)
  endif()
elseif(LIBWHENCE_PLATFORM MATCHES "^(posix|generic)$")
  set(libwhence_platform ${LIBWHENCE_PLATFORM})
else()
  message(FATAL_ERROR "LIBWHENCE_PLATFORM must be auto, posix or generic, not '${LIBWHENCE_PLATFORM}'")
endif()
add_subdirectory(libwhence/${libwhence_platform})

# --- Platform configuration ---------------------------------------------------------
# libwhence/private/platform_config.hpp is the one file that tests the
# compiler's and the platform's macros (PLAT-4); code reads its flags with
# LIBWHENCE_IS(<flag>) (PLAT-5). Its unit test compares the flags with what
# CMake found; the tests below it show that a mistake does not compile and,
# with Clang, that the header names every target it knows (PLAT-6). They call
# the compiler directly with GCC's and Clang's options, so not with MSVC's
# (TOOL-5).
if(libwhence_unit_tests)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(libwhence_expected_os OS_LINUX)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    set(libwhence_expected_os OS_MACOS)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(libwhence_expected_os OS_WINDOWS)
  else()
    set(libwhence_expected_os UNSUPPORTED_OS)
  endif()
  if(CMAKE_CXX_COMPILER_ID MATCHES "^(Clang|AppleClang|IntelLLVM)$")
    set(libwhence_expected_compiler COMPILER_CLANG)
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(libwhence_expected_compiler COMPILER_GCC)
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(libwhence_expected_compiler COMPILER_MSVC)
  else()
    set(libwhence_expected_compiler UNSUPPORTED_COMPILER)
  endif()
  # CMAKE_CXX_COMPILER_VERSION as whence::details::compiler_version counts:
  # major * 10'000'000 + minor * 100'000 + patch (13.3.0, 19.40.33811.0).
  string(REGEX MATCH "^([0-9]+)(\\.([0-9]+))?(\\.([0-9]+))?" unused "${CMAKE_CXX_COMPILER_VERSION}")
  set(libwhence_version_parts "${CMAKE_MATCH_1}" "${CMAKE_MATCH_3}" "${CMAKE_MATCH_5}")
  list(TRANSFORM libwhence_version_parts REPLACE "^$" "0")
  list(GET libwhence_version_parts 0 libwhence_major)
  list(GET libwhence_version_parts 1 libwhence_minor)
  list(GET libwhence_version_parts 2 libwhence_patch)
  math(EXPR libwhence_expected_compiler_version
    "${libwhence_major} * 10000000 + ${libwhence_minor} * 100000 + ${libwhence_patch}")
  libwhence_add_unit_test(libwhence/private/platform_config.test.cpp)
  target_compile_definitions(libwhence.private.platform_config.test PRIVATE
    LIBWHENCE_TEST_EXPECTED_OS=${libwhence_expected_os}
    LIBWHENCE_TEST_EXPECTED_COMPILER=${libwhence_expected_compiler}
    LIBWHENCE_TEST_EXPECTED_COMPILER_VERSION=${libwhence_expected_compiler_version})
endif()
if(libwhence_unit_tests AND NOT MSVC)
  set(libwhence_compile_check ${CMAKE_COMMAND}
    -DCOMPILER=${CMAKE_CXX_COMPILER} -DINCLUDE_DIR=${PROJECT_SOURCE_DIR})
  set(libwhence_compile_check_script -P ${PROJECT_SOURCE_DIR}/cmake/libwhence-expect-compile-error.cmake)

  # What is tested: a flag name that does not exist, read in #if.
  # Success criteria: platform_config.test.cpp with the flag OS_LINUXX does
  #   not compile, and the diagnostic is the preprocessor's (GCC: "missing
  #   binary operator", Clang: the undefined LIBWHENCE_FLAG_OS_LINUXX).
  # Why it matters: with #ifdef or a flag defined as 0 or 1, a mistyped name
  #   is false and the code silently takes the other branch (PLAT-5).
  add_test(NAME libwhence.private.platform_config.unknown-flag
    COMMAND ${libwhence_compile_check}
      "-DOPTIONS=-DLIBWHENCE_TEST_EXPECTED_OS=OS_LINUXX -DLIBWHENCE_TEST_EXPECTED_COMPILER=${libwhence_expected_compiler}"
      -DSOURCE=${PROJECT_SOURCE_DIR}/libwhence/private/platform_config.test.cpp
      "-DEXPECTED=missing binary operator|LIBWHENCE_FLAG_OS_LINUXX"
      ${libwhence_compile_check_script})

  # What is tested: a file that reads a flag without including the header.
  # Success criteria: platform_config_not_included.cpp does not compile, and
  #   the diagnostic is the preprocessor's (GCC: "missing binary operator",
  #   Clang: the undefined LIBWHENCE_IS).
  # Why it matters: a forgotten include would otherwise make every flag false
  #   in that file, the mistake -Wundef catches only where whoever builds
  #   switches it on (PLAT-5).
  add_test(NAME libwhence.private.platform_config.not-included
    COMMAND ${libwhence_compile_check}
      -DSOURCE=${PROJECT_SOURCE_DIR}/libwhence/private/platform_config_not_included.cpp
      "-DEXPECTED=missing binary operator|LIBWHENCE_IS"
      ${libwhence_compile_check_script})

  # What is tested: the header on a target it does not know, simulated by
  #   removing the macros it recognizes an operating system by (__linux__,
  #   __APPLE__, _WIN32), so that the test holds on each of them.
  # Success criteria: platform_config.test.cpp does not compile, with the
  #   header's own message "unsupported operating system".
  # Why it matters: a target the header does not know must stop the build,
  #   not leave every operating system flag undefined or false (PLAT-4).
  add_test(NAME libwhence.private.platform_config.unsupported-os
    COMMAND ${libwhence_compile_check}
      "-DOPTIONS=-U__linux__ -U__APPLE__ -U_WIN32 -DLIBWHENCE_TEST_EXPECTED_OS=${libwhence_expected_os} -DLIBWHENCE_TEST_EXPECTED_COMPILER=${libwhence_expected_compiler}"
      -DSOURCE=${PROJECT_SOURCE_DIR}/libwhence/private/platform_config.test.cpp
      "-DEXPECTED=unsupported operating system"
      ${libwhence_compile_check_script})
endif()
if(libwhence_unit_tests AND NOT MSVC AND CMAKE_CXX_COMPILER_ID MATCHES "^(Clang|AppleClang)$")
  # What is tested: the header compiled for Linux, macOS, Windows with
  #   clang-cl and with MinGW, MSVC and GCC simulated there, and for Android
  #   and iOS, with Clang's --target (cmake/libwhence-check-targets.cmake).
  # Success criteria: each known target compiles with the flags of its
  #   operating system and compiler, checked by a static_assert, and Android
  #   and iOS stop with "unsupported operating system".
  # Why it matters: the workspace builds on Linux only (TOOL-2); this is the
  #   one check that the macOS and Windows branches name their targets,
  #   from the macros Clang predefines for them (PLAT-6).
  add_test(NAME libwhence.private.platform_config.targets
    COMMAND ${CMAKE_COMMAND}
      -DCOMPILER=${CMAKE_CXX_COMPILER} -DINCLUDE_DIR=${PROJECT_SOURCE_DIR}
      -DSOURCE=${PROJECT_SOURCE_DIR}/libwhence/private/platform_config.test.cpp
      -P ${PROJECT_SOURCE_DIR}/cmake/libwhence-check-targets.cmake)
endif()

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

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBWHENCE_BUILD_TESTS)
  if(NOT libwhence_unit_tests)
    message(STATUS "libwhence: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
