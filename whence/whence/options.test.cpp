// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/options.hpp>

#include <initializer_list>
#include <string_view>
#include <vector>

namespace {
using whence_app::Options;
using whence_app::Report;

Options parse(std::initializer_list<std::string_view> arguments) {
  return whence_app::parse_options(std::vector(arguments));
}

bool rejects(std::initializer_list<std::string_view> arguments) {
  try {
    static_cast<void>(parse(arguments));
  } catch (const whence_app::UsageError&) {
    return true;
  }
  return false;
}
}  // namespace

int main() {
  // What is tested: parse_options() with the defaults, with both spellings
  //   of a value, and with command lines it must not accept.
  // Success criteria: every accepted line gives exactly the options written
  //   on it; an unknown switch, a missing or superfluous value, two reports
  //   and a switch without effect throw UsageError.
  // Why it matters: a mistyped or misplaced switch that is ignored would
  //   print a wrong inventory with exit code 0, which a build would trust.
  const Options defaults = parse({});
  if (defaults.report != Report::list ||
      defaults.installed != "vcpkg_installed" || !defaults.triplet.empty() ||
      !defaults.components.empty()) {
    return 1;
  }
  const Options patches =
      parse({"--patches", "--installed", "a=b", "--ports=p", "--ports", "q",
             "--component", "zlib", "--triplet=x64-linux"});
  if (patches.report != Report::patches || patches.installed != "a=b" ||
      patches.ports != std::vector<std::filesystem::path>{"p", "q"} ||
      patches.components != std::vector<std::string>{"zlib"} ||
      patches.triplet != "x64-linux") {
    return 2;
  }
  const Options sbom = parse({"--app-name", "demo", "--sbom",
                              "--app-version=1.0", "--source-url=https://e/"});
  if (sbom.report != Report::sbom || sbom.application.name != "demo" ||
      sbom.application.version != "1.0" ||
      sbom.application.source_url != "https://e/") {
    return 3;
  }

  if (!rejects({"--lizenz"}) || !rejects({"zlib"}) || !rejects({"--lis"}) ||
      !rejects({"--list=x"})) {
    return 4;
  }
  if (!rejects({"--triplet"}) || !rejects({"--triplet="}) ||
      !rejects({"--installed", "--list"})) {
    return 5;
  }
  if (!rejects({"--list", "--json"}) || rejects({"--json", "--json"})) {
    return 6;
  }
  if (!rejects({"--sbom"}) || !rejects({"--sbom", "--app-name=demo"}) ||
      !rejects({"--app-name=demo"}) || !rejects({"--ports=p"}) ||
      !rejects({"--fingerprint", "--component=zlib"})) {
    return 7;
  }
  if (parse({"--vulnerabilities", "--component=zlib"}).report !=
      Report::vulnerabilities) {
    return 9;
  }
  const Options code = parse({"--cpp-source", "--source-url=https://e/",
                              "--ports=p", "--output", "a.cpp"});
  if (code.report != Report::cpp_source || code.output != "a.cpp" ||
      code.ports.size() != 1 || !rejects({"--cpp-source", "--app-name=x"}) ||
      !rejects({"--cpp-source", "--component=zlib"}) ||
      !rejects({"--list", "--source-url=https://e/"})) {
    return 10;
  }
  // Asking for help never fails on the rest of the line.
  if (parse({"--help", "--ports=p"}).report != Report::help) {
    return 8;
  }
  return 0;
}
