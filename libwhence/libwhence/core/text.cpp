#include <libwhence/core/text.hpp>

#include <string>
#include <string_view>

namespace whence::core {
std::string enclose(std::string_view prefix, std::string_view text,
                    std::string_view suffix) {
  std::string result;
  result.reserve(prefix.size() + text.size() + suffix.size());
  result.append(prefix).append(text).append(suffix);
  return result;
}
}  // namespace whence::core
