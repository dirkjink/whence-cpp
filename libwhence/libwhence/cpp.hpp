// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The inventory as C++ code, to compile it into the application.
///
/// The code needs C++20 and only the standard library, not libwhence.

#include <libwhence/export.hpp>
#include <libwhence/libwhence.hpp>

#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace whence {
/// \brief What the generated code holds besides the inventory.
struct CppOptions {
  /// \brief Where recipients find sources and patches; may be empty.
  std::string source_url;
  /// \brief Port directories as for read_port_file(). If there are any, the
  ///        content of every recipe and patch is included.
  std::vector<std::filesystem::path> port_roots;
};

/// \brief Writes the header that declares the inventory.
///
/// It is the same for every application: `whence::attached::components()`,
/// `fingerprint()` and `source_url()`.
/// \return The text of `whence/attached.hpp`.
[[nodiscard]] LIBWHENCE_EXPORT std::string to_cpp_header();

/// \brief Writes the source that defines what to_cpp_header() declares.
///
/// All data is constant: there is no code to run before `main()`.
/// \param components The components, sorted by name.
/// \param options What to include besides.
/// \return The text of the source. The same arguments give the same text.
/// \throws std::runtime_error if CppOptions::port_roots are given and none
///         holds a recipe or a patch as it was built.
[[nodiscard]] LIBWHENCE_EXPORT std::string to_cpp_source(
    std::span<const Component> components, const CppOptions& options);
}  // namespace whence
