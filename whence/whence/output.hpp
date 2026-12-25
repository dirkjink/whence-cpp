// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libwhence/libwhence.hpp>

#include <filesystem>
#include <iosfwd>
#include <span>
#include <string>
#include <string_view>

namespace whence_app {
// The text without what a terminal would obey: control characters other than
// a line feed or a tab become '?', carriage returns are dropped. The texts
// come from the packages, not from us.
std::string printable(std::string_view text);

void print_list(std::ostream& out,
                std::span<const whence::Component> components);
void print_details(std::ostream& out,
                   std::span<const whence::Component> components);
void print_licenses(std::ostream& out,
                    std::span<const whence::Component> components);

// Prints the content of the files too if there are port directories. Throws
// std::runtime_error if none of them holds a file as it was built.
void print_patches(std::ostream& out,
                   std::span<const whence::Component> components,
                   std::span<const std::filesystem::path> ports);
}  // namespace whence_app
