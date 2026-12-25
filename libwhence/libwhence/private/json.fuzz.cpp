// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/private/json.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <string_view>

// libFuzzer's entry point; the name is fixed by libFuzzer.
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data,
                                      std::size_t size) {
  // What is tested: parse_json() with arbitrary bytes, and write_json() on
  //   every document it accepts.
  // Success criteria: a document is rejected with std::runtime_error or
  //   accepted; what write_json() makes of an accepted one is accepted
  //   again and written the same way.
  // Why it matters: the documents come from outside; no input may crash the
  //   reader, and the reports must stay valid JSON whatever they quote.
  //
  // Given
  // libFuzzer's interface takes unsigned bytes; the text is char.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const std::string_view input(reinterpret_cast<const char*>(data), size);
  std::string written;
  try {
    written = whence::details::write_json(whence::details::parse_json(input));
  } catch (const std::runtime_error&) {
    return 0;
  }

  // When / Then: an exception here ends the program, as an abort would
  if (whence::details::write_json(whence::details::parse_json(written)) !=
      written) {
    std::abort();
  }
  return 0;
}
