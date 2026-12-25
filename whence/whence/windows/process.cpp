// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/private/process.hpp>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <windows.h>

namespace whence_app::details {
namespace {
[[noreturn]] void fail(DWORD error, const std::string& what) {
  throw std::system_error(static_cast<int>(error), std::system_category(),
                          what);
}

class Handle {
 public:
  explicit Handle(HANDLE handle) : handle_(handle) {}
  Handle(const Handle&) = delete;
  Handle& operator=(const Handle&) = delete;
  Handle(Handle&&) = delete;
  Handle& operator=(Handle&&) = delete;
  ~Handle() { close(); }

  void close() {
    if (handle_ != nullptr) {
      CloseHandle(handle_);
      handle_ = nullptr;
    }
  }
  [[nodiscard]] HANDLE get() const { return handle_; }

 private:
  HANDLE handle_;
};

// The file of a program in the directories of PATH. CreateProcess would look
// in the current directory first, and run what somebody put there.
std::string find_program(const std::string& program) {
  const char* const path = std::getenv("PATH");
  std::string found(MAX_PATH, '\0');
  while (true) {
    const DWORD size =
        SearchPathA(path != nullptr ? path : "", program.c_str(), ".exe",
                    static_cast<DWORD>(found.size()), found.data(), nullptr);
    if (size == 0) {
      fail(GetLastError(), "cannot run " + program);
    }
    if (size < found.size()) {
      found.resize(size);
      return found;
    }
    // Too small: size is the room it needs.
    found.resize(size);
  }
}

// Windows passes one line, which the program splits again. This is the form
// that the C runtime reads back as the same argument: backslashes count only
// in front of a quote.
std::string quoted(std::string_view argument) {
  std::string line = "\"";
  std::size_t backslashes = 0;
  for (const char character : argument) {
    if (character == '\\') {
      ++backslashes;
      continue;
    }
    if (character == '"') {
      line.append(2 * backslashes + 1, '\\');
    } else {
      line.append(backslashes, '\\');
    }
    backslashes = 0;
    line.push_back(character);
  }
  line.append(2 * backslashes, '\\');
  line.push_back('"');
  return line;
}

std::string read_all(const Handle& source) {
  constexpr std::size_t buffer_size = 4096;
  std::array<char, buffer_size> buffer{};
  std::string content;
  while (true) {
    DWORD count = 0;
    if (ReadFile(source.get(), buffer.data(), static_cast<DWORD>(buffer.size()),
                 &count, nullptr) == 0) {
      const DWORD error = GetLastError();
      // The other end is closed: that is how the output of a process ends.
      if (error == ERROR_BROKEN_PIPE) {
        return content;
      }
      fail(error, "cannot read the output of a process");
    }
    content.append(buffer.data(), count);
  }
}

int wait_for(const Handle& process) {
  DWORD exit_code = 0;
  if (WaitForSingleObject(process.get(), INFINITE) != WAIT_OBJECT_0 ||
      GetExitCodeProcess(process.get(), &exit_code) == 0) {
    fail(GetLastError(), "cannot wait for a process");
  }
  return static_cast<int>(exit_code);
}
}  // namespace

ProcessResult run_process(const std::string& program,
                          const std::vector<std::string>& arguments) {
  const std::string file = find_program(program);
  std::string line = quoted(program);
  for (const std::string& argument : arguments) {
    line += ' ';
    line += quoted(argument);
  }

  SECURITY_ATTRIBUTES inheritable{};
  inheritable.nLength = sizeof(inheritable);
  inheritable.bInheritHandle = TRUE;
  HANDLE read_handle = nullptr;
  HANDLE write_handle = nullptr;
  if (CreatePipe(&read_handle, &write_handle, &inheritable, 0) == 0) {
    fail(GetLastError(), "cannot create a pipe");
  }
  const Handle read_end(read_handle);
  Handle write_end(write_handle);
  if (SetHandleInformation(read_end.get(), HANDLE_FLAG_INHERIT, 0) == 0) {
    fail(GetLastError(), "cannot prepare a process");
  }

  STARTUPINFOA startup{};
  startup.cb = sizeof(startup);
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  startup.hStdOutput = write_end.get();
  startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
  PROCESS_INFORMATION information{};
  if (CreateProcessA(file.c_str(), line.data(), nullptr, nullptr, TRUE, 0,
                     nullptr, nullptr, &startup, &information) == 0) {
    fail(GetLastError(), "cannot run " + program);
  }
  const Handle process(information.hProcess);
  const Handle thread(information.hThread);
  // Our copy: as long as it is open, reading never comes to an end.
  write_end.close();
  std::string output = read_all(read_end);
  return {.exit_code = wait_for(process), .output = std::move(output)};
}
}  // namespace whence_app::details
