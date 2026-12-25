// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/private/files.hpp>

#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <stdexcept>
#include <string>

namespace whence::details {
std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  // On POSIX a directory opens, but does not read.
  if (!in || std::filesystem::is_directory(path)) {
    throw std::runtime_error("cannot read " + to_text(path));
  }
  std::string content{std::istreambuf_iterator<char>(in), {}};
  if (in.bad()) {
    throw std::runtime_error("cannot read " + to_text(path));
  }
  return content;
}

std::string to_text(const std::filesystem::path& path) {
  const std::u8string text = path.u8string();
  return {text.begin(), text.end()};
}
}  // namespace whence::details
