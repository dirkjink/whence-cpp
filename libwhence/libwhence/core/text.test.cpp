#include <libwhence/core/text.hpp>

int main() {
  // What is tested: whence::core::enclose() puts the text between prefix and
  //   suffix, also when the text or all three are empty.
  // Success criteria: enclose("[", "x", "]") is "[x]"; enclose("[", "", "]")
  //   is "[]"; enclose("", "", "") is empty.
  // Why it matters: greet() is built on it; an empty part must not add
  //   anything, or the greeting changes for an empty name.
  if (whence::core::enclose("[", "x", "]") != "[x]") {
    return 1;
  }
  if (whence::core::enclose("[", "", "]") != "[]") {
    return 2;
  }
  if (!whence::core::enclose("", "", "").empty()) {
    return 3;
  }
  return 0;
}
