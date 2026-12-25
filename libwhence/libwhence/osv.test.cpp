// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/osv.hpp>

#include <libwhence/libwhence.hpp>
#include <libwhence/private/json.hpp>

#include <array>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
whence::Source at(std::string_view location) {
  return {.name = "x", .location = std::string(location), .sha512 = ""};
}

// Compares as JSON, so that the layout of the text does not matter.
bool equal(const std::string& query, std::string_view expected) {
  using whence::details::parse_json;
  using whence::details::write_json;
  return write_json(parse_json(query)) == write_json(parse_json(expected));
}

bool rejects(std::string_view answer) {
  try {
    static_cast<void>(whence::read_osv_answer(answer));
  } catch (const std::runtime_error&) {
    return true;
  }
  return false;
}
}  // namespace

int main() {
  // What is tested: osv_query() for a tag, a commit, a further page and
  //   sources OSV cannot match; read_osv_answer() for advisories, for no
  //   finding and for what is no answer.
  // Success criteria: the queries are those of OSV's documentation; a source
  //   without git repository or version gives none; id, aliases, severity
  //   and summary are read, the summary from the details if there is none;
  //   disputed advisories are marked, withdrawn ones left out; an error
  //   report throws.
  // Why it matters: OSV answers a wrong question with "nothing found", and
  //   an error taken for an answer would do the same: both would call a
  //   vulnerable component safe.
  using whence::osv_query;
  const auto tag = osv_query(at("git+https://github.com/madler/zlib@v1.2.12"));
  if (!tag ||
      !equal(*tag, R"({"package": {"name": "https://github.com/madler/zlib.git",
                       "ecosystem": "GIT"}, "version": "v1.2.12"})")) {
    return 1;
  }
  constexpr std::string_view commit =
      "6879efc2c1596d11a6a6ad296f80063b558d5e0f";
  const auto by_commit =
      osv_query(at("git+https://e.org/a.git@" + std::string(commit)), "next");
  if (!by_commit || !equal(*by_commit, R"({"commit": ")" + std::string(commit) +
                                           R"(", "page_token": "next"})")) {
    return 2;
  }
  constexpr std::array<std::string_view, 6> unmatched{
      "",
      "NOASSERTION",
      "https://zlib.net/zlib-1.2.12.tar.gz",
      "git+ssh://git@e.org/a@v1",
      "git+https://e.org/a",
      "git+https://e.org/a@"};
  for (const std::string_view location : unmatched) {
    if (osv_query(at(location))) {
      return 3;
    }
  }

  const whence::OsvAnswer answer = whence::read_osv_answer(
      R"({"vulns": [
            {"id": "CVE-1", "details": "First line\nSecond line",
             "severity": [{"type": "CVSS_V3", "score": "CVSS:3.1/AV:N"}]},
            {"id": "OSV-2", "aliases": ["CVE-2"], "summary": "Short",
             "details": "Long"},
            {"id": "CVE-3", "withdrawn": "2026-01-01T00:00:00Z"}],
          "next_page_token": "more"})");
  if (answer.next_page_token != "more" || answer.advisories.size() != 2 ||
      answer.advisories[0].id != "CVE-1" ||
      answer.advisories[0].summary != "First line" ||
      answer.advisories[0].severity != "CVSS:3.1/AV:N" ||
      answer.advisories[1].summary != "Short" ||
      answer.advisories[1].aliases.size() != 1 ||
      answer.advisories[1].aliases[0] != "CVE-2") {
    return 4;
  }
  // A long text is cut between characters: every one here takes two bytes.
  std::string umlauts;
  for (int i = 0; i < 200; ++i) {
    umlauts += "\xC3\xA4";
  }
  const std::string cut =
      whence::read_osv_answer(R"({"vulns": [{"id": "X", "summary": ")" +
                              umlauts + "\"}]}")
          .advisories[0]
          .summary;
  if (cut.size() > 160 || !cut.ends_with("\xC3\xA4...")) {
    return 5;
  }

  // From OSV's answer for zlib v1.2.12 of 2026-12-24, shortened.
  const auto zlib = whence::read_osv_answer(R"({"vulns": [
      {"id": "CVE-2023-45853",
       "details": "MiniZip in zlib through 1.3 has an integer overflow",
       "aliases": ["GHSA-mq29-j5xf-cjwr", "PYSEC-2026-501"],
       "database_specific": {}},
      {"id": "CVE-2026-22184",
       "summary": "zlib \u003c= 1.3.1.2 untgz Global Buffer Overflow",
       "database_specific": {"cna_assigner": "VulnCheck",
                             "isDisputed": true}},
      {"id": "X", "database_specific": {"isDisputed": "true"}}]})")
                        .advisories;
  if (zlib.size() != 3 || zlib[0].disputed || zlib[0].aliases.size() != 2 ||
      !zlib[1].disputed ||
      zlib[1].summary != "zlib <= 1.3.1.2 untgz Global Buffer Overflow" ||
      zlib[2].disputed) {
    return 8;
  }

  if (!whence::read_osv_answer("{}").advisories.empty() ||
      whence::read_osv_answer(R"({"next_page_token": "t"})").next_page_token !=
          "t") {
    return 6;
  }
  if (!rejects("") || !rejects("[]") || !rejects("<html>") ||
      !rejects(R"({"code": 3, "message": "Invalid query."})") ||
      !rejects(R"({"vulns": {}})") || !rejects(R"({"vulns": [{}]})")) {
    return 7;
  }
  return 0;
}
