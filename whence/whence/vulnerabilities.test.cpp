// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/vulnerabilities.hpp>

#include <libwhence/libwhence.hpp>

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

int main() {
  // What is tested: print_vulnerabilities() with a patched component whose
  //   advisories come on two pages, one without findings, one that cannot be
  //   checked, and with a failing and an endless answer.
  // Success criteria: exactly the expected report, a disputed advisory marked
  //   and one component in the singular; both pages are in it; the
  //   component without git source counts as not checked; a failure throws
  //   and prints nothing; the endless answer ends.
  // Why it matters: "not checked" shown as "nothing known", or a second page
  //   that is not asked for, would hide a vulnerability.
  //
  // Given
  whence::Component alpha;
  alpha.name = "alpha";
  alpha.version = "1.0";
  alpha.sources = {
      {.name = "a", .location = "git+https://e/a@v1", .sha512 = ""}};
  alpha.port_files = {{.name = "fix.patch", .sha256 = "00"}};
  whence::Component beta;
  beta.name = "beta";
  beta.version = "2.0";
  beta.sources = {
      {.name = "b", .location = "git+https://e/b@v2", .sha512 = ""}};
  whence::Component gamma;
  gamma.name = "gamma";
  gamma.version = "3.0";
  gamma.sources = {
      {.name = "g.tar.gz", .location = "https://e/g", .sha512 = ""}};
  const std::vector components{alpha, beta, gamma};
  const auto ask = [](const std::string& query) -> std::string {
    if (query.contains("second")) {
      return R"({"vulns": [{"id": "CVE-2", "aliases": ["GHSA-2"],
                           "database_specific": {"isDisputed": true}}]})";
    }
    if (query.contains("e/a.git")) {
      return R"({"vulns": [{"id": "CVE-1", "summary": "Overflow",
                            "severity": [{"score": "CVSS:3.1/AV:N"}]}],
                 "next_page_token": "second"})";
    }
    return "{}";
  };

  // When
  std::ostringstream out;
  const bool found = whence_app::print_vulnerabilities(out, components, ask);

  // Then
  if (!found ||
      out.str() !=
          "alpha 1.0\n"
          "  CVE-1\n"
          "    Overflow\n"
          "    CVSS:3.1/AV:N\n"
          "    https://osv.dev/vulnerability/CVE-1\n"
          "  CVE-2, GHSA-2 (disputed)\n"
          "    https://osv.dev/vulnerability/CVE-2\n"
          "  note: vcpkg patches this component; a patch may already fix an "
          "advisory\n"
          "\n"
          "beta 2.0\n"
          "  no known vulnerabilities in git+https://e/b@v2\n"
          "\n"
          "gamma 3.0\n"
          "  not checked: g.tar.gz has no git repository and version\n"
          "\n"
          "3 components: 1 with known vulnerabilities, 1 not or only partly "
          "checked\n") {
    return 1;
  }
  std::ostringstream none;
  if (whence_app::print_vulnerabilities(none, std::vector{beta}, ask) ||
      !none.str().contains("\n1 component: 0 with known")) {
    return 2;
  }
  const auto fails = [&components](const whence_app::AskOsv& answer) {
    std::ostringstream report;
    try {
      whence_app::print_vulnerabilities(report, components, answer);
    } catch (const std::runtime_error&) {
      return report.str().empty();
    }
    return false;
  };
  if (!fails([](const std::string& /*query*/) -> std::string {
        throw std::runtime_error("offline");
      }) ||
      !fails([](const std::string& /*query*/) -> std::string {
        return R"({"next_page_token": "again"})";
      })) {
    return 3;
  }
  return 0;
}
