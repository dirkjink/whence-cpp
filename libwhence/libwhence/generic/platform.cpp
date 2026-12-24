#include <libwhence/private/platform.hpp>

#include <string_view>

// Portable fallback without any platform API.
namespace whence::details {
std::string_view platform_name() { return "generic"; }
}  // namespace whence::details
