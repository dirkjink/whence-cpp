// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/output.hpp>

#include <libwhence/libwhence.hpp>

#include <sstream>
#include <string>
#include <vector>

int main() {
  // What is tested: print_list(), print_licenses() and printable() with a
  //   component that declares no license and no homepage, next to one that
  //   does, and with texts that hold terminal control sequences.
  // Success criteria: the columns line up, no line ends with a space, the
  //   missing license points to the license text; no escape character or
  //   carriage return reaches the output, line feeds and tabs do.
  // Why it matters: an undeclared license must not look like none, and a
  //   package must not be able to rewrite what the terminal shows.
  //
  // Given
  whence::Component plain{.name = "alpha", .version = "1.0"};
  plain.license_text = "Terms\r\n\x1B[2Jhidden";
  whence::Component full{.name = "b", .version = "2.10.0", .license = "MIT"};
  full.homepage = "https://example.org/";
  full.port_files = {{.name = "fix.patch", .sha256 = "00"},
                     {.name = "portfile.cmake", .sha256 = "11"}};

  // When
  std::ostringstream list;
  whence_app::print_list(list, std::vector{plain, full});
  std::ostringstream licenses;
  whence_app::print_licenses(licenses, std::vector{plain});

  // Then
  if (list.str() !=
      "NAME   VERSION  LICENSE           PATCHES  HOMEPAGE\n"
      "alpha  1.0      see license text  0        -\n"
      "b      2.10.0   MIT               1        https://example.org/\n") {
    return 1;
  }
  if (licenses.str() !=
      "alpha 1.0 (see license text)\n"
      "============================\n"
      "\n"
      "Terms\n?[2Jhidden\n") {
    return 2;
  }
  if (whence_app::printable("a\tb\n\x7F\xC3\xA9") != "a\tb\n?\xC3\xA9") {
    return 3;
  }
  return 0;
}
