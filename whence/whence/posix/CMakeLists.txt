# SPDX-FileCopyrightText: 2026 dirkjink
#
# SPDX-License-Identifier: MIT

# Linux and macOS. Contributes to the targets of the package (CMK-11).
target_sources(whence_objects PRIVATE
  console.cpp
  process.cpp)

if(BUILD_TESTING AND WHENCE_BUILD_TESTS)
  add_executable(whence.posix.process.test process.test.cpp)
  target_link_libraries(whence.posix.process.test PRIVATE whence_objects)
  add_test(NAME whence.posix.process.test COMMAND whence.posix.process.test)
endif()
