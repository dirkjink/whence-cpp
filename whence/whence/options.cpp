// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/options.hpp>

#include <array>
#include <cstddef>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace whence_app {
namespace {
struct ReportSwitch {
  std::string_view name;
  Report report;
};

constexpr std::array report_switches{
    ReportSwitch{.name = "--list", .report = Report::list},
    ReportSwitch{.name = "--details", .report = Report::details},
    ReportSwitch{.name = "--licenses", .report = Report::licenses},
    ReportSwitch{.name = "--patches", .report = Report::patches},
    ReportSwitch{.name = "--fingerprint", .report = Report::fingerprint},
    ReportSwitch{.name = "--json", .report = Report::json},
    ReportSwitch{.name = "--sbom", .report = Report::sbom},
    ReportSwitch{.name = "--vulnerabilities",
                 .report = Report::vulnerabilities},
    ReportSwitch{.name = "--cpp-header", .report = Report::cpp_header},
    ReportSwitch{.name = "--cpp-source", .report = Report::cpp_source},
    ReportSwitch{.name = "--help", .report = Report::help},
    ReportSwitch{.name = "-h", .report = Report::help},
    ReportSwitch{.name = "--version", .report = Report::version}};

std::optional<Report> find_report(std::string_view name) {
  for (const ReportSwitch& known : report_switches) {
    if (known.name == name) {
      return known.report;
    }
  }
  return std::nullopt;
}

// Stores the value of a switch that takes one; false if there is no such
// switch.
bool store_value(Options& options, std::string_view name,
                 std::string_view value) {
  if (name == "--installed") {
    options.installed = value;
  } else if (name == "--triplet") {
    options.triplet = value;
  } else if (name == "--component") {
    options.components.emplace_back(value);
  } else if (name == "--ports") {
    options.ports.emplace_back(value);
  } else if (name == "--output") {
    options.output = value;
  } else if (name == "--app-name") {
    options.application.name = value;
  } else if (name == "--app-version") {
    options.application.version = value;
  } else if (name == "--source-url") {
    options.application.source_url = value;
  } else {
    return false;
  }
  return true;
}

// A switch without effect would hide a mistake, and the reports about the
// whole inventory would be wrong for a part of it.
void check_combination(const Options& options) {
  const bool sbom = options.report == Report::sbom;
  const whence::Application& application = options.application;
  if (sbom && (application.name.empty() || application.version.empty())) {
    throw UsageError("--sbom needs --app-name and --app-version");
  }
  const bool source = options.report == Report::cpp_source;
  if (!sbom && !(application.name.empty() && application.version.empty())) {
    throw UsageError("--app-name and --app-version need --sbom");
  }
  if (!sbom && !source && !application.source_url.empty()) {
    throw UsageError("--source-url needs --sbom or --cpp-source");
  }
  if (options.report != Report::patches && !source && !options.ports.empty()) {
    throw UsageError("--ports needs --patches or --cpp-source");
  }
  if (!options.components.empty() &&
      (sbom || source || options.report == Report::fingerprint ||
       options.report == Report::json)) {
    throw UsageError(
        "--sbom, --json, --cpp-source and --fingerprint cover all components, "
        "without --component");
  }
}
}  // namespace

Options parse_options(std::span<const std::string_view> arguments) {
  Options options;
  std::optional<Report> report;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    if (const auto found = find_report(argument)) {
      if (report && *report != *found) {
        throw UsageError(
            std::format("{}: only one report at a time", argument));
      }
      report = found;
      continue;
    }

    const std::size_t equals = argument.find('=');
    const std::string_view name = argument.substr(0, equals);
    // Known first: an unknown switch must not be reported as one without a
    // value.
    if (Options probe; !store_value(probe, name, "value")) {
      throw UsageError(find_report(name)
                           ? std::format("{} takes no value", name)
                           : std::format("unknown argument '{}'", argument));
    }
    std::string_view value;
    if (equals != std::string_view::npos) {
      value = argument.substr(equals + 1);
    } else if (i + 1 < arguments.size() &&
               !arguments[i + 1].starts_with("--")) {
      value = arguments[++i];
    }
    if (value.empty()) {
      throw UsageError(std::format("{} needs a value", name));
    }
    store_value(options, name, value);
  }
  options.report = report.value_or(Report::list);
  if (options.report != Report::help && options.report != Report::version) {
    check_combination(options);
  }
  return options;
}

std::string_view help_text() {
  return R"(Usage: whence [report] [options]

Lists the third-party components that vcpkg installed for an application:
versions, licenses, origins, patches and the SBOM.

Reports (one at a time):
  --list               table of name, version, license, patches and homepage
                       (default)
  --details            everything known about each component except its
                       license text
  --licenses           the complete license texts
  --patches            the recipe and the patches of each component with
                       their SHA-256; with --ports also their content
  --fingerprint        one SHA-256 over the whole inventory, after the name
                       of the schema that defines it
  --json               the whole inventory as JSON, license texts included
  --sbom               one SPDX 2.3 document for the application
  --vulnerabilities    known vulnerabilities, asked from https://osv.dev with
                       the program curl; sends repository and version of
                       each source, nothing else
  --cpp-source         the inventory as C++ code, to compile it into the
                       application; with --ports also recipes and patches
  --cpp-header         the header <whence/attached.hpp> for that code
  -h, --help           this text
  --version            the version of whence

Options:
  --installed <dir>    the vcpkg installation (default: vcpkg_installed)
  --triplet <name>     the triplet; needed only if several are installed
  --component <name>   only this component; may be repeated
  --ports <dir>        with --patches or --cpp-source: a directory with vcpkg
                       ports, such as
                       <vcpkg>/ports or an overlay; may be repeated
  --output <file>      write to this file instead of standard output
  --app-name <name>    with --sbom: the name of the application
  --app-version <v>    with --sbom: the version of the application
  --source-url <url>   with --sbom or --cpp-source: where to find the sources
                       and patches

SOURCE_DATE_EPOCH, if set, is the creation time in the SBOM.

Exit codes: 0 success, 1 failure, 2 wrong usage, 3 vulnerabilities found.
)";
}
}  // namespace whence_app
