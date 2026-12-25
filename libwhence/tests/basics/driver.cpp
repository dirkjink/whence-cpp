// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

// Black-box test: uses only the public API, exactly as a consumer would.
#include <libwhence/libwhence.hpp>
#include <libwhence/report.hpp>
#include <libwhence/version.hpp>

#include <array>
#include <chrono>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {
int run(const std::filesystem::path& data) {
  const std::filesystem::path installed = data / "installed";
  if (whence::find_triplets(installed) !=
      std::vector<std::string>{"x64-linux"}) {
    return 1;
  }
  const std::vector<whence::Component> components =
      whence::read_components(installed / "x64-linux");
  if (components.size() != 2 || components[0].name != "alpha" ||
      components[0].license != "MIT" || components[1].name != "beta" ||
      components[1].license) {
    return 2;
  }

  const std::array<std::filesystem::path, 1> roots{data / "ports"};
  const auto& alpha = components[0];
  for (const whence::PortFile& file : alpha.port_files) {
    if (!whence::read_port_file(alpha, file, roots)) {
      return 3;
    }
  }
  // As in the cache of a git registry, whose directories have other names.
  whence::Component renamed = alpha;
  renamed.name = "gamma";
  if (!whence::read_port_file(renamed, alpha.port_files[0], roots)) {
    return 7;
  }
  const auto& beta = components[1];
  if (beta.port_files.size() != 1 ||
      whence::read_port_file(beta, beta.port_files[0], roots)) {
    return 4;
  }

  if (!whence::to_json(components).contains("alpha") ||
      !whence::to_spdx({.name = "app", .version = "1"}, components,
                       std::chrono::sys_seconds())
           .contains(whence::fingerprint(components))) {
    return 5;
  }
  if (std::to_string(LIBWHENCE_VERSION_MAJOR) + "." +
          std::to_string(LIBWHENCE_VERSION_MINOR) + "." +
          std::to_string(LIBWHENCE_VERSION_PATCH) !=
      LIBWHENCE_VERSION_STR) {
    return 6;
  }
  return 0;
}
}  // namespace

int main(int argc, char** argv) {
  // What is tested: the public API as a consumer sees it, linked as
  //   whence::whence, on the vcpkg installation in tests/data: triplets,
  //   components, port files, both reports and the version header.
  // Success criteria: the one triplet and the two components are found,
  //   without vcpkg's helper port; alpha's recipe and patch are read; beta's
  //   recipe, changed since the build, is refused; the reports are written.
  // Why it matters: it runs against the build tree and, in CI, against the
  //   installation, so it catches what the package forgets to install or
  //   export.
  if (argc != 2) {
    std::cerr << "usage: driver <data directory>\n";
    return 100;
  }
  try {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    return run(argv[1]);
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 101;
  }
}
