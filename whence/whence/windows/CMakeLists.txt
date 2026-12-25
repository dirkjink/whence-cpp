# SPDX-FileCopyrightText: 2026 dirkjink
#
# SPDX-License-Identifier: MIT

# Windows. Contributes to the targets of the package (CMK-11).
target_sources(whence_objects PRIVATE
  console.cpp
  process.cpp)

# The manifest makes UTF-8 the code page of the program, so that arguments and
# paths with other than ASCII characters arrive intact. CMake hands it to the
# linker of MSVC only.
if(MSVC)
  target_sources(whence PRIVATE whence.manifest)
endif()

if(BUILD_TESTING AND WHENCE_BUILD_TESTS)
  add_executable(whence.windows.process.test process.test.cpp)
  target_link_libraries(whence.windows.process.test PRIVATE whence_objects)
  add_test(NAME whence.windows.process.test COMMAND whence.windows.process.test)
endif()
