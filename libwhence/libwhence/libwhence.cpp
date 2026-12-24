#include <libwhence/libwhence.hpp>

#include <libwhence/core/text.hpp>
#include <libwhence/details/format.hpp>
#include <libwhence/private/platform.hpp>

#include <string>
#include <string_view>

namespace whence {
std::string greet(std::string_view name) {
  return core::enclose("Hello, ", details::decorate(name), "!");
}

std::string_view platform() { return details::platform_name(); }
}  // namespace whence
