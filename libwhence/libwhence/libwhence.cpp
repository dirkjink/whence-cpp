// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/libwhence.hpp>

#include <libwhence/private/files.hpp>
#include <libwhence/private/json.hpp>
#include <libwhence/private/sha256.hpp>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <format>
#include <iterator>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace whence {
namespace {
using details::JsonValue;

constexpr std::string_view recipe_name = "portfile.cmake";
constexpr std::string_view document_name = "vcpkg.spdx.json";
// What the fingerprint holds in place of a license that is not declared.
constexpr std::string_view undeclared_license = "see license text";

const JsonValue::Array& elements_at(const JsonValue& value,
                                    std::string_view name) {
  static const JsonValue::Array none;
  const JsonValue* member = value.find(name);
  return member != nullptr ? member->elements() : none;
}

std::string text_at(const JsonValue& value, std::string_view name) {
  const JsonValue* member = value.find(name);
  return std::string(member != nullptr ? member->text() : std::string_view());
}

std::string required_text_at(const JsonValue& value, std::string_view name) {
  std::string text = text_at(value, name);
  if (text.empty()) {
    throw std::runtime_error(std::format(
        "the SPDX document has no '{}' where one is required", name));
  }
  return text;
}

std::string checksum_at(const JsonValue& value, std::string_view algorithm) {
  for (const JsonValue& checksum : elements_at(value, "checksums")) {
    if (text_at(checksum, "algorithm") == algorithm) {
      return text_at(checksum, "checksumValue");
    }
  }
  return {};
}

bool is_hexadecimal(std::string_view text) {
  return !text.empty() &&
         text.find_first_not_of("0123456789abcdef") == std::string_view::npos;
}

// The URL if it is one a program may offer to open, else empty.
std::string web_url(std::string url) {
  const bool plain = std::ranges::all_of(url, [](char character) {
    const auto byte = static_cast<unsigned char>(character);
    return byte > 0x20 && byte < 0x7F && character != '"';
  });
  if (plain && (url.starts_with("https://") || url.starts_with("http://"))) {
    return url;
  }
  return {};
}

std::string purl_of(const JsonValue& package) {
  for (const JsonValue& reference : elements_at(package, "externalRefs")) {
    if (text_at(reference, "referenceType") == "purl") {
      return text_at(reference, "referenceLocator");
    }
  }
  return {};
}

// vcpkg names a document "<port>:<triplet>@<version> <ABI hash>".
std::string abi_of(const JsonValue& document) {
  const std::string name = required_text_at(document, "name");
  const std::size_t space = name.rfind(' ');
  std::string abi =
      space != std::string::npos ? name.substr(space + 1) : std::string();
  if (!is_hexadecimal(abi)) {
    throw std::runtime_error(
        std::format("no package ABI hash in the document name '{}'", name));
  }
  return abi;
}

// The recipe and the patches. Older versions of vcpkg call the files of the
// port SPDXRef-file-<n>, newer ones SPDXRef-port-file-<n>.
std::vector<PortFile> port_files_of(const JsonValue& document) {
  std::vector<PortFile> port_files;
  for (const JsonValue& entry : elements_at(document, "files")) {
    const std::string id = text_at(entry, "SPDXID");
    if (!id.starts_with("SPDXRef-port-file-") &&
        !id.starts_with("SPDXRef-file-")) {
      continue;
    }
    std::string name = required_text_at(entry, "fileName");
    if (name.starts_with("./")) {
      name.erase(0, 2);
    }
    PortFile file{.name = std::move(name),
                  .sha256 = checksum_at(entry, "SHA256")};
    if (file.name != recipe_name && !is_patch(file)) {
      continue;
    }
    if (!is_hexadecimal(file.sha256)) {
      throw std::runtime_error(
          std::format("no SHA-256 for the port file '{}'", file.name));
    }
    port_files.push_back(std::move(file));
  }
  std::ranges::sort(port_files, {}, &PortFile::name);
  return port_files;
}

std::vector<Source> sources_of(const JsonValue& document) {
  std::vector<Source> sources;
  for (const JsonValue& package : elements_at(document, "packages")) {
    if (text_at(package, "SPDXID").starts_with("SPDXRef-resource-")) {
      sources.push_back({.name = required_text_at(package, "name"),
                         .location = text_at(package, "downloadLocation"),
                         .sha512 = checksum_at(package, "SHA512")});
    }
  }
  return sources;
}

const JsonValue& port_package_of(const JsonValue& document) {
  for (const JsonValue& package : elements_at(document, "packages")) {
    if (text_at(package, "SPDXID") == "SPDXRef-port") {
      return package;
    }
  }
  throw std::runtime_error("the SPDX document describes no vcpkg port");
}

// The subdirectories, sorted: their order differs between file systems.
std::vector<std::filesystem::path> subdirectories(
    const std::filesystem::path& directory) {
  std::vector<std::filesystem::path> found;
  for (const auto& entry : std::filesystem::directory_iterator(directory)) {
    if (entry.is_directory()) {
      found.push_back(entry.path());
    }
  }
  std::ranges::sort(found);
  return found;
}

// The directories share/<port> that hold a document of vcpkg.
std::vector<std::filesystem::path> port_directories(
    const std::filesystem::path& triplet_directory) {
  const std::filesystem::path share = triplet_directory / "share";
  if (!std::filesystem::is_directory(share)) {
    return {};
  }
  std::vector<std::filesystem::path> found = subdirectories(share);
  std::erase_if(found, [](const std::filesystem::path& directory) {
    return !std::filesystem::is_regular_file(directory / document_name);
  });
  return found;
}
}  // namespace

bool is_patch(const PortFile& file) {
  return file.name.ends_with(".patch") || file.name.ends_with(".diff");
}

Component read_component(std::string_view spdx_document,
                         std::string license_text) {
  const JsonValue document = details::parse_json(spdx_document);
  const JsonValue& port = port_package_of(document);

  std::optional<std::string> license = text_at(port, "licenseConcluded");
  if (license->empty() || *license == "NOASSERTION" || *license == "NONE") {
    license.reset();
  }
  std::string license_sha256 = details::sha256(license_text);
  return {.name = required_text_at(port, "name"),
          .version = required_text_at(port, "versionInfo"),
          .license = std::move(license),
          .license_text = std::move(license_text),
          .license_sha256 = std::move(license_sha256),
          .homepage = web_url(text_at(port, "homepage")),
          .description = text_at(port, "description"),
          .package_url = purl_of(port),
          .recipe_location = text_at(port, "downloadLocation"),
          .package_abi = abi_of(document),
          .port_files = port_files_of(document),
          .sources = sources_of(document)};
}

std::vector<Component> read_components(
    const std::filesystem::path& triplet_directory) {
  std::vector<Component> components;
  for (const auto& directory : port_directories(triplet_directory)) {
    if (details::to_text(directory.filename()).starts_with("vcpkg-")) {
      continue;
    }
    try {
      components.push_back(
          read_component(details::read_file(directory / document_name),
                         details::read_file(directory / "copyright")));
    } catch (const std::exception& error) {
      throw std::runtime_error(
          std::format("component {}: {}",
                      details::to_text(directory.filename()), error.what()));
    }
  }
  std::ranges::sort(components, {}, &Component::name);
  return components;
}

std::vector<std::string> find_triplets(
    const std::filesystem::path& installed_directory) {
  if (!std::filesystem::is_directory(installed_directory)) {
    throw std::runtime_error("no directory " +
                             details::to_text(installed_directory));
  }
  std::vector<std::string> triplets;
  for (const auto& directory : subdirectories(installed_directory)) {
    if (!port_directories(directory).empty()) {
      triplets.push_back(details::to_text(directory.filename()));
    }
  }
  return triplets;
}

std::optional<std::string> read_port_file(
    const Component& component, const PortFile& file,
    std::span<const std::filesystem::path> roots) {
  for (const std::filesystem::path& root : roots) {
    const std::filesystem::path port = root / component.name;
    // The narrow candidates come first: a ports root has thousands of
    // subdirectories.
    std::vector<std::filesystem::path> candidates{port, root};
    if (std::filesystem::is_directory(port)) {
      std::ranges::move(subdirectories(port), std::back_inserter(candidates));
    } else if (std::filesystem::is_directory(root)) {
      std::ranges::move(subdirectories(root), std::back_inserter(candidates));
    }
    for (const std::filesystem::path& directory : candidates) {
      const std::filesystem::path path = directory / file.name;
      if (!std::filesystem::is_regular_file(path)) {
        continue;
      }
      std::string content = details::read_file(path);
      if (details::sha256(content) == file.sha256) {
        return content;
      }
    }
  }
  return std::nullopt;
}

// The definition of whence-v1, docs/fingerprint.md. It never changes: another
// calculation needs another fingerprint_schema.
std::string fingerprint(std::span<const Component> components) {
  std::string inventory;
  for (const Component& component : components) {
    std::format_to(std::back_inserter(inventory), "{}|{}|{}|{}|",
                   component.name, component.version,
                   component.license.value_or(std::string(undeclared_license)),
                   component.license_sha256);
    std::string_view separator;
    for (const PortFile& file : component.port_files) {
      std::format_to(std::back_inserter(inventory), "{}{}={}", separator,
                     file.name, file.sha256);
      separator = ";";
    }
    inventory.push_back('\n');
  }
  return std::format("{}:{}", fingerprint_schema, details::sha256(inventory));
}
}  // namespace whence
