// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/options.hpp>
#include <whence/output.hpp>
#include <whence/private/console.hpp>
#include <whence/vulnerabilities.hpp>

#include <libwhence/cpp.hpp>
#include <libwhence/libwhence.hpp>
#include <libwhence/report.hpp>
#include <libwhence/version.hpp>

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <iostream>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace whence_app {
namespace {
constexpr int exit_usage = 2;
constexpr int exit_vulnerable = 3;

std::string joined(std::span<const std::string> names) {
  std::string text;
  for (const std::string& name : names) {
    text += text.empty() ? "" : ", ";
    text += name;
  }
  return text;
}

std::filesystem::path triplet_directory(const Options& options) {
  const std::vector<std::string> triplets =
      whence::find_triplets(options.installed);
  if (options.triplet.empty()) {
    if (triplets.empty()) {
      throw std::runtime_error("no vcpkg packages in " +
                               options.installed.string());
    }
    if (triplets.size() > 1) {
      throw std::runtime_error(std::format(
          "several triplets installed, choose one with --triplet: {}",
          joined(triplets)));
    }
    return options.installed / triplets.front();
  }
  if (!std::ranges::contains(triplets, options.triplet)) {
    throw std::runtime_error(std::format("triplet {} is not installed in {}",
                                         options.triplet,
                                         options.installed.string()));
  }
  return options.installed / options.triplet;
}

std::vector<whence::Component> selected_components(const Options& options) {
  std::vector<whence::Component> components =
      whence::read_components(triplet_directory(options));
  if (options.components.empty()) {
    return components;
  }
  for (const std::string& name : options.components) {
    if (!std::ranges::contains(components, name, &whence::Component::name)) {
      throw std::runtime_error("no component " + name);
    }
  }
  std::erase_if(components, [&](const whence::Component& component) {
    return !std::ranges::contains(options.components, component.name);
  });
  return components;
}

// SOURCE_DATE_EPOCH makes the SBOM reproducible
// (https://reproducible-builds.org/specs/source-date-epoch/).
std::chrono::sys_seconds creation_time() {
  // Nothing changes the environment while this single thread runs.
  // NOLINTNEXTLINE(concurrency-mt-unsafe)
  const char* const variable = std::getenv("SOURCE_DATE_EPOCH");
  if (variable == nullptr) {
    return std::chrono::time_point_cast<std::chrono::seconds>(
        std::chrono::system_clock::now());
  }
  // SPDX writes the year with four digits: up to 9999-12-31T23:59:59Z.
  constexpr long long last_second = 253'402'300'799;
  const std::string_view text = variable;
  long long seconds = 0;
  const auto [end, error] =
      std::from_chars(text.data(), text.data() + text.size(), seconds);
  if (error != std::errc() || end != text.data() + text.size() || seconds < 0 ||
      seconds > last_second) {
    throw std::runtime_error("SOURCE_DATE_EPOCH is not a time in seconds");
  }
  return std::chrono::sys_seconds(std::chrono::seconds(seconds));
}

// Prints the report and returns the exit code.
int print(std::ostream& out, const Options& options) {
  if (options.report == Report::help) {
    out << help_text();
    return EXIT_SUCCESS;
  }
  if (options.report == Report::version) {
    out << "whence " LIBWHENCE_VERSION_STR "\n";
    return EXIT_SUCCESS;
  }
  if (options.report == Report::cpp_header) {
    out << whence::to_cpp_header();
    return EXIT_SUCCESS;
  }
  const std::vector<whence::Component> components =
      selected_components(options);
  switch (options.report) {
    case Report::list:
      print_list(out, components);
      break;
    case Report::details:
      print_details(out, components);
      break;
    case Report::licenses:
      print_licenses(out, components);
      break;
    case Report::patches:
      print_patches(out, components, options.ports);
      break;
    case Report::fingerprint:
      out << whence::fingerprint(components) << '\n';
      break;
    case Report::json:
      out << whence::to_json(components);
      break;
    case Report::sbom:
      out << whence::to_spdx(options.application, components, creation_time());
      break;
    case Report::vulnerabilities:
      return print_vulnerabilities(out, components, ask_with_curl)
                 ? exit_vulnerable
                 : EXIT_SUCCESS;
    case Report::cpp_source:
      out << whence::to_cpp_source(
          components, {.source_url = options.application.source_url,
                       .port_roots = options.ports});
      break;
    case Report::cpp_header:
    case Report::help:
    case Report::version:
      break;
  }
  return EXIT_SUCCESS;
}
// Writes the report to the file --output names. The file is opened only once
// the report is complete: a build would take a half-written one, newer than
// its inputs, for the result.
int print_to_file(const Options& options) {
  std::ostringstream report;
  const int exit_code = print(report, options);
  std::ofstream file(options.output, std::ios::binary);
  file << report.str() << std::flush;
  if (!file) {
    throw std::runtime_error("cannot write " + options.output.string());
  }
  return exit_code;
}
}  // namespace
}  // namespace whence_app

// The exit code tells the caller whether the output is complete: an
// exception or an output that cannot be written (a full disk, a closed
// pipe) ends with a message on stderr, never with 0.
int main(int argc, char** argv) {
  int exit_code = EXIT_SUCCESS;
  try {
    const std::span<char* const> all(argv, static_cast<std::size_t>(argc));
    const std::vector<std::string_view> arguments(
        all.begin() + (all.empty() ? 0 : 1), all.end());
    const whence_app::Options options = whence_app::parse_options(arguments);
    if (!options.output.empty()) {
      return whence_app::print_to_file(options);
    }
    const whence_app::details::PlainOutput plain_output;
    exit_code = whence_app::print(std::cout, options);
    std::cout << std::flush;
  } catch (const whence_app::UsageError& error) {
    std::cerr << "whence: " << error.what() << "\nTry 'whence --help'.\n";
    return whence_app::exit_usage;
  } catch (const std::exception& error) {
    std::cerr << "whence: " << error.what() << '\n';
    return EXIT_FAILURE;
  }
  if (!std::cout) {
    std::cerr << "whence: cannot write the output\n";
    return EXIT_FAILURE;
  }
  return exit_code;
}
