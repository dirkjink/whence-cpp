#include <libwhence/details/format.hpp>

#include <libwhence/core/text.hpp>

#include <string>
#include <string_view>

namespace whence::details {
std::string decorate(std::string_view s) { return core::enclose("<", s, ">"); }
}  // namespace whence::details
