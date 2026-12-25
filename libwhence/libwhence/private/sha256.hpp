// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <string_view>

namespace whence::details {
// SHA-256 (FIPS 180-4) of the bytes of data, as lowercase hexadecimal digits.
std::string sha256(std::string_view data);
}  // namespace whence::details
