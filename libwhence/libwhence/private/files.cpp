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
  // On Linux a directory opens, but does not read.
  if (!in || std::filesystem::is_directory(path)) {
    throw std::runtime_error("cannot read " + path.string());
  }
  std::string content{std::istreambuf_iterator<char>(in), {}};
  if (in.bad()) {
    throw std::runtime_error("cannot read " + path.string());
  }
  return content;
}
}  // namespace whence::details
