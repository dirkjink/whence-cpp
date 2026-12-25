// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/libwhence.hpp>

#include <libwhence/private/json.hpp>
#include <libwhence/report.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <stdexcept>
#include <string_view>

// libFuzzer's entry point; the name is fixed by libFuzzer.
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data,
                                      std::size_t size) {
  // What is tested: read_component() with arbitrary bytes as SPDX document,
  //   and both reports on every component it accepts.
  // Success criteria: a document is rejected with std::runtime_error or
  //   gives a component with name, version and ABI hash, port files sorted by
  //   name and a homepage without control characters; both reports are
  //   valid JSON.
  // Why it matters: the documents belong to the packages, not to us; none
  //   may crash the reader or break the SBOM that is passed on.
  //
  // Given
  // libFuzzer's interface takes unsigned bytes; the text is char.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const std::string_view input(reinterpret_cast<const char*>(data), size);
  whence::Component component;
  try {
    component = whence::read_component(input, "license text");
  } catch (const std::runtime_error&) {
    return 0;
  }

  // When / Then
  const bool clean_homepage = std::ranges::all_of(
      component.homepage, [](char character) { return character > 0x20; });
  if (component.name.empty() || component.version.empty() ||
      component.package_abi.empty() || !clean_homepage ||
      !std::ranges::is_sorted(component.port_files, {},
                              &whence::PortFile::name)) {
    std::abort();
  }
  // An exception here ends the program, as an abort would.
  const std::span components(&component, 1);
  static_cast<void>(whence::details::parse_json(whence::to_json(components)));
  static_cast<void>(whence::details::parse_json(
      whence::to_spdx({.name = "app", .version = "1"}, components,
                      std::chrono::sys_seconds())));
  return 0;
}
