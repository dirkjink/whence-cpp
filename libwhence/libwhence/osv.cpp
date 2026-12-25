// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/osv.hpp>

#include <libwhence/libwhence.hpp>
#include <libwhence/private/json.hpp>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace whence {
namespace {
using details::json_object;
using details::json_text;
using details::JsonValue;

struct GitReference {
  std::string repository;
  std::string reference;
};

// An SPDX download location "git+https://<host>/<path>@<tag or commit>".
std::optional<GitReference> git_reference(std::string_view location) {
  constexpr std::string_view scheme = "git+";
  if (!location.starts_with("git+https://")) {
    return std::nullopt;
  }
  location.remove_prefix(scheme.size());
  const std::size_t separator = location.find('@');
  if (separator == std::string_view::npos || separator + 1 == location.size()) {
    return std::nullopt;
  }
  std::string repository(location.substr(0, separator));
  // OSV's documentation names repositories with this ending.
  if (!repository.ends_with(".git")) {
    repository += ".git";
  }
  return GitReference{.repository = std::move(repository),
                      .reference = std::string(location.substr(separator + 1))};
}

bool is_commit(std::string_view reference) {
  constexpr std::size_t sha1_digits = 40;
  return reference.size() == sha1_digits &&
         reference.find_first_not_of("0123456789abcdef") ==
             std::string_view::npos;
}

std::string text_at(const JsonValue& value, std::string_view name) {
  const JsonValue* member = value.find(name);
  return std::string(member != nullptr ? member->text() : std::string_view());
}

// The first line, cut to a length that fits a report. Many CVE records have
// no summary, only details of several paragraphs.
std::string first_line(std::string_view text) {
  constexpr std::size_t limit = 160;
  constexpr std::string_view ellipsis = "...";
  text = text.substr(0, text.find('\n'));
  if (text.size() <= limit) {
    return std::string(text);
  }
  std::size_t end = limit - ellipsis.size();
  // Not in the middle of a UTF-8 sequence: back to its first byte.
  while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0U) == 0x80U) {
    --end;
  }
  return std::string(text.substr(0, end)).append(ellipsis);
}

Advisory to_advisory(const JsonValue& record) {
  Advisory advisory{.id = text_at(record, "id"),
                    .aliases = {},
                    .summary = first_line(text_at(record, "summary")),
                    .severity = {}};
  if (advisory.id.empty()) {
    throw std::runtime_error("OSV returned an advisory without an id");
  }
  if (advisory.summary.empty()) {
    advisory.summary = first_line(text_at(record, "details"));
  }
  if (const JsonValue* aliases = record.find("aliases")) {
    for (const JsonValue& alias : aliases->elements()) {
      advisory.aliases.emplace_back(alias.text());
    }
  }
  if (const JsonValue* severities = record.find("severity")) {
    // The newest version of CVSS comes last if there are several.
    for (const JsonValue& severity : severities->elements()) {
      advisory.severity = text_at(severity, "score");
    }
  }
  if (const JsonValue* specific = record.find("database_specific")) {
    const JsonValue* disputed = specific->find("isDisputed");
    const bool* flag =
        disputed != nullptr ? std::get_if<bool>(&disputed->data()) : nullptr;
    advisory.disputed = flag != nullptr && *flag;
  }
  return advisory;
}
}  // namespace

std::optional<std::string> osv_query(const Source& source,
                                     std::string_view page_token) {
  const std::optional<GitReference> git = git_reference(source.location);
  if (!git) {
    return std::nullopt;
  }
  JsonValue::Object query;
  if (is_commit(git->reference)) {
    query.push_back({.name = "commit", .value = json_text(git->reference)});
  } else {
    query.push_back({.name = "package",
                     .value = json_object(
                         {{.name = "name", .value = json_text(git->repository)},
                          {.name = "ecosystem", .value = json_text("GIT")}})});
    query.push_back({.name = "version", .value = json_text(git->reference)});
  }
  if (!page_token.empty()) {
    query.push_back({.name = "page_token", .value = json_text(page_token)});
  }
  return details::write_json(json_object(std::move(query)));
}

OsvAnswer read_osv_answer(std::string_view answer) {
  const JsonValue document = details::parse_json(answer);
  const auto* members = std::get_if<JsonValue::Object>(&document.data());
  // OSV answers {} if it knows nothing. Anything else without the expected
  // members, such as {"code": 3, "message": "..."}, is no answer.
  const bool known =
      members != nullptr &&
      std::ranges::all_of(*members, [](const details::JsonMember& member) {
        return member.name == "vulns" || member.name == "next_page_token";
      });
  if (!known) {
    const std::string message = text_at(document, "message");
    throw std::runtime_error("unexpected answer of OSV" +
                             (message.empty() ? "" : ": " + message));
  }
  OsvAnswer result{.advisories = {},
                   .next_page_token = text_at(document, "next_page_token")};
  if (const JsonValue* records = document.find("vulns")) {
    if (!std::holds_alternative<JsonValue::Array>(records->data())) {
      throw std::runtime_error("unexpected answer of OSV: vulns is no array");
    }
    for (const JsonValue& record : records->elements()) {
      if (record.find("withdrawn") == nullptr) {
        result.advisories.push_back(to_advisory(record));
      }
    }
  }
  return result;
}
}  // namespace whence
