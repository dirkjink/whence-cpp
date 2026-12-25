// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <whence/output.hpp>

#include <libwhence/libwhence.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <format>
#include <optional>
#include <ostream>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace whence_app {
namespace {
using whence::Component;
using whence::PortFile;

constexpr std::size_t column_count = 5;
using Row = std::array<std::string, column_count>;

std::string license_of(const Component& component) {
  return printable(component.license.value_or("see license text"));
}

std::string title_of(const Component& component) {
  return printable(component.name + " " + component.version);
}

void print_heading(std::ostream& out, const Component& component) {
  const std::string title =
      std::format("{} ({})", title_of(component), license_of(component));
  out << title << '\n' << std::string(title.size(), '=') << "\n\n";
}

void print_field(std::ostream& out, std::string_view label,
                 std::string_view value) {
  if (!value.empty()) {
    out << std::format("  {:<16}{}\n", label, printable(value));
  }
}

// Texts end with one line feed, whether or not the file does.
void print_text(std::ostream& out, std::string_view text) {
  const std::string shown = printable(text);
  out << shown << (shown.ends_with('\n') ? "" : "\n");
}
}  // namespace

std::string printable(std::string_view text) {
  std::string shown;
  shown.reserve(text.size());
  for (const char character : text) {
    const auto byte = static_cast<unsigned char>(character);
    if (character == '\r') {
      continue;
    }
    const bool control = byte < 0x20 || byte == 0x7F;
    const bool layout = character == '\n' || character == '\t';
    shown.push_back(control && !layout ? '?' : character);
  }
  return shown;
}

void print_list(std::ostream& out, std::span<const Component> components) {
  std::vector<Row> rows{{"NAME", "VERSION", "LICENSE", "PATCHES", "HOMEPAGE"}};
  for (const Component& component : components) {
    rows.push_back({printable(component.name), printable(component.version),
                    license_of(component),
                    std::to_string(std::ranges::count_if(component.port_files,
                                                         whence::is_patch)),
                    component.homepage.empty() ? "-" : component.homepage});
  }
  std::array<std::size_t, column_count> widths{};
  for (const Row& row : rows) {
    for (const auto& [cell, width] : std::views::zip(row, widths)) {
      width = std::max(width, cell.size());
    }
  }
  for (const Row& row : rows) {
    // The last column is not padded: no spaces at the end of a line.
    for (const auto& [cell, width] :
         std::views::zip(row, widths) | std::views::take(column_count - 1)) {
      out << std::format("{:<{}}  ", cell, width);
    }
    out << row.back() << '\n';
  }
}

void print_details(std::ostream& out, std::span<const Component> components) {
  std::string_view separator;
  for (const Component& component : components) {
    out << separator << title_of(component) << '\n';
    separator = "\n";
    print_field(out, "Description", component.description);
    print_field(out, "License", license_of(component));
    print_field(out, "License SHA-256", component.license_sha256);
    print_field(out, "Homepage", component.homepage);
    print_field(out, "Package URL", component.package_url);
    print_field(out, "Package ABI", component.package_abi);
    print_field(out, "Recipe", component.recipe_location);
    for (const whence::Source& source : component.sources) {
      print_field(out, "Source", source.name);
      print_field(out, "  Location", source.location);
      print_field(out, "  SHA-512", source.sha512);
    }
    for (const PortFile& file : component.port_files) {
      if (whence::is_patch(file)) {
        print_field(out, "Patch", file.name);
      }
    }
  }
}

void print_licenses(std::ostream& out, std::span<const Component> components) {
  std::string_view separator;
  for (const Component& component : components) {
    out << separator;
    separator = "\n";
    print_heading(out, component);
    print_text(out, component.license_text);
  }
}

void print_patches(std::ostream& out, std::span<const Component> components,
                   std::span<const std::filesystem::path> ports) {
  std::string_view separator;
  for (const Component& component : components) {
    out << separator << title_of(component) << '\n';
    separator = "\n";
    for (const PortFile& file : component.port_files) {
      out << std::format("  {}  {}\n", file.sha256, printable(file.name));
    }
    if (ports.empty()) {
      continue;
    }
    for (const PortFile& file : component.port_files) {
      const std::optional<std::string> content =
          whence::read_port_file(component, file, ports);
      if (!content) {
        throw std::runtime_error(std::format(
            "component {}: no directory given with --ports holds {} as it was "
            "built (SHA-256 {})",
            printable(component.name), printable(file.name), file.sha256));
      }
      out << std::format("\n--- {}/{} ---\n", printable(component.name),
                         printable(file.name));
      print_text(out, *content);
    }
  }
}
}  // namespace whence_app
