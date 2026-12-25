// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libwhence/libwhence.hpp>

#include <functional>
#include <iosfwd>
#include <span>
#include <string>

namespace whence_app {
// Sends a question to OSV and returns the answer.
using AskOsv = std::function<std::string(const std::string& query)>;

// Asks with the program curl. Throws std::runtime_error if it cannot be run
// or gets no answer.
std::string ask_with_curl(const std::string& query);

// Prints the known vulnerabilities of every component, and which components
// could not be checked. Returns whether there are any. Asks before it prints,
// so that a failure leaves no partial report.
bool print_vulnerabilities(std::ostream& out,
                           std::span<const whence::Component> components,
                           const AskOsv& ask);
}  // namespace whence_app
