// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <vector>

// What differs between the platforms: posix/ and windows/ define it (PLAT-3).
namespace whence_app::details {
struct ProcessResult {
  int exit_code = 0;
  std::string output;
};

// Runs a program found through PATH, and only there, and waits for it.
// Returns its exit code and its standard output; it shares standard input and
// standard error with us. No shell is involved, so an argument needs no
// quoting. Throws std::system_error if the program cannot be started, and
// std::runtime_error if it did not end by itself.
ProcessResult run_process(const std::string& program,
                          const std::vector<std::string>& arguments);
}  // namespace whence_app::details
