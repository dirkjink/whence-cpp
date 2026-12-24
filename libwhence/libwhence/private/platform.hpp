#pragma once

#include <string_view>

// Internal: implemented once per platform in libwhence/posix/ or
// libwhence/generic/, selected by LIBWHENCE_PLATFORM. Never installed.
namespace whence::details {
std::string_view platform_name();
}
