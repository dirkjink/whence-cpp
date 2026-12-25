// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/private/cpp_text.hpp>

#include <string_view>

int main() {
  // What is tested: cpp_literal() and cpp_array() with quotes, backslashes,
  //   line feeds, zero bytes, UTF-8 and a digit after an escape.
  // Success criteria: exactly the expected C++ text.
  // Why it matters: the texts come from packages and become source code of
  //   the application; one that ended its literal could add code to it.
  using namespace std::string_view_literals;
  using whence::details::cpp_array;
  using whence::details::cpp_literal;
  if (cpp_literal("a\"b\\c") != R"("a\"b\\c"sv)" ||
      cpp_literal("\n1\0?\xC3\xA9"sv) != R"("\0121\000?\303\251"sv)" ||
      cpp_literal("") != R"(""sv)") {
    return 1;
  }
  if (cpp_array("Hi\xC3"sv) != "{\n    72,105,'\\xc3',}" ||
      cpp_array("012345678901234567890") !=
          "{\n    48,49,50,51,52,53,54,55,56,57,48,49,50,51,52,53,54,55,56,57,"
          "\n    48,}") {
    return 2;
  }
  return 0;
}
