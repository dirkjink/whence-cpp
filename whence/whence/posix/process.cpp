// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/private/process.hpp>

#include <array>
#include <cerrno>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// POSIX wants the program itself to declare this; glibc does so as well.
// NOLINTNEXTLINE(readability-redundant-declaration)
extern "C" char** environ;

namespace whence_app::details {
namespace {
[[noreturn]] void fail(int error, const std::string& what) {
  throw std::system_error(error, std::generic_category(), what);
}

class FileDescriptor {
 public:
  explicit FileDescriptor(int descriptor) : descriptor_(descriptor) {}
  FileDescriptor(const FileDescriptor&) = delete;
  FileDescriptor& operator=(const FileDescriptor&) = delete;
  FileDescriptor(FileDescriptor&&) = delete;
  FileDescriptor& operator=(FileDescriptor&&) = delete;
  ~FileDescriptor() { close(); }

  void close() {
    if (descriptor_ >= 0) {
      ::close(descriptor_);
      descriptor_ = -1;
    }
  }
  [[nodiscard]] int get() const { return descriptor_; }

 private:
  int descriptor_;
};

// What the new process does with the pipe before the program starts.
class FileActions {
 public:
  FileActions() {
    if (const int error = posix_spawn_file_actions_init(&actions_)) {
      fail(error, "cannot prepare a process");
    }
  }
  FileActions(const FileActions&) = delete;
  FileActions& operator=(const FileActions&) = delete;
  FileActions(FileActions&&) = delete;
  FileActions& operator=(FileActions&&) = delete;
  ~FileActions() { posix_spawn_file_actions_destroy(&actions_); }

  void write_output_to(const FileDescriptor& read_end,
                       const FileDescriptor& write_end) {
    int error = posix_spawn_file_actions_adddup2(&actions_, write_end.get(),
                                                 STDOUT_FILENO);
    if (error == 0) {
      error = posix_spawn_file_actions_addclose(&actions_, read_end.get());
    }
    if (error == 0) {
      error = posix_spawn_file_actions_addclose(&actions_, write_end.get());
    }
    if (error != 0) {
      fail(error, "cannot prepare a process");
    }
  }
  [[nodiscard]] const posix_spawn_file_actions_t* get() const {
    return &actions_;
  }

 private:
  posix_spawn_file_actions_t actions_{};
};

std::string read_all(const FileDescriptor& source) {
  constexpr std::size_t buffer_size = 4096;
  std::array<char, buffer_size> buffer{};
  std::string content;
  while (true) {
    const ssize_t count = ::read(source.get(), buffer.data(), buffer.size());
    if (count > 0) {
      content.append(buffer.data(), static_cast<std::size_t>(count));
    } else if (count == 0) {
      return content;
    } else if (errno != EINTR) {
      fail(errno, "cannot read the output of a process");
    }
  }
}

int wait_for(pid_t process) {
  int status = 0;
  while (waitpid(process, &status, 0) < 0) {
    if (errno != EINTR) {
      fail(errno, "cannot wait for a process");
    }
  }
  // POSIX defines the macros in <sys/wait.h>; glibc does so in an internal
  // header, which clang-tidy does not relate to it.
  // NOLINTBEGIN(misc-include-cleaner)
  if (!WIFEXITED(status)) {
    throw std::runtime_error("a signal ended the process");
  }
  return WEXITSTATUS(status);
  // NOLINTEND(misc-include-cleaner)
}
}  // namespace

ProcessResult run_process(const std::string& program,
                          const std::vector<std::string>& arguments) {
  // posix_spawnp takes char*, but does not write to the texts.
  std::vector<std::string> texts{program};
  texts.insert(texts.end(), arguments.begin(), arguments.end());
  std::vector<char*> argv;
  argv.reserve(texts.size() + 1);
  for (std::string& text : texts) {
    argv.push_back(text.data());
  }
  argv.push_back(nullptr);

  std::array<int, 2> ends{};
  if (pipe(ends.data()) != 0) {
    fail(errno, "cannot create a pipe");
  }
  const FileDescriptor read_end(ends[0]);
  FileDescriptor write_end(ends[1]);
  FileActions actions;
  actions.write_output_to(read_end, write_end);

  pid_t process = 0;
  if (const int error = posix_spawnp(&process, program.c_str(), actions.get(),
                                     nullptr, argv.data(), environ)) {
    fail(error, "cannot run " + program);
  }
  // Our copy: as long as it is open, reading never comes to an end.
  write_end.close();
  std::string output;
  try {
    output = read_all(read_end);
  } catch (...) {
    wait_for(process);
    throw;
  }
  return {.exit_code = wait_for(process), .output = std::move(output)};
}
}  // namespace whence_app::details
