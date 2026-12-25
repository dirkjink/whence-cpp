# SPDX-FileCopyrightText: 2026 dirkjink
#
# SPDX-License-Identifier: MIT

# whence_attach(<target>
#   [SOURCE_URL <url>]    where recipients find the sources and patches
#   [EMBED_SOURCES]       include the content of the recipes and patches
#   [PORTS <dir>...]      further directories with ports, for EMBED_SOURCES
#   [INSTALLED <dir>]     the vcpkg installation (default: the toolchain's)
#   [TRIPLET <name>])     the triplet (default: the toolchain's)
#
# Compiles the inventory of third-party components into <target>, which reads
# it through #include <whence/attached.hpp>. The program whence generates the
# code during the build, and again when the installed packages change.
#
# Call it once per program, in the directory that creates <target>: a second
# inventory in the same program would define the same functions.
function(whence_attach target)
  cmake_parse_arguments(PARSE_ARGV 1 arg
    "EMBED_SOURCES" "SOURCE_URL;INSTALLED;TRIPLET" "PORTS")
  if(DEFINED arg_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "whence_attach: unknown arguments: ${arg_UNPARSED_ARGUMENTS}")
  endif()
  if(DEFINED arg_KEYWORDS_MISSING_VALUES)
    message(FATAL_ERROR "whence_attach: no value for: ${arg_KEYWORDS_MISSING_VALUES}")
  endif()
  if(DEFINED arg_PORTS AND NOT arg_EMBED_SOURCES)
    message(FATAL_ERROR "whence_attach: PORTS needs EMBED_SOURCES")
  endif()
  if(NOT TARGET ${target})
    message(FATAL_ERROR "whence_attach: there is no target ${target}")
  endif()
  # A custom command is known only in the directory that adds it.
  get_target_property(directory ${target} SOURCE_DIR)
  if(NOT directory STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    message(FATAL_ERROR "whence_attach: call it in ${directory}, which creates ${target}")
  endif()

  if(NOT DEFINED arg_INSTALLED)
    set(arg_INSTALLED "${VCPKG_INSTALLED_DIR}")
  endif()
  if(NOT DEFINED arg_TRIPLET)
    set(arg_TRIPLET "${VCPKG_TARGET_TRIPLET}")
  endif()
  if(arg_INSTALLED STREQUAL "" OR arg_TRIPLET STREQUAL "")
    message(FATAL_ERROR "whence_attach: use the vcpkg toolchain, or give INSTALLED and TRIPLET")
  endif()
  set(share "${arg_INSTALLED}/${arg_TRIPLET}/share")

  # CONFIGURE_DEPENDS notices packages that come and go. A removed one is no
  # reason for Ninja to run a command again, a changed list of them is.
  file(GLOB inputs CONFIGURE_DEPENDS
    "${share}/*/vcpkg.spdx.json" "${share}/*/copyright")
  if(NOT inputs)
    message(FATAL_ERROR "whence_attach: no vcpkg packages in ${share}")
  endif()
  set(output "${CMAKE_CURRENT_BINARY_DIR}/whence-attach/${target}")
  set(list "${output}/inputs.txt")
  file(CONFIGURE OUTPUT "${list}" CONTENT "${inputs}\n" @ONLY)

  set(arguments "--installed=${arg_INSTALLED}" "--triplet=${arg_TRIPLET}")
  if(NOT "${arg_SOURCE_URL}" STREQUAL "")
    list(APPEND arguments "--source-url=${arg_SOURCE_URL}")
  endif()
  if(arg_EMBED_SOURCES)
    set(ports ${arg_PORTS} ${VCPKG_OVERLAY_PORTS})
    if(NOT "${Z_VCPKG_ROOT_DIR}" STREQUAL "")
      list(APPEND ports "${Z_VCPKG_ROOT_DIR}/ports"
        "${Z_VCPKG_ROOT_DIR}/buildtrees/versioning_/versions")
    endif()
    # Where vcpkg keeps the ports of a registry of kind "git".
    if(DEFINED ENV{X_VCPKG_REGISTRIES_CACHE})
      list(APPEND ports "$ENV{X_VCPKG_REGISTRIES_CACHE}/git-trees")
    elseif(CMAKE_HOST_WIN32)
      list(APPEND ports "$ENV{LOCALAPPDATA}/vcpkg/registries/git-trees")
    elseif(DEFINED ENV{XDG_CACHE_HOME})
      list(APPEND ports "$ENV{XDG_CACHE_HOME}/vcpkg/registries/git-trees")
    elseif(DEFINED ENV{HOME})
      list(APPEND ports "$ENV{HOME}/.cache/vcpkg/registries/git-trees")
    endif()
    if(NOT ports)
      message(FATAL_ERROR "whence_attach: EMBED_SOURCES needs PORTS without the vcpkg toolchain")
    endif()
    # Environment variables of Windows hold backslashes.
    list(TRANSFORM ports REPLACE "\\\\" "/")
    list(TRANSFORM ports PREPEND "--ports=")
    list(APPEND arguments ${ports})
  endif()

  add_custom_command(
    OUTPUT  "${output}/whence/attached.hpp"
    COMMAND whence::cli --cpp-header "--output=${output}/whence/attached.hpp"
    DEPENDS whence::cli
    COMMENT "Declaring the third-party components of ${target}"
    VERBATIM)
  add_custom_command(
    OUTPUT  "${output}/attached.cpp"
    COMMAND whence::cli --cpp-source ${arguments} "--output=${output}/attached.cpp"
    DEPENDS whence::cli ${inputs} "${list}"
    COMMENT "Listing the third-party components of ${target}"
    VERBATIM)
  file(MAKE_DIRECTORY "${output}/whence")

  # Generated code is no matter for the application's checks and tools.
  set_source_files_properties(
    "${output}/attached.cpp" "${output}/whence/attached.hpp" PROPERTIES
    SKIP_LINTING ON
    SKIP_AUTOGEN ON
    SKIP_UNITY_BUILD_INCLUSION ON)
  target_sources(${target} PRIVATE
    "${output}/attached.cpp" "${output}/whence/attached.hpp")
  target_include_directories(${target} SYSTEM PRIVATE "${output}")
  target_compile_features(${target} PRIVATE cxx_std_20)
endfunction()
