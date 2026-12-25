// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/private/process.hpp>

#include <cstddef>
#include <iostream>
#include <span>
#include <string>
#include <string_view>
#include <system_error>

int main(int argc, char** argv) {
  // What is tested: run_process() with a program's output, exit code and
  //   arguments, with more output than a pipe holds, and with a program
  //   that does not exist. The program it runs is this one, with arguments.
  // Success criteria: every argument arrives unchanged, quotes, backslashes,
  //   blanks and an empty one included; the exit code is the program's; one
  //   megabyte is read completely; the missing program throws
  //   std::system_error.
  // Why it matters: names of repositories go into the arguments, and none
  //   may split into two or run as a command; an answer cut short would hide
  //   advisories.
  const std::span arguments(argv, static_cast<std::size_t>(argc));
  if (arguments.size() > 1) {
    if (std::string_view(arguments[1]) == "large") {
      std::cout << std::string(1'000'000, 'x');
      return 0;
    }
    for (const char* argument : arguments.subspan(2)) {
      std::cout << '[' << argument << ']';
    }
    return 3;
  }

  using whence_app::details::run_process;
  // The test's own path has a directory, so PATH plays no part.
  const std::string self = arguments[0];
  const auto echo = run_process(
      self, {"echo", R"(a "b" %PATH% & exit 9)", R"(c:\d\)", R"(e\"f\\)", ""});
  if (echo.output != R"([a "b" %PATH% & exit 9][c:\d\][e\"f\\][])" ||
      echo.exit_code != 3) {
    std::cerr << echo.output << ' ' << echo.exit_code << '\n';
    return 1;
  }
  const auto large = run_process(self, {"large"});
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
