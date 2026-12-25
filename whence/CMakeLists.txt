# SPDX-FileCopyrightText: 2026 dirkjink
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(whence VERSION 0.1.0 LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(WHENCE_BUILD_TESTS "Build whence unit and functional tests" ${PROJECT_IS_TOP_LEVEL})

include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

# In a workspace build the target comes from the sibling package; standalone
# it is found as an installed package. Same name in both cases.
if(NOT TARGET whence::whence)
  find_package(libwhence 0.1 CONFIG REQUIRED)
endif()

# Everything except main() goes into an object library, so unit tests can link
# the program's internals without a second compilation.
add_library(whence_objects OBJECT)
target_sources(whence_objects
  PRIVATE
    whence/options.cpp
    whence/output.cpp
    whence/vulnerabilities.cpp
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      whence/options.hpp
      whence/output.hpp
      whence/private/console.hpp
      whence/private/process.hpp
      whence/vulnerabilities.hpp)
target_compile_features(whence_objects PUBLIC cxx_std_23)
target_link_libraries(whence_objects PUBLIC whence::whence)
# std::getenv() is standard C++; the C runtime of Windows warns about it
# nevertheless.
target_compile_definitions(whence_objects PUBLIC
  $<$<PLATFORM_ID:Windows>:_CRT_SECURE_NO_WARNINGS>)

# The builds of applications run this program (cmake/whence-attach.cmake),
# so it is exported (CMK-22). The export name whence::whence is taken: it is
# the library's.
add_executable(whence whence/whence.cpp)
add_executable(whence::cli ALIAS whence)
target_link_libraries(whence PRIVATE whence_objects)

# --- Platform-specific implementation ---------------------------------------------
# Only what this system can build is offered: any other value stops here
# (PLAT-2).
if(WIN32)
  set(whence_platforms windows)
else()
  set(whence_platforms posix)
endif()
set(WHENCE_PLATFORM "auto" CACHE STRING "Platform implementation: auto or ${whence_platforms}")
set_property(CACHE WHENCE_PLATFORM PROPERTY STRINGS auto ${whence_platforms})
if(WHENCE_PLATFORM STREQUAL "auto")
  set(whence_platform ${whence_platforms})
elseif(WHENCE_PLATFORM IN_LIST whence_platforms)
  set(whence_platform ${WHENCE_PLATFORM})
else()
  message(FATAL_ERROR "WHENCE_PLATFORM must be auto or ${whence_platforms}, not '${WHENCE_PLATFORM}'")
endif()
# A build directory of its own: at whence/ stands the program.
add_subdirectory(whence/${whence_platform} platform)

# CMake strips the build RPATH on install. A relative install RPATH keeps a
# shared libwhence in the same prefix loadable and the install relocatable.
# Windows has none: there a DLL lies beside the program.
file(RELATIVE_PATH whence_bin_to_lib
  ${CMAKE_INSTALL_FULL_BINDIR} ${CMAKE_INSTALL_FULL_LIBDIR})
if(APPLE)
  set(whence_origin @loader_path)
else()
  set(whence_origin $ORIGIN)
endif()
set_target_properties(whence PROPERTIES
  EXPORT_NAME   cli
  INSTALL_RPATH ${whence_origin}/${whence_bin_to_lib})

# --- Installation and package export -------------------------------------------
# During 0.x a minor version may change the generated code.
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(whence_compatibility SameMinorVersion)
else()
  set(whence_compatibility SameMajorVersion)
endif()
install(TARGETS whence EXPORT whence-targets)
install(EXPORT whence-targets
  NAMESPACE   whence::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/whence)
configure_package_config_file(cmake/whence-config.cmake.in
  ${PROJECT_BINARY_DIR}/whence-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/whence)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/whence-config-version.cmake
  COMPATIBILITY ${whence_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/whence-config.cmake
    ${PROJECT_BINARY_DIR}/whence-config-version.cmake
    cmake/whence-attach.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/whence)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/whence)

if(BUILD_TESTING AND WHENCE_BUILD_TESTS)
  add_executable(whence.options.test whence/options.test.cpp)
  target_link_libraries(whence.options.test PRIVATE whence_objects)
  add_test(NAME whence.options.test COMMAND whence.options.test)
  add_executable(whence.output.test whence/output.test.cpp)
  target_link_libraries(whence.output.test PRIVATE whence_objects)
  add_test(NAME whence.output.test COMMAND whence.output.test)
  add_executable(whence.vulnerabilities.test whence/vulnerabilities.test.cpp)
  target_link_libraries(whence.vulnerabilities.test PRIVATE whence_objects)
  add_test(NAME whence.vulnerabilities.test COMMAND whence.vulnerabilities.test)

  add_subdirectory(tests)
endif()
