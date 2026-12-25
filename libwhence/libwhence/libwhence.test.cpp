// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/libwhence.hpp>

#include <array>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
constexpr std::string_view abi = "00ff";
constexpr std::string_view port =
    R"({"SPDXID": "SPDXRef-port", "name": "alpha", "versionInfo": "1.0",
        "licenseConcluded": "MIT", "homepage": "https://example.org/"})";

std::string document(std::string_view name, std::string_view package,
                     std::string_view files = "") {
  return std::format(R"({{"name": "{}", "packages": [{}], "files": [{}]}})",
                     name, package, files);
}

bool rejects(const std::string& spdx) {
  try {
    static_cast<void>(whence::read_component(spdx, "text"));
  } catch (const std::runtime_error&) {
    return true;
  }
  return false;
}

std::string replaced(std::string_view text, std::string_view from,
                     std::string_view to) {
  std::string result(text);
  result.replace(result.find(from), from.size(), to);
  return result;
}
}  // namespace

// An exception ends the test, and so fails it.
// NOLINTNEXTLINE(bugprone-exception-escape)
int main() {
  // What is tested: read_component() on documents as vcpkg writes them, on
  //   what may be absent and on what must not be; fingerprint() when a part
  //   of a component changes.
  // Success criteria: declared fields are read; NOASSERTION and a homepage
  //   that is no plain http(s) URL count as absent; only recipe and patches
  //   are port files, sorted; a missing name, version, port, ABI hash or
  //   checksum throws; the fingerprint changes with license text and
  //   patches, and not with ABI hash and homepage; it is exactly the value
  //   that docs/fingerprint.md defines, with the schema in front.
  // Why it matters: a component shown with a wrong or invented license is
  //   worse than an error, and an inventory check relies on the fingerprint.
  const std::string name = std::format("alpha:x64-linux@1.0 {}", abi);

  const whence::Component plain =
      whence::read_component(document(name, port), "text");
  if (plain.name != "alpha" || plain.version != "1.0" ||
      plain.license != "MIT" || plain.homepage != "https://example.org/" ||
      plain.package_abi != abi || plain.license_text != "text" ||
      !plain.port_files.empty() || !plain.sources.empty()) {
    return 1;
  }

  constexpr std::array<std::string_view, 2> undeclared{"NOASSERTION", "NONE"};
  for (const std::string_view value : undeclared) {
    if (whence::read_component(document(name, replaced(port, "MIT", value)), "")
            .license) {
      return 2;
    }
  }
  constexpr std::array<std::string_view, 3> unusable{
      "javascript:alert(1)", "https://example.org/\\u001b[2J",
      "https://example.org/ x"};
  for (const std::string_view url : unusable) {
    const std::string package = replaced(port, "https://example.org/", url);
    if (!whence::read_component(document(name, package), "").homepage.empty()) {
      return 3;
    }
  }

  // Both spellings of the identifiers that vcpkg has used, and a file of the
  // binary package, which is none of the port.
  constexpr std::string_view files =
      R"({"SPDXID": "SPDXRef-port-file-0", "fileName": "./portfile.cmake",
          "checksums": [{"algorithm": "SHA256", "checksumValue": "aa"}]},
         {"SPDXID": "SPDXRef-file-1", "fileName": "./fix.patch",
          "checksums": [{"algorithm": "SHA1", "checksumValue": "cc"},
                        {"algorithm": "SHA256", "checksumValue": "bb"}]},
         {"SPDXID": "SPDXRef-port-file-2", "fileName": "./vcpkg.json"},
         {"SPDXID": "SPDXRef-binary-file-0", "fileName": "./x.patch"})";
  const whence::Component patched =
      whence::read_component(document(name, port, files), "text");
  if (patched.port_files.size() != 2 ||
      patched.port_files[0].name != "fix.patch" ||
      patched.port_files[0].sha256 != "bb" ||
      !whence::is_patch(patched.port_files[0]) ||
      patched.port_files[1].name != "portfile.cmake" ||
      whence::is_patch(patched.port_files[1])) {
    return 4;
  }

  if (!rejects("{") || !rejects("{}") || !rejects(document("alpha", port)) ||
      !rejects(document("alpha:x64-linux@1.0 no-hash", port)) ||
      !rejects(document(name, replaced(port, "SPDXRef-port", "other"))) ||
      !rejects(document(name, replaced(port, "alpha", ""))) ||
      !rejects(document(name, replaced(port, "1.0", ""))) ||
      !rejects(document(name, port, replaced(files, "\"aa\"", "\"\"")))) {
    return 5;
  }

  const auto fingerprint = [](const whence::Component& component) {
    return whence::fingerprint(std::vector{component});
  };
  // Written out, not taken from fingerprint_schema: a new name must be a
  // decision, and the digits below are those of this definition.
  if (fingerprint(patched) !=
      "whence-v1:"
      "ef8fb8d4a3d384cefe0a5b6b24f5e7ccb695cc19f0c2ae2dbedb9ef3e6fc31a6") {
    return 7;
  }
  whence::Component same = plain;
  same.package_abi = "11";
  same.homepage.clear();
  if (fingerprint(same) != fingerprint(plain) ||
      fingerprint(patched) == fingerprint(plain) ||
      fingerprint(whence::read_component(document(name, port), "changed")) ==
          fingerprint(plain)) {
    return 6;
  }
  return 0;
}
