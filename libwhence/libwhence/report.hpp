// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief Machine-readable reports: the inventory as JSON and as an SBOM.

#include <libwhence/export.hpp>
#include <libwhence/libwhence.hpp>

#include <chrono>
#include <span>
#include <string>

namespace whence {
// The initializers let callers name only some members: without them, GCC
// warns about the others (-Wmissing-field-initializers).
// NOLINTBEGIN(readability-redundant-member-init)

/// \brief The application that ships the components.
struct Application {
  /// \brief Name of the application.
  std::string name{};
  /// \brief Version of the application.
  std::string version{};
  /// \brief Where recipients find sources and patches; may be empty.
  std::string source_url{};
};
// NOLINTEND(readability-redundant-member-init)

/// \brief Writes the inventory with every field, license texts included.
/// \param components The components, sorted by name.
/// \return A JSON document that ends with a newline.
[[nodiscard]] LIBWHENCE_EXPORT std::string to_json(
    std::span<const Component> components);

/// \brief Writes one SPDX 2.3 document for the application.
///
/// The application depends on every component; each component names its
/// upstream sources and its patches. The comment of the document holds the
/// fingerprint().
/// \param application The application, root of the document.
/// \param components The components, sorted by name.
/// \param created Creation time of the document. The same arguments give the
///        same document, byte for byte.
/// \return A JSON document that ends with a newline.
[[nodiscard]] LIBWHENCE_EXPORT std::string to_spdx(
    const Application& application, std::span<const Component> components,
    std::chrono::sys_seconds created);
}  // namespace whence
