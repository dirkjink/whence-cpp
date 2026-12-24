#include <libwhence/core/text.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>

// libFuzzer's entry point; the name is fixed by libFuzzer.
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data,
                                      std::size_t size) {
  // What is tested: whence::core::enclose() with arbitrary bytes as prefix,
  //   text and suffix, embedded zero bytes included.
  // Success criteria: the result is exactly prefix + text + suffix: its size
  //   is the sum of the three sizes, it starts with the prefix, continues
  //   with the text and ends with the suffix.
  // Why it matters: enclose() builds every greeting from a name the user
  //   supplies; no input may make it drop, reorder or overrun bytes.
  //
  // Given: the first two bytes choose the sizes of prefix and text, the
  //   rest of the input is split there; so every part can be empty or
  //   long, independently of the others
  // libFuzzer's interface takes unsigned bytes; the text is char.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const std::string_view input(reinterpret_cast<const char*>(data), size);
  const std::size_t head = std::min<std::size_t>(input.size(), 2);
  const std::string_view rest = input.substr(head);
  const std::size_t prefix_size =
      head > 0 ? static_cast<unsigned char>(input.front()) % (rest.size() + 1)
               : 0;
  const std::string_view prefix = rest.substr(0, prefix_size);
  const std::string_view after = rest.substr(prefix_size);
  const std::size_t text_size =
      head > 1 ? static_cast<unsigned char>(input[1]) % (after.size() + 1) : 0;
  const std::string_view text = after.substr(0, text_size);
  const std::string_view suffix = after.substr(text_size);

  // When
  const std::string result = whence::core::enclose(prefix, text, suffix);

  // Then
  const std::string_view out = result;
  if (out.size() != prefix.size() + text.size() + suffix.size() ||
      !out.starts_with(prefix) ||
      out.substr(prefix.size(), text.size()) != text ||
      !out.ends_with(suffix)) {
    std::abort();
  }
  return 0;
}
