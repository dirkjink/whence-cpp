# SPDX-FileCopyrightText: 2026 dirkjink
#
# SPDX-License-Identifier: MIT

# An application that uses whence_attach(), configured, built and run by the
# test whence-tests.attach, which says where the package whence is.
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(whence-tests-attach VERSION 1.0.0 LANGUAGES CXX)
enable_testing()

find_package(whence CONFIG REQUIRED)

# In place of the vcpkg toolchain.
set(VCPKG_INSTALLED_DIR "${DATA}/installed")
set(VCPKG_TARGET_TRIPLET x64-linux)

add_executable(plain plain.cpp)
whence_attach(plain)

add_executable(complete complete.cpp)
whence_attach(complete
  SOURCE_URL "https://example.org/src/"
  EMBED_SOURCES
  PORTS "${DATA}/ports" "${DATA}/ports-as-built")

# What is tested: whence_attach() without options.
# Success criteria: the program finds the two components with their licenses,
#   sources and port files in itself, without the files' content and without
#   a source URL; exit code 0.
# Why it matters: it is the shortest call, and it must embed no more than
#   asked for.
add_test(NAME plain COMMAND plain)

# What is tested: whence_attach() with SOURCE_URL, EMBED_SOURCES and PORTS.
# Success criteria: the program finds the source URL and the content of the
#   patch and the port file in itself; exit code 0.
# Why it matters: the application passes these sources on from its binary.
add_test(NAME complete COMMAND complete)
