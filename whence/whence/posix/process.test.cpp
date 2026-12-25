// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/private/process.hpp>

#include <string>
#include <system_error>

int main() {
  // What is tested: run_process() with a program's output, exit code and
  //   arguments, with more output than a pipe holds, and with a program
  //   that does not exist.
  // Success criteria: the argument arrives unchanged, quotes, dollar sign and
  //   semicolon included; the exit code is the program's; one megabyte is
  //   read completely; the missing program throws std::system_error.
  // Why it matters: names of repositories go into the arguments, and none
  //   may run as a command; an answer cut short would hide advisories.
  using whence_app::details::run_process;
  const std::string text = R"(a "b" '$HOME'; exit 9)";
  // "$1" is the text; the shell here is the program under observation.
  const auto echo =
      run_process("sh", {"-c", R"(printf %s "$1"; exit 3)", "sh", text});
  if (echo.output != text || echo.exit_code != 3) {
    return 1;
  }
  const auto large = run_process("head", {"-c", "1000000", "/dev/zero"});
  if (large.exit_code != 0 || large.output.size() != 1'000'000) {
    return 2;
  }
  try {
    static_cast<void>(run_process("whence-no-such-program", {}));
    return 3;
  } catch (const std::system_error&) {
    return 0;
  }
}
