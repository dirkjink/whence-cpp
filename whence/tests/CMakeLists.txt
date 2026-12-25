# SPDX-FileCopyrightText: 2026 dirkjink
#
# SPDX-License-Identifier: MIT

# Functional tests of the program: in-tree against the built target, or
# standalone against an installed binary:
#   cmake -S whence/tests -B build/whence-tests -DCMAKE_PROGRAM_PATH=<install-prefix>/bin
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(whence-tests LANGUAGES CXX)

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
# exit code and the whole output, on the vcpkg installation in data/.
set(expect ${CMAKE_COMMAND} -DPROGRAM=${whence_exe})
set(expect_script -P ${CMAKE_CURRENT_SOURCE_DIR}/expect-output.cmake)
set(data ${CMAKE_CURRENT_SOURCE_DIR}/data)
file(COPY ${data}/installed DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/Jürgen Дом")
set(installed --installed=${data}/installed)

# What is tested: the program without a report switch lists the components.
# Success criteria: stdout is exactly expected/list.txt: alpha and beta, not
#   vcpkg's helper port; exit code 0.
# Why it matters: it is the default report and the first thing a user sees.
add_test(NAME whence-tests.list
  COMMAND ${expect} "-DARGS=${installed}"
    -DEXPECTED_FILE=${data}/expected/list.txt ${expect_script})

# What is tested: an installation in a directory whose name is not ASCII.
# Success criteria: stdout is exactly expected/list.txt; exit code 0.
# Why it matters: on Windows such a path arrives intact only through the
#   program's manifest, and home directories bear names of people.
add_test(NAME whence-tests.path-not-ascii
  COMMAND ${expect} "-DARGS=--installed=${CMAKE_CURRENT_BINARY_DIR}/Jürgen Дом/installed"
    -DEXPECTED_FILE=${data}/expected/list.txt ${expect_script})

# What is tested: --details with every field a component can have.
# Success criteria: stdout is exactly expected/details.txt; exit code 0.
# Why it matters: origin, checksums and patches are what a recipient compares
#   with the upstream project.
add_test(NAME whence-tests.details
  COMMAND ${expect} "-DARGS=${installed};--details"
    -DEXPECTED_FILE=${data}/expected/details.txt ${expect_script})

# What is tested: --licenses prints the license texts of all components.
# Success criteria: stdout is exactly expected/licenses.txt; exit code 0.
# Why it matters: MIT, BSD and others require the text itself, not its name.
add_test(NAME whence-tests.licenses
  COMMAND ${expect} "-DARGS=${installed};--licenses"
    -DEXPECTED_FILE=${data}/expected/licenses.txt ${expect_script})

# What is tested: --patches with --ports and --component prints recipe and
#   patch of one component.
# Success criteria: stdout is exactly expected/patches.txt; exit code 0.
# Why it matters: it shows what was changed compared with upstream.
add_test(NAME whence-tests.patches
  COMMAND ${expect}
    "-DARGS=${installed};--patches;--ports=${data}/ports;--component=alpha"
    -DEXPECTED_FILE=${data}/expected/patches.txt ${expect_script})

# What is tested: --patches when the port was changed since the build.
# Success criteria: exit code 1 and a message that names the component; no
#   content of the changed file on stdout.
# Why it matters: a patch that was not built in must not be passed on as the
#   one that was.
add_test(NAME whence-tests.changed-port
  COMMAND ${expect}
    "-DARGS=${installed};--patches;--ports=${data}/ports;--component=beta"
    -DEXPECTED_FILE=${data}/expected/changed-port.txt
    -DEXIT_CODE=1 "-DEXPECTED_ERROR=component beta: no directory" ${expect_script})

# What is tested: --fingerprint against a hash computed independently, with
#   Python's hashlib, as docs/fingerprint.md defines whence-v1.
# Success criteria: stdout is exactly expected/fingerprint.txt; exit code 0.
# Why it matters: the value is stored and compared; a change of its
#   definition without a new schema would report every inventory as changed.
add_test(NAME whence-tests.fingerprint
  COMMAND ${expect} "-DARGS=${installed};--fingerprint"
    -DEXPECTED_FILE=${data}/expected/fingerprint.txt ${expect_script})

# What is tested: --json prints the whole inventory.
# Success criteria: stdout is exactly expected/inventory.json; exit code 0.
# Why it matters: other programs read it, such as an About window.
add_test(NAME whence-tests.json
  COMMAND ${expect} "-DARGS=${installed};--json"
    -DEXPECTED_FILE=${data}/expected/inventory.json ${expect_script})

# What is tested: --sbom with SOURCE_DATE_EPOCH.
# Success criteria: stdout is exactly expected/sbom.spdx.json, the creation
#   time included; exit code 0.
# Why it matters: the SBOM is passed on, and the same build must give the
#   same document.
add_test(NAME whence-tests.sbom
  COMMAND ${expect}
    "-DARGS=${installed};--sbom;--app-name=demo;--app-version=1.0.0;--source-url=https://example.org/demo/"
    -DEXPECTED_FILE=${data}/expected/sbom.spdx.json ${expect_script})
set_tests_properties(whence-tests.sbom PROPERTIES
  ENVIRONMENT SOURCE_DATE_EPOCH=1700000000)

# What is tested: the exit code of a wrong command line.
# Success criteria: exit code 2, the switch in the message, no output.
# Why it matters: a script tells a mistake of its own from a problem with the
#   installation by the exit code.
add_test(NAME whence-tests.usage-error
  COMMAND ${expect} -DARGS=--licences -DEXIT_CODE=2 # codespell:ignore licences
    "-DEXPECTED_ERROR=unknown argument" ${expect_script})

# What is tested: a directory that holds no vcpkg installation.
# Success criteria: exit code 1 and a message, no output.
# Why it matters: an empty list with exit code 0 would claim that the
#   application has no third-party components.
add_test(NAME whence-tests.no-installation
  COMMAND ${expect} "-DARGS=--installed=${data}/ports" -DEXIT_CODE=1
    "-DEXPECTED_ERROR=no vcpkg packages" ${expect_script})

# The tests of --vulnerabilities put a program curl of their own in front of
# the PATH. It answers in place of OSV, so that no test uses the network
# (TEST-6), and checks the arguments it gets.
add_executable(whence-tests-curl fake_curl/curl.cpp)
target_compile_features(whence-tests-curl PRIVATE cxx_std_20)
set_target_properties(whence-tests-curl PROPERTIES
  OUTPUT_NAME curl
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/fake_curl/$<CONFIG>)
if(MSVC)
  target_compile_definitions(whence-tests-curl PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
set(fake_curl "PATH=path_list_prepend:$<TARGET_FILE_DIR:whence-tests-curl>")

# What is tested: --vulnerabilities with a finding, through the program curl.
# Success criteria: stdout is exactly expected/vulnerabilities.txt, the
#   component without source included as not checked; exit code 3.
# Why it matters: a build stops on the exit code, a person reads the report.
add_test(NAME whence-tests.vulnerabilities
  COMMAND ${expect} "-DARGS=${installed};--vulnerabilities" -DEXIT_CODE=3
    -DEXPECTED_FILE=${data}/expected/vulnerabilities.txt ${expect_script})
set_tests_properties(whence-tests.vulnerabilities PROPERTIES
  ENVIRONMENT_MODIFICATION "${fake_curl}")

# What is tested: --vulnerabilities when curl gets no answer.
# Success criteria: exit code 1, the reason on stderr, no report on stdout.
# Why it matters: without a network, "nothing found" would be a false
#   all-clear.
add_test(NAME whence-tests.vulnerabilities-offline
  COMMAND ${expect} "-DARGS=${installed};--vulnerabilities" -DEXIT_CODE=1
    "-DEXPECTED_ERROR=no answer from OSV" ${expect_script})
set_tests_properties(whence-tests.vulnerabilities-offline PROPERTIES
  ENVIRONMENT FAKE_CURL_FAILS=1
  ENVIRONMENT_MODIFICATION "${fake_curl}")

# The test whence-tests.attach takes whence from the build tree or from the
# installation. The build tree has no installed package: a package
# configuration with the built program and the function of the source tree
# stands in.
set(attach_tree ${CMAKE_CURRENT_BINARY_DIR}/attach)
set(attach_options "-DDATA=${data}")
set(attach_build_config)
set(attach_test_config)
get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(multi_config)
  string(APPEND attach_tree /$<CONFIG>)
  set(attach_build_config --build-config $<CONFIG>)
  set(attach_test_config -C $<CONFIG>)
endif()
if(TARGET whence)
  file(GENERATE OUTPUT ${attach_tree}-package/whence-config.cmake CONTENT
"add_executable(whence::cli IMPORTED)
set_target_properties(whence::cli PROPERTIES IMPORTED_LOCATION \"$<TARGET_FILE:whence>\")
include(\"${whence_SOURCE_DIR}/cmake/whence-attach.cmake\")
")
  list(APPEND attach_options "-Dwhence_DIR=${attach_tree}-package"
    "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}")
else()
  cmake_path(GET whence_exe PARENT_PATH whence_bin)
  cmake_path(GET whence_bin PARENT_PATH whence_prefix)
  list(APPEND attach_options "-DCMAKE_PREFIX_PATH=${whence_prefix}")
endif()
# What is tested: whence_attach() in an application of its own (attach/), with
#   and without options; in-tree with the built program, standalone with the
#   installed package.
# Success criteria: the application configures and builds, and its two
#   programs find the inventory, the source URL and the content of the
#   patches in themselves.
# Why it matters: it is what an application does with whence, from the CMake
#   package to the generated code.
add_test(NAME whence-tests.attach
  COMMAND ${CMAKE_CTEST_COMMAND}
    --build-and-test ${CMAKE_CURRENT_SOURCE_DIR}/attach ${attach_tree}
    --build-generator ${CMAKE_GENERATOR}
    ${attach_build_config}
    --build-options ${attach_options}
    --test-command ${CMAKE_CTEST_COMMAND} ${attach_test_config}
      --output-on-failure --no-tests=error)

# What is tested: --cpp-source with --output, when a port was changed since
#   the build.
# Success criteria: exit code 1, the component on stderr, and no file.
# Why it matters: a file would be newer than its inputs, and the next build
#   would compile it.
add_test(NAME whence-tests.cpp-source-changed-port
  COMMAND ${expect}
    "-DARGS=${installed};--cpp-source;--ports=${data}/ports;--output=${CMAKE_CURRENT_BINARY_DIR}/changed-port.cpp"
    -DABSENT_FILE=${CMAKE_CURRENT_BINARY_DIR}/changed-port.cpp
    -DEXIT_CODE=1 "-DEXPECTED_ERROR=component beta: no port directory" ${expect_script})
