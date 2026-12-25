// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/report.hpp>

#include <libwhence/libwhence.hpp>
#include <libwhence/private/json.hpp>

#include <algorithm>
#include <chrono>
#include <string>
#include <string_view>
#include <vector>

namespace {
using whence::details::JsonValue;

std::string_view text_at(const JsonValue& value, std::string_view name) {
  const JsonValue* member = value.find(name);
  return member != nullptr ? member->text() : std::string_view();
}

bool relates(const JsonValue& document, std::string_view from,
             std::string_view type, std::string_view to) {
  const JsonValue* list = document.find("relationships");
  return list != nullptr &&
         std::ranges::any_of(
             list->elements(), [&](const JsonValue& relationship) {
               return text_at(relationship, "spdxElementId") == from &&
                      text_at(relationship, "relationshipType") == type &&
                      text_at(relationship, "relatedSpdxElement") == to;
             });
}
}  // namespace

int main() {
  // What is tested: to_spdx() and to_json() for a component with a patch and
  //   a source and without a declared license.
  // Success criteria: the SBOM has the given time, a percent-encoded
  //   namespace, the fingerprint, four packages and the relationships
  //   between application, component, source and patch; the recipe is no
  //   patch; the same arguments give the same document and another time
  //   another namespace; an absent license is NOASSERTION in the SBOM and
  //   null in the JSON.
  // Why it matters: recipients check the SBOM with their own tools; a patch
  //   or a source it leaves out would claim unmodified upstream code.
  //
  // Given
  whence::Component component{.name = "alpha", .version = "1.0"};
  component.port_files = {{.name = "fix.patch", .sha256 = "aa"},
                          {.name = "portfile.cmake", .sha256 = "bb"}};
  component.sources = {{.name = "up/alpha", .location = "git+https://e"}};
  const std::vector components{component};
  const whence::Application application{
      .name = "my app", .version = "2", .source_url = "https://e/src"};
  constexpr std::chrono::sys_seconds created{
      std::chrono::seconds{1'700'000'000}};

  // When
  const std::string spdx = whence::to_spdx(application, components, created);
  const JsonValue document = whence::details::parse_json(spdx);

  // Then
  const JsonValue* creation = document.find("creationInfo");
  if (creation == nullptr ||
      text_at(*creation, "created") != "2023-11-14T22:13:20Z" ||
      !text_at(document, "documentNamespace")
           .starts_with("https://spdx.org/spdxdocs/my%20app-2-") ||
      !text_at(document, "comment")
           .ends_with(whence::fingerprint(components))) {
    return 1;
  }
  const JsonValue* packages = document.find("packages");
  if (packages == nullptr || packages->elements().size() != 4 ||
      text_at(packages->elements()[0], "sourceInfo") !=
          "Third-party sources and patches: https://e/src" ||
      text_at(packages->elements()[1], "licenseConcluded") != "NOASSERTION") {
    return 2;
  }
  if (!relates(document, "SPDXRef-DOCUMENT", "DESCRIBES",
               "SPDXRef-Application") ||
      !relates(document, "SPDXRef-Application", "DEPENDS_ON",
               "SPDXRef-Package-alpha") ||
      !relates(document, "SPDXRef-Package-alpha", "GENERATED_FROM",
               "SPDXRef-Source-alpha-0") ||
      !relates(document, "SPDXRef-Patch-alpha-0", "PATCH_FOR",
               "SPDXRef-Package-alpha")) {
    return 3;
  }
  const std::string later = whence::to_spdx(application, components,
                                            created + std::chrono::seconds{1});
  if (whence::to_spdx(application, components, created) != spdx ||
      text_at(whence::details::parse_json(later), "documentNamespace") ==
          text_at(document, "documentNamespace")) {
    return 4;
  }

  const std::string json = whence::to_json(components);
  if (!json.contains(R"("license": null)") ||
      !json.contains(whence::fingerprint(components))) {
    return 5;
  }
  return 0;
}
