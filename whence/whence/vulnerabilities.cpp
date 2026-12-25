// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/vulnerabilities.hpp>

#include <whence/output.hpp>
#include <whence/private/process.hpp>

#include <libwhence/libwhence.hpp>
#include <libwhence/osv.hpp>

#include <algorithm>
#include <cstddef>
#include <format>
#include <iterator>
#include <optional>
#include <ostream>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace whence_app {
namespace {
using whence::Advisory;
using whence::Component;
using whence::Source;

struct Finding {
  const Source* source;
  // Absent: OSV cannot be asked about this source.
  std::optional<std::vector<Advisory>> advisories;
};

// All pages. The limit ends a server's endless sequence of further pages.
std::optional<std::vector<Advisory>> find_advisories(const Source& source,
                                                     const AskOsv& ask) {
  constexpr int max_pages = 100;
  std::vector<Advisory> advisories;
  std::string page_token;
  for (int page = 0; page < max_pages; ++page) {
    const std::optional<std::string> query =
        whence::osv_query(source, page_token);
    if (!query) {
      return std::nullopt;
    }
    whence::OsvAnswer answer = whence::read_osv_answer(ask(*query));
    std::ranges::move(answer.advisories, std::back_inserter(advisories));
    if (answer.next_page_token.empty()) {
      return advisories;
    }
    page_token = answer.next_page_token;
  }
  throw std::runtime_error("OSV keeps returning further pages");
}

void print_advisory(std::ostream& out, const Advisory& advisory) {
  out << "  " << printable(advisory.id);
  for (const std::string& alias : advisory.aliases) {
    out << ", " << printable(alias);
  }
  out << (advisory.disputed ? " (disputed)" : "") << '\n';
  if (!advisory.summary.empty()) {
    out << "    " << printable(advisory.summary) << '\n';
  }
  if (!advisory.severity.empty()) {
    out << "    " << printable(advisory.severity) << '\n';
  }
  out << "    https://osv.dev/vulnerability/" << printable(advisory.id) << '\n';
}

void print_finding(std::ostream& out, const Finding& finding) {
  if (!finding.advisories) {
    out << std::format("  not checked: {} has no git repository and version\n",
                       printable(finding.source->name));
    return;
  }
  if (finding.advisories->empty()) {
    out << std::format("  no known vulnerabilities in {}\n",
                       printable(finding.source->location));
    return;
  }
  for (const Advisory& advisory : *finding.advisories) {
    print_advisory(out, advisory);
  }
}
}  // namespace

std::string ask_with_curl(const std::string& query) {
  // --disable is not given: ~/.curlrc may name the proxy.
  const details::ProcessResult result = details::run_process(
      "curl",
      {"--silent", "--show-error", "--fail", "--proto", "=https", "--max-time",
       "60", "--retry", "2", "--header", "Content-Type: application/json",
       "--data-raw", query, std::string(whence::osv_query_url)});
  if (result.exit_code != 0) {
    throw std::runtime_error(std::format(
        "no answer from OSV: curl ended with exit code {}", result.exit_code));
  }
  return result.output;
}

bool print_vulnerabilities(std::ostream& out,
                           std::span<const Component> components,
                           const AskOsv& ask) {
  std::vector<std::vector<Finding>> all;
  for (const Component& component : components) {
    std::vector<Finding>& findings = all.emplace_back();
    for (const Source& source : component.sources) {
      findings.push_back(
          {.source = &source, .advisories = find_advisories(source, ask)});
    }
  }

  std::size_t affected = 0;
  std::size_t unchecked = 0;
  for (std::size_t i = 0; i < components.size(); ++i) {
    const Component& component = components[i];
    const std::vector<Finding>& findings = all[i];
    out << printable(component.name) << ' ' << printable(component.version)
        << '\n';
    if (findings.empty()) {
      out << "  not checked: vcpkg recorded no source\n";
    }
    for (const Finding& finding : findings) {
      print_finding(out, finding);
    }
    const bool vulnerable =
        std::ranges::any_of(findings, [](const Finding& finding) {
          return finding.advisories && !finding.advisories->empty();
        });
    if (vulnerable &&
        std::ranges::any_of(component.port_files, whence::is_patch)) {
      out << "  note: vcpkg patches this component; a patch may already fix "
             "an advisory\n";
    }
    affected += vulnerable ? 1 : 0;
    // One source that cannot be checked leaves the component open.
    unchecked +=
        findings.empty() || std::ranges::any_of(findings,
                                                [](const Finding& finding) {
                                                  return !finding.advisories;
                                                })
            ? 1
            : 0;
    out << '\n';
  }
  out << std::format(
      "{} {}: {} with known vulnerabilities, {} not or only partly "
      "checked\n",
      components.size(), components.size() == 1 ? "component" : "components",
      affected, unchecked);
  return affected > 0;
}
}  // namespace whence_app
