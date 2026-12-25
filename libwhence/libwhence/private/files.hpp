// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

#include <filesystem>
#include <string>

namespace whence::details {
// The whole content of a file. Throws std::runtime_error, with the path, if
// it cannot be read.
std::string read_file(const std::filesystem::path& path);

// A path as text in UTF-8. path::string() uses the code page of the program on
// Windows, and throws for what that cannot hold.
std::string to_text(const std::filesystem::path& path);
}  // namespace whence::details
