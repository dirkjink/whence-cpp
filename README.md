# CMake layout based on P1204R0 (Canonical Project Structure)

[![Build](https://github.com/dirkjink/whence-cpp/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/dirkjink/whence-cpp/actions/workflows/build.yml)
[![CodeQL](https://github.com/dirkjink/whence-cpp/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/dirkjink/whence-cpp/actions/workflows/codeql.yml)
[![Docs](https://github.com/dirkjink/whence-cpp/actions/workflows/docs.yml/badge.svg?branch=main)](https://dirkjink.github.io/whence-cpp/)
[![Coverage](https://dirkjink.github.io/whence-cpp/coverage/badge.svg)](https://dirkjink.github.io/whence-cpp/coverage/)
[![OpenSSF Scorecard](https://api.scorecard.dev/projects/github.com/dirkjink/whence-cpp/badge)](https://scorecard.dev/viewer/?uri=github.com/dirkjink/whence-cpp)
[![License](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/cpp/20)

A workspace of independent packages. Each package follows the P1204R0 layout
and builds, tests and installs on its own; the top-level `CMakeLists.txt` only
composes them. Groups of packages that may later move into a repository of
their own live in nested workspaces below `workspaces/`, which build on their
own too.


```
workspace/
├── CMakeLists.txt            # composes the nested workspaces and packages, nothing else
├── CMakePresets.json         # includes the policy; presets docs and fuzz with the packages' options
├── CMakePresets.policy.json  # build policy: warnings, -Werror, static/shared, tidy, asan; same in every workspace
├── vcpkg.json                # vcpkg manifest: the dependencies of every package, nested ones included
├── vcpkg-configuration.json  # vcpkg registry, pinned to a commit
├── CONVENTION.md             # the most important conventions on one page, with their rule IDs
├── CONTRIBUTING.md           # how to contribute; points to the specification and the guide
├── SECURITY.md               # how to report a vulnerability; security measures in place
├── docs/                     # the documentation: specification, guide, decision records
├── libwhence/                 # library package
├── whence/                    # program package
├── workspaces/               # nested workspaces, nothing else (removed by the adoption)
│   └── greet/                # a workspace of its own: phrasec/, libgreet/, greet/, presets, manifest
└── build/                    # everything a build creates; ignored
```

## Quick start

```sh
export VCPKG_ROOT=~/vcpkg                         # vcpkg setup: docs/guide/vcpkg.md
cmake --workflow --preset ci                      # static, Release, -Werror, all tests
cmake --preset tidy && cmake --build --preset tidy   # clang-tidy, findings are errors
```

Every other check and preset, and how to run it locally:
[docs/guide/quality.md](docs/guide/quality.md#locally). CI runs them on
every pull request; [docs/spec/enforcement.md](docs/spec/enforcement.md)
lists each check and the rules it enforces.

## Documentation

The rules are in the **specification** ([docs/spec/](docs/spec/index.md)):
each rule has an ID and names what enforces it, from the
[layout](docs/spec/layout.md) to the [repository](docs/spec/repository.md);
[CONVENTION.md](CONVENTION.md) sums up the most important ones on one page. The
**guide** ([docs/guide/](docs/guide/index.md)) explains them and leads by
task to what to read: [adding code](docs/guide/adding-a-package.md),
[dependencies](docs/guide/dependencies.md), [releasing](docs/guide/releasing.md)
and more. How to contribute: [CONTRIBUTING.md](CONTRIBUTING.md). The docs
site, with the test evidence, the coverage report and the API reference,
is published at <https://dirkjink.github.io/whence-cpp/>.
