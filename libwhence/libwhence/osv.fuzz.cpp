// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/osv.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <string_view>

// libFuzzer's entry point; the name is fixed by libFuzzer.
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data,
                                      std::size_t size) {
  // What is tested: read_osv_answer() with arbitrary bytes.
  // Success criteria: an answer is rejected with std::runtime_error or
  //   gives advisories that all have an id and a summary of one short line.
  // Why it matters: the answer comes over the network; none may crash the
  //   program or flood its report.
  //
  // Given
  // libFuzzer's interface takes unsigned bytes; the text is char.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const std::string_view input(reinterpret_cast<const char*>(data), size);
  whence::OsvAnswer answer;
  try {
    // When
    answer = whence::read_osv_answer(input);
  } catch (const std::runtime_error&) {
    return 0;
  }

  // Then
  const bool valid =
      std::ranges::all_of(answer.advisories, [](const auto& advisory) {
        return !advisory.id.empty() && advisory.summary.size() <= 160 &&
               !advisory.summary.contains('\n');
      });
  if (!valid) {
    std::abort();
  }
  return 0;
}
