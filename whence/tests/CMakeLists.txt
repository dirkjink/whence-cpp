# Functional tests of the program: in-tree against the built target, or
# standalone against an installed binary:
#   cmake -S whence/tests -B build/whence-tests -DCMAKE_PROGRAM_PATH=<install-prefix>/bin
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(whence-tests LANGUAGES NONE)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
if(TARGET whence)
  set(whence_exe $<TARGET_FILE:whence>)
else()
  # Only the given CMAKE_PROGRAM_PATH, never the PATH, and looked up anew
  # on every configure: a stale or system-wide whence would test the wrong
  # binary.
  find_program(whence_exe whence REQUIRED NO_CACHE NO_DEFAULT_PATH
    PATHS ${CMAKE_PROGRAM_PATH})
endif()

# Each test runs the program through expect-output.cmake, which checks the
# exit code and the whole output.
set(expect ${CMAKE_COMMAND} -DPROGRAM=${whence_exe})
set(expect_script -P ${CMAKE_CURRENT_SOURCE_DIR}/expect-output.cmake)

# What is tested: the program greets the name given as its first argument.
# Success criteria: `whence CMake` prints exactly the line "Hello, <CMake>!"
#   and exits with 0.
# Why it matters: it runs the built or the installed binary, as a user does.
add_test(NAME whence-tests.basics
  COMMAND ${expect} -DARGS=CMake "-DEXPECTED=Hello, <CMake>!" ${expect_script})

# What is tested: the program without arguments greets the default name.
# Success criteria: `whence` prints exactly the line "Hello, <World>!" and
#   exits with 0.
# Why it matters: the default is documented behavior; it must not turn into
#   an empty name or a crash on a missing argument.
add_test(NAME whence-tests.default-name
  COMMAND ${expect} "-DEXPECTED=Hello, <World>!" ${expect_script})
