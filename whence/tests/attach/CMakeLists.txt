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

# What is tested: the two programs, each with its own inventory.
# Success criteria: both exit with 0; what they check is in their sources.
# Why it matters: whence-tests.attach passes only if these do.
add_test(NAME plain COMMAND plain)
add_test(NAME complete COMMAND complete)
