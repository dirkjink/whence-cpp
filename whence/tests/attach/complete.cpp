// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

// Not a test: whence-tests.attach
// The inventory with a source URL and with the recipes and patches.
#include <whence/attached.hpp>

int main() {
  const auto components = whence::attached::components();
  if (components.size() != 2 ||
      whence::attached::source_url() != "https://example.org/src/") {
    return 1;
  }
  const auto& patch = components[0].port_files[0];
  if (patch.name != "fix-crash.patch" ||
      !patch.content.starts_with("--- a/alpha.c\n") ||
      !patch.content.ends_with("+int alpha(void) { return 0; }\n")) {
    return 2;
  }
  return components[1].port_files[0].content == "beta\n" ? 0 : 3;
}
