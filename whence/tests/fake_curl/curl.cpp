// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

// Not a test: whence-tests.vulnerabilities,
// whence-tests.vulnerabilities-offline Stands in for the program curl: checks
// how whence calls it and prints an answer of OSV.
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <span>
#include <string>

int main(int argc, char** argv) {
  if (std::getenv("FAKE_CURL_FAILS") != nullptr) {
    std::cerr << "curl: (6) Could not resolve host: api.osv.dev\n";
    return 6;
  }
  std::string line;
  const std::span arguments(argv, static_cast<std::size_t>(argc));
  for (const char* argument : arguments.subspan(1)) {
    line += argument;
    line += '\n';
  }
  if (!line.ends_with("\nhttps://api.osv.dev/v1/query\n")) {
    std::cerr << "fake curl: unexpected URL in:\n" << line;
    return 3;
  }
  if (line.find("\"https://github.com/example/alpha.git\"") ==
          std::string::npos ||
      line.find("\"v1.2.0\"") == std::string::npos) {
    std::cerr << "fake curl: unexpected query in:\n" << line;
    return 3;
  }
  std::cout << R"({"vulns": [{"id": "CVE-2026-0001",
  "details": "alpha crashes on empty input.\nDetails follow.",
  "aliases": ["GHSA-aaaa-bbbb-cccc"],
  "severity": [{"type": "CVSS_V3",
                "score": "CVSS:3.1/AV:N/AC:L/PR:N/UI:N/S:U/C:N/I:N/A:H"}]}]}
)";
  return 0;
}
