// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/private/console.hpp>

#include <cstdio>

#include <fcntl.h>
#include <io.h>
#include <windows.h>

namespace whence_app::details {
unsigned set_plain_output() {
  _setmode(_fileno(stdout), _O_BINARY);
  // Only for a console, whose code page outlives the program; a file or a
  // pipe takes the bytes anyway.
  DWORD mode = 0;
  if (GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode) == 0) {
    return 0;
  }
  const UINT code_page = GetConsoleOutputCP();
  SetConsoleOutputCP(CP_UTF8);
  return code_page;
}

void restore_output(unsigned code_page) {
  if (code_page != 0) {
    SetConsoleOutputCP(code_page);
  }
}
}  // namespace whence_app::details
