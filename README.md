# whence

<!-- The build badge shows the required check "Build" on main, not the
     workflow: that also fails for a job on which "Build" does not depend,
     such as macOS on arm64 without a free runner (build.yml, job
     "macos-arm64"). -->
[![Build](https://img.shields.io/github/check-runs/dirkjink/whence-cpp/main?nameFilter=Build&label=Build)](https://github.com/dirkjink/whence-cpp/actions/workflows/build.yml?query=branch%3Amain)
[![CodeQL](https://github.com/dirkjink/whence-cpp/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/dirkjink/whence-cpp/actions/workflows/codeql.yml)
[![Docs](https://github.com/dirkjink/whence-cpp/actions/workflows/docs.yml/badge.svg?branch=main)](https://dirkjink.github.io/whence-cpp/)
[![Coverage](https://dirkjink.github.io/whence-cpp/coverage/badge.svg)](https://dirkjink.github.io/whence-cpp/coverage/)
[![OpenSSF Scorecard](https://api.scorecard.dev/projects/github.com/dirkjink/whence-cpp/badge)](https://scorecard.dev/viewer/?uri=github.com/dirkjink/whence-cpp)
[![License](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++](https://img.shields.io/badge/C%2B%2B-23-00599C?logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/cpp/23)

Where does it come from? `whence` lists the third-party components that
[vcpkg](https://vcpkg.io) installed for a C++ application: versions, licenses,
origins, patches and the SBOM. It is a console program and a library in plain
C++23, without dependencies of its own.

```console
$ whence --installed build/vcpkg_installed
NAME           VERSION   LICENSE  PATCHES  HOMEPAGE
nlohmann-json  3.12.0#2  MIT      2        https://github.com/nlohmann/json
zlib           1.4       Zlib     1        https://www.zlib.net/
```

## Usage

`whence [report] [options]` prints one report to standard output:

| Report | Prints |
| --- | --- |
| `--list` | table of name, version, license, patches and homepage (default) |
| `--details` | everything known about each component except its license text |
| `--licenses` | the complete license texts |
| `--patches` | recipe and patches of each component with their SHA-256; with `--ports` also their content |
| `--fingerprint` | one SHA-256 over the whole inventory, with its schema: `whence-v1:<sha256>` |
| `--json` | the whole inventory as JSON, license texts included |
| `--sbom` | one SPDX 2.3 document for the application |
| `--vulnerabilities` | known vulnerabilities of each component, asked from [OSV](https://osv.dev) |
| `--cpp-source`, `--cpp-header` | the inventory as C++ code, for [`whence_attach()`](#in-an-application) |
| `--help`, `--version` | the usage, the version |

| Option | Meaning |
| --- | --- |
| `--installed <dir>` | the vcpkg installation (default: `vcpkg_installed`) |
| `--triplet <name>` | the triplet; needed only if several are installed |
| `--component <name>` | only this component; may be repeated |
| `--output <file>` | write to this file instead of standard output |
| `--ports <dir>` | with `--patches` or `--cpp-source`: a directory with vcpkg ports, such as `$VCPKG_ROOT/ports` or an overlay; may be repeated |
| `--app-name`, `--app-version` | with `--sbom`: the application, both required |
| `--source-url <url>` | with `--sbom` or `--cpp-source`: where recipients find the sources and patches |

The exit code is 0 on success, 1 on failure, 2 for a wrong command line and 3
if `--vulnerabilities` found any.

```sh
whence --installed build/vcpkg_installed --licenses > THIRD-PARTY-LICENSES.txt
whence --installed build/vcpkg_installed --sbom --app-name demo --app-version 1.0.0 > demo.spdx.json
whence --installed build/vcpkg_installed --patches --ports "$VCPKG_ROOT/ports" --component zlib
```

## In an application

`whence_attach()` compiles the inventory into a program, for an About window
that needs neither files nor a network:

```cmake
find_package(whence 0.1 CONFIG REQUIRED)

add_executable(app main.cpp)
whence_attach(app
  SOURCE_URL "https://example.org/app/1.0.0/"
  EMBED_SOURCES)
```

```cpp
#include <whence/attached.hpp>

for (const auto& component : whence::attached::components()) {
  std::cout << component.name << ' ' << component.version
            << (component.patched ? " (modified)" : "") << '\n'
            << component.license_text << '\n';
}
```

| Argument | Meaning |
| --- | --- |
| `SOURCE_URL <url>` | where recipients find the sources and patches: `whence::attached::source_url()` |
| `EMBED_SOURCES` | include the content of the recipes and patches: `component.port_files` |
| `PORTS <dir>...` | further directories with ports, for `EMBED_SOURCES`; overlay ports, the vcpkg checkout and vcpkg's cache of git registries are searched already |
| `INSTALLED <dir>`, `TRIPLET <name>` | the installation, if not the one of the vcpkg toolchain |

- The program `whence` writes the code during the build, and again when the
  installed packages change. It has to run on the machine that builds: on
  Linux, macOS or Windows.
- The generated code needs C++20 and only the standard library. The
  application does not depend on `whence` or `libwhence` when it runs.
- Call it once per program, in the directory that creates the target. The
  target can also be a library of the application that shows the window.
- An empty `component.license` means that the port declares none: show the
  license text. It is best shown always.
- Known vulnerabilities are not included: such a list is outdated soon after
  the release.

## Known vulnerabilities

```sh
whence --installed build/vcpkg_installed --vulnerabilities
```

asks [OSV](https://osv.dev), a public database that is free of charge and needs
no account. It is the only report that uses the network, and it runs the
program `curl` for it. Each request holds the repository and the tag or commit
of one source: OSV learns which libraries are in use, not by which
application.

- **"Not checked" is not "safe".** OSV finds C and C++ projects by their git
  repository. A component whose source is a plain archive is reported as not
  checked. A component without a git source does not change the exit code.
- **"No known vulnerabilities" is as good as OSV's data.** OSV answers the same
  way for a repository or a version it does not know.
- **Patches are not considered.** A vulnerability that a patch of the port fixes
  is still reported, with a note; one that a patch introduces is not.
- **A finding does not mean that the application is affected.** It may never use
  the faulty function. `(disputed)` marks an entry that is contradicted, for
  example by the project itself.

## What to know

- **Everything installed is listed**, also tools and test libraries that the
  application does not ship. Only vcpkg's own helpers (`vcpkg-*`) are left out.
  Install without test features to get what ships.
- **Only vcpkg is read.** Submodules, FetchContent, copied code and system
  libraries do not appear.
- **The license is what the port declares.** Where it declares none, the list
  says `see license text`.
- **A patch belongs to the port**, which may apply it only on some platforms.
  Changes that a recipe makes without a patch file show only in the recipe.
- **`--patches --ports` refuses changed files:** it prints a file only if its
  SHA-256 is the one recorded at build time.
- **Compare fingerprints only within one schema.** `whence-v1` names the
  calculation ([definition](docs/fingerprint.md)). A different schema says
  nothing about the inventory: calculate the stored value anew.
- **The fingerprint is a checksum, not a signature.** It changes with name,
  version, license, license text, recipe and patches, and not with compiler
  or platform as such.
- **It is no legal advice.** Whether listing a license fulfills it is a question
  for a lawyer.

## Library

The program is a thin layer over `libwhence`
([API reference](https://dirkjink.github.io/whence-cpp/api/libwhence/)):

```cmake
find_package(libwhence 0.1 CONFIG REQUIRED)
target_link_libraries(app PRIVATE whence::whence)
```

```cpp
#include <libwhence/libwhence.hpp>

for (const auto& component : whence::read_components("vcpkg_installed/x64-linux")) {
  std::cout << component.name << ' ' << component.version << '\n';
}
```

## Building

Linux with GCC 13 or Clang 18 or newer, CMake 3.28 and Ninja:

```sh
export VCPKG_ROOT=~/vcpkg                         # vcpkg setup: https://dirkjink.github.io/cmake-canonical/guide/vcpkg/
cmake --workflow --preset ci                      # static, Release, -Werror, all tests
build/ci/whence/whence --help
```

Every other check and preset, and how to run it locally:
[quality checks](https://dirkjink.github.io/cmake-canonical/guide/quality/#locally). CI runs them on
every pull request; [enforcement](https://dirkjink.github.io/cmake-canonical/spec/enforcement/)
lists each check and the rules it enforces.

```
workspace/
├── libwhence/                # library package: reads the installation, writes the reports
├── whence/                   # program package: command line and console output
├── docs/                     # decision records, fingerprint
└── build/                    # everything a build creates; ignored
```

## Documentation

The project started from the template
[cmake-canonical](https://github.com/dirkjink/cmake-canonical) and follows its
layout and rules, with C++23 in place of C++20 and a few other
[deviations](CONVENTION.md#deviations-from-the-template).

The rules are in the template's **specification** ([overview](https://dirkjink.github.io/cmake-canonical/spec/)):
each rule has an ID and names what enforces it, from the
[layout](https://dirkjink.github.io/cmake-canonical/spec/layout/) to the [repository](https://dirkjink.github.io/cmake-canonical/spec/repository/);
[CONVENTION.md](CONVENTION.md) sums up the most important ones on one page. The
**guide** ([overview](https://dirkjink.github.io/cmake-canonical/guide/)) explains them and leads by
task to what to read: [adding code](https://dirkjink.github.io/cmake-canonical/guide/adding-a-package/),
[dependencies](https://dirkjink.github.io/cmake-canonical/guide/dependencies/), [releasing](https://dirkjink.github.io/cmake-canonical/guide/releasing/)
and more. How to contribute: [CONTRIBUTING.md](CONTRIBUTING.md). License:
[MIT](LICENSE), stated in every file ([licensing](https://dirkjink.github.io/cmake-canonical/guide/licensing/)). The docs
site, with the test evidence, the coverage report and the API reference,
is published at <https://dirkjink.github.io/whence-cpp/>.
