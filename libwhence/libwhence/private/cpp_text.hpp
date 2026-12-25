// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <string_view>

namespace whence::details {
// The text as a C++ string_view literal on one line, "..."sv. Everything but
// printable ASCII is escaped, so that no text can end the literal.
std::string cpp_literal(std::string_view text);

// The text as the initializer of an array of char, {72,105,...}. For long
// texts: C++ compilers limit the length of a literal.
std::string cpp_array(std::string_view text);
}  // namespace whence::details
