// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

namespace whence_app::details {
// What differs between the platforms: posix/ and windows/ define it (PLAT-3).
//
// Makes standard output take the bytes as they are: UTF-8, with line feeds as
// line ends. Windows would write carriage returns too and show the bytes in
// the code page of the console; on POSIX there is nothing to do. Returns the
// code page to go back to, 0 for none.
unsigned set_plain_output();
void restore_output(unsigned code_page);

// Standard output is plain while an object exists.
class PlainOutput {
 public:
  PlainOutput() : code_page_(set_plain_output()) {}
  PlainOutput(const PlainOutput&) = delete;
  PlainOutput& operator=(const PlainOutput&) = delete;
  PlainOutput(PlainOutput&&) = delete;
  PlainOutput& operator=(PlainOutput&&) = delete;
  ~PlainOutput() { restore_output(code_page_); }

 private:
  unsigned code_page_;
};
}  // namespace whence_app::details
