#pragma once

#include <string>
#include <vector>

namespace whence_app {
struct ProcessResult {
  int exit_code = 0;
  std::string output;
};

// Runs a program found through PATH and waits for it. Returns its exit code
// and its standard output; it shares standard input and standard error with
// us. No shell is involved, so an argument needs no quoting. Throws
// std::system_error if the program cannot be started, and std::runtime_error
// if a signal ended it.
ProcessResult run_process(const std::string& program,
                          const std::vector<std::string>& arguments);
}  // namespace whence_app
