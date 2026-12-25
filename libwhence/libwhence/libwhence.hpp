// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief Reads the third-party components that vcpkg installed.

#include <libwhence/export.hpp>

#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace whence {
// The initializers let callers name only some members: without them, GCC
// warns about the others (-Wmissing-field-initializers).
// NOLINTBEGIN(readability-redundant-member-init)

/// \brief A file of a vcpkg port: its recipe or one of its patches.
struct PortFile {
  /// \brief Path inside the port, such as `portfile.cmake`.
  std::string name{};
  /// \brief SHA-256 of the content, as 64 lowercase hexadecimal digits.
  std::string sha256{};
};

/// \brief An upstream source that a component was built from.
struct Source {
  /// \brief Name of the upstream project, such as `madler/zlib`.
  std::string name{};
  /// \brief Where vcpkg obtained it, as an SPDX download location.
  std::string location{};
  /// \brief SHA-512 of the archive; empty if vcpkg recorded none.
  std::string sha512{};
};

/// \brief A third-party component as vcpkg built and installed it.
struct Component {
  /// \brief Name of the vcpkg port.
  std::string name{};
  /// \brief Upstream version, with the port version after a `#`.
  std::string version{};
  /// \brief SPDX license expression; absent if the port declares none, and
  ///        then only #license_text tells the terms.
  std::optional<std::string> license{};
  /// \brief The complete license text, copyright notices included.
  std::string license_text{};
  /// \brief SHA-256 of #license_text.
  std::string license_sha256{};
  /// \brief Web page of the project; empty unless it is an http(s) URL.
  std::string homepage{};
  /// \brief One-line description; may be empty.
  std::string description{};
  /// \brief Package URL (purl); may be empty.
  std::string package_url{};
  /// \brief Origin of the port recipe; `NOASSERTION` for an overlay port.
  std::string recipe_location{};
  /// \brief vcpkg's ABI hash. It covers the recipe, the triplet, the compiler
  ///        and the dependencies, so it differs between platforms.
  std::string package_abi{};
  /// \brief The recipe `portfile.cmake` and the patches, sorted by name.
  std::vector<PortFile> port_files{};
  /// \brief The upstream sources.
  std::vector<Source> sources{};
};
// NOLINTEND(readability-redundant-member-init)

/// \brief Tells a patch from the recipe.
/// \param file A file of a port.
/// \return `true` for `*.patch` and `*.diff`.
[[nodiscard]] LIBWHENCE_EXPORT bool is_patch(const PortFile& file);

/// \brief Reads one component from the SPDX document vcpkg writes for it.
/// \param spdx_document Content of `share/<port>/vcpkg.spdx.json`.
/// \param license_text Content of `share/<port>/copyright`.
/// \return The component.
/// \throws std::runtime_error if the document is not valid JSON or lacks
///         what every document of vcpkg holds.
[[nodiscard]] LIBWHENCE_EXPORT Component
read_component(std::string_view spdx_document, std::string license_text);

/// \brief Reads all components of a vcpkg installation, sorted by name.
///
/// vcpkg's own build helpers (`vcpkg-*`) are left out: they are not shipped.
/// \param triplet_directory The directory `<installed>/<triplet>`.
/// \return The components; empty if nothing is installed.
/// \throws std::runtime_error if a component cannot be read, or if its
///         license text is missing.
[[nodiscard]] LIBWHENCE_EXPORT std::vector<Component> read_components(
    const std::filesystem::path& triplet_directory);

/// \brief Finds the triplets of a vcpkg installation.
/// \param installed_directory The directory `vcpkg_installed`.
/// \return The names of the subdirectories that hold packages, sorted.
/// \throws std::runtime_error if the directory does not exist.
[[nodiscard]] LIBWHENCE_EXPORT std::vector<std::string> find_triplets(
    const std::filesystem::path& installed_directory);

/// \brief Reads a recipe or a patch from the port directories.
/// \param component The component the file belongs to.
/// \param file One of its #Component::port_files.
/// \param roots Directories searched in order: a ports root (`<root>/<port>/`),
///        a single port, vcpkg's versioned checkouts
///        (`<root>/<port>/<git tree>/`), or its cache of a git registry
///        (`<root>/<git tree>/`).
/// \return The content whose SHA-256 is the recorded one; absent if no root
///         holds it. A file that was changed since the build is not returned.
[[nodiscard]] LIBWHENCE_EXPORT std::optional<std::string> read_port_file(
    const Component& component, const PortFile& file,
    std::span<const std::filesystem::path> roots);

/// \brief Name of the definition by which fingerprint() is calculated.
///
/// It is part of every fingerprint. Another definition gets another name, so
/// that a changed calculation is not taken for a changed inventory. The
/// definition is in `docs/fingerprint.md`.
inline constexpr std::string_view fingerprint_schema = "whence-v1";

/// \brief One hash over the whole inventory, to tell whether it changed.
///
/// It covers name, version, license, license text, recipe and patches of all
/// components. It leaves out the ABI hash, which differs per compiler, and
/// the homepage. It is a checksum, not a signature.
/// \param components The components, sorted by name.
/// \return #fingerprint_schema, a colon and a SHA-256 as 64 lowercase
///         hexadecimal digits. Two fingerprints are comparable only if their
///         schemas are equal.
[[nodiscard]] LIBWHENCE_EXPORT std::string fingerprint(
    std::span<const Component> components);
}  // namespace whence
