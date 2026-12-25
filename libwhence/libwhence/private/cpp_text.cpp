// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/private/cpp_text.hpp>

#include <cstddef>
#include <format>
#include <iterator>
#include <string>
#include <string_view>

namespace whence::details {
std::string cpp_literal(std::string_view text) {
  std::string literal = "\"";
  for (const char character : text) {
    const auto byte = static_cast<unsigned char>(character);
    if (character == '"' || character == '\\') {
      literal.push_back('\\');
      literal.push_back(character);
    } else if (byte >= 0x20 && byte < 0x7F) {
      literal.push_back(character);
    } else {
      // Octal: always three digits, while a hexadecimal escape would take
      // the digits that follow it.
      std::format_to(std::back_inserter(literal), "\\{:03o}",
                     static_cast<unsigned>(byte));
    }
  }
  return literal + "\"sv";
}

std::string cpp_array(std::string_view text) {
  constexpr std::size_t bytes_per_line = 20;
  std::string array = "{";
  std::size_t column = 0;
  for (const char character : text) {
    if (column++ % bytes_per_line == 0) {
      array += "\n    ";
    }
    const auto byte = static_cast<unsigned char>(character);
    if (byte < 0x80) {
      std::format_to(std::back_inserter(array), "{},",
                     static_cast<unsigned>(byte));
    } else {
      // As a number it would not fit a signed char without a cast.
      std::format_to(std::back_inserter(array), "'\\x{:x}',",
                     static_cast<unsigned>(byte));
    }
  }
  return array + "}";
}
}  // namespace whence::details
