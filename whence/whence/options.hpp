// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libwhence/report.hpp>

#include <cstdint>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace whence_app {
// What the program prints.
enum class Report : std::uint8_t {
  list,
  details,
  licenses,
  patches,
  fingerprint,
  json,
  sbom,
  vulnerabilities,
  cpp_header,
  cpp_source,
  help,
  version
};

struct Options {
  Report report = Report::list;
  std::filesystem::path installed = "vcpkg_installed";
  // Empty: the only one installed.
  std::string triplet;
  // Empty: all components.
  std::vector<std::string> components;
  std::vector<std::filesystem::path> ports;
  whence::Application application;
  // Empty: standard output.
  std::filesystem::path output;
};

// A command line the program does not accept.
class UsageError : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

// Reads the arguments after the program name. A value follows its switch as
// the next argument or after '='. Throws UsageError for an unknown switch, a
// missing or superfluous value, two reports, and a switch that the chosen
// report would ignore.
Options parse_options(std::span<const std::string_view> arguments);

std::string_view help_text();
}  // namespace whence_app
