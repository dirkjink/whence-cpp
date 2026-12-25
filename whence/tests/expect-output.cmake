# SPDX-FileCopyrightText: 2026 dirkjink
#
# SPDX-License-Identifier: MIT

# Runs a program and checks its exit code and its output, for the functional
# tests in CMakeLists.txt next to this file. CTest's PASS_REGULAR_EXPRESSION
# would ignore the exit code: a program that printed the right line and then
# failed or crashed would pass.
#
#   cmake -DPROGRAM=<path> "-DARGS=<arg>;..." [-DEXIT_CODE=<n>]
#         [-DEXPECTED_FILE=<file>] [-DEXPECTED_ERROR=<text>]
#         [-DABSENT_FILE=<file>] -P expect-output.cmake
#
# Passes if the program exits with <n> (default 0), prints exactly the
# content of <file> on stdout (nothing without a file) and, on stderr, a
# text that contains <text> (nothing without a text). The program must not
# create the file given as ABSENT_FILE.
if(NOT DEFINED EXIT_CODE)
  set(EXIT_CODE 0)
endif()
set(expected "")
if(DEFINED EXPECTED_FILE)
  file(READ "${EXPECTED_FILE}" expected)
endif()
if(DEFINED ABSENT_FILE)
  file(REMOVE "${ABSENT_FILE}")
endif()
execute_process(
  COMMAND "${PROGRAM}" ${ARGS}
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE error)
# The SBOM names the version that wrote it; a release must not change the
# expected file.
string(REGEX REPLACE "Tool: whence-[0-9.]+" "Tool: whence-0.0.0" output "${output}")
if(NOT result STREQUAL EXIT_CODE)
  message(FATAL_ERROR "${PROGRAM} exited with '${result}', expected ${EXIT_CODE}: ${error}")
endif()
if(NOT output STREQUAL expected)
  message(FATAL_ERROR "${PROGRAM} printed '${output}', expected '${expected}'")
endif()
if(DEFINED EXPECTED_ERROR)
  string(FIND "${error}" "${EXPECTED_ERROR}" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "${PROGRAM} reported '${error}', expected '${EXPECTED_ERROR}' in it")
  endif()
elseif(NOT error STREQUAL "")
  message(FATAL_ERROR "${PROGRAM} reported '${error}', expected nothing on stderr")
endif()
if(DEFINED ABSENT_FILE AND EXISTS "${ABSENT_FILE}")
  message(FATAL_ERROR "${PROGRAM} wrote ${ABSENT_FILE}")
endif()
