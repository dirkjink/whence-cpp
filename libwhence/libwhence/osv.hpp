// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief Questions to and answers from OSV (https://osv.dev), a public
/// database of known vulnerabilities. Nothing here uses the network: the
/// caller sends the question and passes the answer on.

#include <libwhence/export.hpp>
#include <libwhence/libwhence.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace whence {
/// \brief Where OSV takes the questions of osv_query(), as HTTP POST.
inline constexpr std::string_view osv_query_url =
    "https://api.osv.dev/v1/query";

/// \brief A known vulnerability.
struct Advisory {
  /// \brief Identifier in OSV, such as `CVE-2022-37434`.
  std::string id;
  /// \brief Other identifiers of the same vulnerability.
  std::vector<std::string> aliases;
  /// \brief One line about it; may be empty.
  std::string summary;
  /// \brief Severity as a CVSS vector; may be empty.
  std::string severity;
  /// \brief Whether OSV marks it as disputed: its supplier or others
  ///        contradict it.
  bool disputed = false;
};

/// \brief One answer of OSV.
struct OsvAnswer {
  /// \brief The advisories, without withdrawn ones.
  std::vector<Advisory> advisories;
  /// \brief Not empty if there is more: ask again with this token.
  std::string next_page_token;
};

/// \brief Writes the question whether a source has known vulnerabilities.
///
/// OSV knows C and C++ projects by their git repository, not by vcpkg's
/// package URLs. It answers a question it cannot match like one without
/// vulnerabilities, so an absent question must be reported as "not checked".
/// \param source An upstream source of a component.
/// \param page_token Empty, or the token of the previous answer.
/// \return The body of the request, as JSON; absent if the source does not
///         come from a git repository over HTTPS at a tag or commit.
[[nodiscard]] LIBWHENCE_EXPORT std::optional<std::string> osv_query(
    const Source& source, std::string_view page_token = {});

/// \brief Reads an answer of OSV.
/// \param answer The body of the response.
/// \return The advisories, in the order of the answer.
/// \throws std::runtime_error if it is not an answer to a question of
///         osv_query(), such as an error report.
[[nodiscard]] LIBWHENCE_EXPORT OsvAnswer
read_osv_answer(std::string_view answer);
}  // namespace whence
