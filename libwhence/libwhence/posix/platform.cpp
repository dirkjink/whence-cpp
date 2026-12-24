#include <libwhence/private/platform.hpp>

#include <string_view>

#include <unistd.h>

static_assert(_POSIX_VERSION > 0, "libwhence/posix requires a POSIX system");

namespace whence::details {
std::string_view platform_name() { return "posix"; }
}  // namespace whence::details
