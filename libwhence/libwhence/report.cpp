// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/report.hpp>

#include <libwhence/libwhence.hpp>
#include <libwhence/private/json.hpp>
#include <libwhence/private/sha256.hpp>
#include <libwhence/version.hpp>

#include <chrono>
#include <cstddef>
#include <format>
#include <iterator>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace whence {
namespace {
using details::json_array;
using details::json_object;
using details::json_text;
using details::JsonValue;

constexpr std::string_view no_assertion = "NOASSERTION";

// Letters, digits, '.' and '-' stay: what an SPDX identifier may hold.
bool is_identifier_character(char character) {
  return (character >= 'a' && character <= 'z') ||
         (character >= 'A' && character <= 'Z') ||
         (character >= '0' && character <= '9') || character == '.' ||
         character == '-';
}

std::string percent_encoded(std::string_view text) {
  std::string encoded;
  for (const char character : text) {
    if (is_identifier_character(character)) {
      encoded.push_back(character);
    } else {
      std::format_to(
          std::back_inserter(encoded), "%{:02X}",
          static_cast<unsigned>(static_cast<unsigned char>(character)));
    }
  }
  return encoded;
}

std::string element_id(std::string_view kind, std::string_view name) {
  std::string id = std::format("SPDXRef-{}-", kind);
  for (const char character : name) {
    id.push_back(is_identifier_character(character) ? character : '-');
  }
  return id;
}

JsonValue checksums(std::string_view algorithm, std::string_view digest) {
  return json_array(
      {json_object({{.name = "algorithm", .value = json_text(algorithm)},
                    {.name = "checksumValue", .value = json_text(digest)}})});
}

std::string_view or_no_assertion(std::string_view text) {
  return text.empty() ? no_assertion : text;
}

// The members that every package of the SBOM has. filesAnalyzed is false:
// the document lists no single files.
JsonValue::Object package(std::string_view id, std::string_view name,
                          std::string_view location, std::string_view license) {
  return {{.name = "name", .value = json_text(name)},
          {.name = "SPDXID", .value = json_text(id)},
          {.name = "downloadLocation",
           .value = json_text(or_no_assertion(location))},
          {.name = "filesAnalyzed", .value = JsonValue(false)},
          {.name = "licenseConcluded", .value = json_text(license)},
          {.name = "licenseDeclared", .value = json_text(no_assertion)},
          {.name = "copyrightText", .value = json_text(no_assertion)}};
}

void add_text(JsonValue::Object& members, std::string_view name,
              std::string_view text) {
  if (!text.empty()) {
    members.push_back({.name = std::string(name), .value = json_text(text)});
  }
}

// Collects the packages of the SBOM and how they relate.
class Bill {
 public:
  explicit Bill(const Application& application) {
    JsonValue::Object members =
        package(application_id, application.name, {}, no_assertion);
    add_text(members, "versionInfo", application.version);
    if (!application.source_url.empty()) {
      add_text(members, "sourceInfo",
               "Third-party sources and patches: " + application.source_url);
    }
    packages_.push_back(json_object(std::move(members)));
    relate("SPDXRef-DOCUMENT", "DESCRIBES", application_id);
  }

  void add(const Component& component) {
    const std::string id = element_id("Package", component.name);
    JsonValue::Object members =
        package(id, component.name, component.recipe_location,
                component.license.value_or(std::string(no_assertion)));
    add_text(members, "versionInfo", component.version);
    add_text(members, "homepage", component.homepage);
    add_text(members, "description", component.description);
    if (!component.package_url.empty()) {
      members.push_back(
          {.name = "externalRefs",
           .value = json_array({json_object(
               {{.name = "referenceCategory",
                 .value = json_text("PACKAGE-MANAGER")},
                {.name = "referenceType", .value = json_text("purl")},
                {.name = "referenceLocator",
                 .value = json_text(component.package_url)}})})});
    }
    packages_.push_back(json_object(std::move(members)));
    relate(application_id, "DEPENDS_ON", id);
    add_patches(component, id);
    add_sources(component, id);
  }

  [[nodiscard]] JsonValue packages() const { return json_array(packages_); }
  [[nodiscard]] JsonValue relationships() const {
    return json_array(relationships_);
  }

 private:
  static constexpr std::string_view application_id = "SPDXRef-Application";

  // A patch is a package here, not a file: SPDX requires a SHA-1 for every
  // file entry, which vcpkg does not record. The relationship is PATCH_FOR,
  // not PATCH_APPLIED: a port may apply a patch only on some platforms.
  void add_patches(const Component& component, std::string_view id) {
    std::size_t index = 0;
    for (const PortFile& file : component.port_files) {
      if (!is_patch(file)) {
        continue;
      }
      const std::string patch_id =
          element_id("Patch", std::format("{}-{}", component.name, index++));
      JsonValue::Object members =
          package(patch_id, file.name, {}, no_assertion);
      add_text(members, "primaryPackagePurpose", "FILE");
      members.push_back(
          {.name = "checksums", .value = checksums("SHA256", file.sha256)});
      packages_.push_back(json_object(std::move(members)));
      relate(patch_id, "PATCH_FOR", id);
    }
  }

  void add_sources(const Component& component, std::string_view id) {
    std::size_t index = 0;
    for (const Source& source : component.sources) {
      const std::string source_id =
          element_id("Source", std::format("{}-{}", component.name, index++));
      JsonValue::Object members =
          package(source_id, source.name, source.location, no_assertion);
      if (!source.sha512.empty()) {
        members.push_back(
            {.name = "checksums", .value = checksums("SHA512", source.sha512)});
      }
      packages_.push_back(json_object(std::move(members)));
      relate(id, "GENERATED_FROM", source_id);
    }
  }

  void relate(std::string_view from, std::string_view type,
              std::string_view to) {
    relationships_.push_back(
        json_object({{.name = "spdxElementId", .value = json_text(from)},
                     {.name = "relationshipType", .value = json_text(type)},
                     {.name = "relatedSpdxElement", .value = json_text(to)}}));
  }

  JsonValue::Array packages_;
  JsonValue::Array relationships_;
};

JsonValue to_value(const Component& component) {
  JsonValue::Array port_files;
  for (const PortFile& file : component.port_files) {
    port_files.push_back(
        json_object({{.name = "name", .value = json_text(file.name)},
                     {.name = "sha256", .value = json_text(file.sha256)},
                     {.name = "patch", .value = JsonValue(is_patch(file))}}));
  }
  JsonValue::Array sources;
  for (const Source& source : component.sources) {
    sources.push_back(
        json_object({{.name = "name", .value = json_text(source.name)},
                     {.name = "location", .value = json_text(source.location)},
                     {.name = "sha512", .value = json_text(source.sha512)}}));
  }
  return json_object(
      {{.name = "name", .value = json_text(component.name)},
       {.name = "version", .value = json_text(component.version)},
       {.name = "license",
        .value =
            component.license ? json_text(*component.license) : JsonValue()},
       {.name = "homepage", .value = json_text(component.homepage)},
       {.name = "description", .value = json_text(component.description)},
       {.name = "packageUrl", .value = json_text(component.package_url)},
       {.name = "recipeLocation",
        .value = json_text(component.recipe_location)},
       {.name = "packageAbi", .value = json_text(component.package_abi)},
       {.name = "portFiles", .value = json_array(std::move(port_files))},
       {.name = "sources", .value = json_array(std::move(sources))},
       {.name = "licenseSha256", .value = json_text(component.license_sha256)},
       {.name = "licenseText", .value = json_text(component.license_text)}});
}
}  // namespace

std::string to_json(std::span<const Component> components) {
  JsonValue::Array values;
  for (const Component& component : components) {
    values.push_back(to_value(component));
  }
  return details::write_json(json_object(
      {{.name = "fingerprint", .value = json_text(fingerprint(components))},
       {.name = "components", .value = json_array(std::move(values))}}));
}

std::string to_spdx(const Application& application,
                    std::span<const Component> components,
                    std::chrono::sys_seconds created) {
  Bill bill(application);
  for (const Component& component : components) {
    bill.add(component);
  }
  const std::string timestamp = std::format("{:%FT%TZ}", created);

  // SPDX wants a namespace that no other document has: it depends on
  // everything the document says.
  const std::string content = timestamp + details::write_json(bill.packages()) +
                              details::write_json(bill.relationships());
  const std::string document_namespace = std::format(
      "https://spdx.org/spdxdocs/{}-{}-{}", percent_encoded(application.name),
      percent_encoded(application.version), details::sha256(content));

  return details::write_json(json_object(
      {{.name = "spdxVersion", .value = json_text("SPDX-2.3")},
       {.name = "dataLicense", .value = json_text("CC0-1.0")},
       {.name = "SPDXID", .value = json_text("SPDXRef-DOCUMENT")},
       {.name = "name",
        .value = json_text(application.name + "-" + application.version)},
       {.name = "documentNamespace", .value = json_text(document_namespace)},
       {.name = "comment",
        .value = json_text("Third-party inventory fingerprint: " +
                           fingerprint(components))},
       {.name = "creationInfo",
        .value = json_object(
            {{.name = "created", .value = json_text(timestamp)},
             {.name = "creators",
              .value = json_array(
                  {json_text("Tool: whence-" LIBWHENCE_VERSION_STR)})}})},
       {.name = "packages", .value = bill.packages()},
       {.name = "relationships", .value = bill.relationships()}}));
}
}  // namespace whence
