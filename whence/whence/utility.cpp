#include <whence/utility.hpp>

#include <span>
#include <string_view>

namespace whence_app {
std::string_view pick_name(std::span<char* const> args) {
  return args.size() > 1 ? std::string_view(args[1])
                         : std::string_view("World");
}
}  // namespace whence_app
