// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/private/console.hpp>

namespace whence_app::details {
unsigned set_plain_output() { return 0; }

void restore_output(unsigned /*code_page*/) {}
}  // namespace whence_app::details
