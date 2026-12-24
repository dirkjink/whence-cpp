#pragma once

/// \file
/// \brief The greeting and the platform libwhence was built for.

#include <libwhence/export.hpp>

#include <string>
#include <string_view>

namespace whence {
/// \brief Greets \p name.
/// \param name Who is greeted; may be empty.
/// \return `"Hello, <name>!"`.
LIBWHENCE_EXPORT std::string greet(std::string_view name);

/// \brief The platform implementation libwhence was built with.
/// \return `"posix"` or `"generic"`, chosen by the CMake cache variable
///         `LIBWHENCE_PLATFORM`.
LIBWHENCE_EXPORT std::string_view platform();
}  // namespace whence
