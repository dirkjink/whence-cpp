// Black-box test: uses only the public API, exactly as a consumer would.
#include <libwhence/core/text.hpp>
#include <libwhence/libwhence.hpp>
#include <libwhence/version.hpp>

#include <string>

int main() {
  // What is tested: the public API as a consumer sees it: greet(), enclose(),
  //   platform() and the generated version header, linked as whence::whence.
  // Success criteria: each call returns its documented result, and
  //   LIBWHENCE_VERSION_STR is "major.minor.patch" of the three version
  //   macros.
  // Why it matters: it runs against the build tree and, in CI, against the
  //   installation, so it catches what the package forgets to install or
  //   export.
  if (whence::greet("CMake") != "Hello, <CMake>!") {
    return 1;
  }
  if (std::to_string(LIBWHENCE_VERSION_MAJOR) + "." +
          std::to_string(LIBWHENCE_VERSION_MINOR) + "." +
          std::to_string(LIBWHENCE_VERSION_PATCH) !=
      LIBWHENCE_VERSION_STR) {
    return 2;
  }
  if (whence::core::enclose("(", "x", ")") != "(x)") {
    return 3;
  }
  if (whence::platform().empty()) {
    return 4;
  }
  return 0;
}
