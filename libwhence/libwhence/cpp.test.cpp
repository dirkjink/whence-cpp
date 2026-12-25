// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/cpp.hpp>

#include <libwhence/libwhence.hpp>

#include <stdexcept>
#include <string>
#include <vector>

int main() {
  // What is tested: to_cpp_source() with a component that has every field,
  //   one that has only the required ones, without components, and with port
  //   directories that do not hold the files.
  // Success criteria: the definitions of the header are there; an undeclared
  //   license is empty and not NOASSERTION; the first component counts as
  //   patched, the second does not; the same input gives the same text; a
  //   missing port file throws.
  // Why it matters: the application shows this text to its users. That it
  //   compiles is tested by whence-tests.attach.
  //
  // Given
  whence::Component full;
  full.name = "alpha";
  full.version = "1.0";
  full.license = "MIT";
  full.license_text = "Hi";
  full.port_files = {{.name = "fix.patch", .sha256 = "00"}};
  full.sources = {{.name = "up", .location = "git+https://e", .sha512 = "11"}};
  whence::Component bare;
  bare.name = "beta";
  bare.version = "2.0";
  const std::vector components{full, bare};
  const whence::CppOptions options{.source_url = "https://e/",
                                   .port_roots = {}};

  // When
  const std::string source = whence::to_cpp_source(components, options);

  // Then
  if (!source.contains("constexpr char license_0[] = {\n    72,105,};") ||
      !source.contains(R"({"fix.patch"sv, "00"sv, {}, true})") ||
      !source.contains(R"({"up"sv, "git+https://e"sv, "11"sv})") ||
      !source.contains(R"(return "https://e/"sv;)") ||
      !source.contains(whence::fingerprint(components))) {
    return 1;
  }
  if (!source.contains(R"({"alpha"sv,
     "1.0"sv,
     "MIT"sv,
     {license_0, sizeof(license_0)},
     ""sv,
     ""sv,
     ""sv,
     true,
     port_files_0,
     sources_0})") ||
      !source.contains(R"({"beta"sv,
     "2.0"sv,
     ""sv,
     {},
     ""sv,
     ""sv,
     ""sv,
     false,
     {},
     {}})")) {
    return 2;
  }
  if (whence::to_cpp_source(components, options) != source ||
      !whence::to_cpp_source({}, {}).contains("components() { return {}; }")) {
    return 3;
  }
  try {
    static_cast<void>(whence::to_cpp_source(
        components, {.source_url = "", .port_roots = {"no-such-directory"}}));
    return 4;
  } catch (const std::runtime_error&) {
    return 0;
  }
}
