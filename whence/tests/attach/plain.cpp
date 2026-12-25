// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

// Not a test: whence-tests.attach
// The inventory without any option, in a program that checks it.
#include <whence/attached.hpp>

int main() {
  const auto components = whence::attached::components();
  if (components.size() != 2 || components[0].name != "alpha" ||
      components[1].name != "beta") {
    return 1;
  }
  const auto& alpha = components[0];
  if (alpha.version != "1.2.0#1" || alpha.license != "MIT" ||
      alpha.homepage != "https://example.org/alpha" || !alpha.patched ||
      alpha.license_text !=
          "Copyright (c) Alpha authors\n\nPermission is hereby granted.\n") {
    return 2;
  }
  if (alpha.sources.size() != 1 || alpha.sources[0].name != "example/alpha" ||
      alpha.port_files.size() != 2 || !alpha.port_files[0].patch ||
      !alpha.port_files[0].content.empty()) {
    return 3;
  }
  // beta declares no license, has no homepage, no source and no patch.
  const auto& beta = components[1];
  if (!beta.license.empty() || beta.license_text != "Beta terms\n" ||
      !beta.homepage.empty() || beta.patched || !beta.sources.empty()) {
    return 4;
  }
  if (!whence::attached::fingerprint().starts_with("whence-v1:") ||
      !whence::attached::source_url().empty()) {
    return 5;
  }
  return 0;
}
