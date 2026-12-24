# Compiles libwhence/private/platform_config.test.cpp for every target the
# platform configuration header knows, and for two it rejects, with Clang's
# --target, syntax only (rule PLAT-6). The macros a compiler predefines for a
# target are then Clang's own for that target, not a list written here; the
# test source includes nothing but the header, so no SDK or system header of
# the target is needed. With LIBWHENCE_TEST_SYNTAX_ONLY, the test source checks
# the flags with a static_assert.
#
#   cmake -DCOMPILER=<clang++> -DINCLUDE_DIR=<dir> -DSOURCE=<file>
#         -P libwhence-check-targets.cmake
#
# One line per target: <name>|<triple>|<options>|<expected>, where
# <expected> is "<os flag> <compiler flag>" or "error: <regular expression>".
# A line whose options remove __clang__ simulates another compiler on that
# target, from the macros Clang leaves: MSVC (_MSC_VER) and GCC (__GNUC__).
cmake_minimum_required(VERSION 3.28...4.4)

set(targets
  "linux|x86_64-linux-gnu||OS_LINUX COMPILER_CLANG"
  "macos|arm64-apple-macos13||OS_MACOS COMPILER_CLANG"
  "macos-gcc (simulated)|arm64-apple-macos13|-U__clang__|OS_MACOS COMPILER_GCC"
  "windows-clang-cl|x86_64-pc-windows-msvc||OS_WINDOWS COMPILER_CLANG"
  "windows-msvc (simulated)|x86_64-pc-windows-msvc|-U__clang__|OS_WINDOWS COMPILER_MSVC"
  "windows-mingw-clang|x86_64-w64-mingw32||OS_WINDOWS COMPILER_CLANG"
  "windows-mingw-gcc (simulated)|x86_64-w64-mingw32|-U__clang__|OS_WINDOWS COMPILER_GCC"
  "android|aarch64-linux-android||error: unsupported operating system"
  "ios|arm64-apple-ios17||error: unsupported operating system")

set(failures "")
foreach(line IN LISTS targets)
  string(REPLACE "|" ";" fields "${line}")
  list(GET fields 0 name)
  list(GET fields 1 triple)
  list(GET fields 2 options)
  list(GET fields 3 expected)
  separate_arguments(options UNIX_COMMAND "${options}")
  if(expected MATCHES "^error: (.*)$")
    set(error "${CMAKE_MATCH_1}")
    set(flags "")
  else()
    set(error "")
    separate_arguments(flags UNIX_COMMAND "${expected}")
    list(GET flags 0 os)
    list(GET flags 1 compiler)
    set(flags "-DLIBWHENCE_TEST_EXPECTED_OS=${os}" "-DLIBWHENCE_TEST_EXPECTED_COMPILER=${compiler}")
  endif()
  execute_process(
    COMMAND "${COMPILER}" "--target=${triple}" -std=c++20 -fsyntax-only "-I${INCLUDE_DIR}"
            -DLIBWHENCE_TEST_SYNTAX_ONLY ${flags} ${options} "${SOURCE}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE output)
  if(error STREQUAL "")
    if(result STREQUAL "0")
      message(STATUS "${name} (${triple}): ${expected}, as expected")
    else()
      list(APPEND failures "${name}")
      message("${name} (${triple}): expected ${expected}, but:\n${output}")
    endif()
  elseif(NOT result STREQUAL "0" AND output MATCHES "${error}")
    message(STATUS "${name} (${triple}): rejected, as expected")
  else()
    list(APPEND failures "${name}")
    message("${name} (${triple}): expected the error '${error}', but:\n${output}")
  endif()
endforeach()
if(failures)
  list(JOIN failures ", " failures)
  message(FATAL_ERROR "targets that the header does not report as expected: ${failures}")
endif()
