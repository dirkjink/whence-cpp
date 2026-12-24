# Runs a program and checks both its exit code and its whole output, for
# the functional tests in CMakeLists.txt next to this file. CTest's
# PASS_REGULAR_EXPRESSION would ignore the exit code: a program that
# printed the right line and then failed or crashed would pass.
#
#   cmake -DPROGRAM=<path> "-DARGS=<arg>;..." "-DEXPECTED=<line>"
#         -P expect-output.cmake
#
# Passes if the program exits with 0 and prints exactly <line> and a
# newline on stdout.
execute_process(
  COMMAND "${PROGRAM}" ${ARGS}
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output)
if(NOT result STREQUAL "0")
  message(FATAL_ERROR "${PROGRAM} exited with '${result}', expected 0")
endif()
if(NOT output STREQUAL "${EXPECTED}\n")
  message(FATAL_ERROR "${PROGRAM} printed '${output}', expected '${EXPECTED}' and a newline")
endif()
