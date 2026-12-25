// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace whence::details {
struct JsonMember;

// Values contain values: constructing and copying them recurses.
// NOLINTBEGIN(misc-no-recursion)

// A JSON value (RFC 8259). Numbers keep their spelling: nothing here
// computes with them, and a conversion could change them.
class JsonValue {
 public:
  struct Null {};
  struct Number {
    std::string spelling;
  };
  using Array = std::vector<JsonValue>;
  using Object = std::vector<JsonMember>;
  using Data = std::variant<Null, bool, Number, std::string, Array, Object>;

  JsonValue() = default;
  explicit JsonValue(Data data);

  [[nodiscard]] const Data& data() const;

  // The member called name; nullptr if there is none or this is no object.
  [[nodiscard]] const JsonValue* find(std::string_view name) const;
  // The string; empty if this is none.
  [[nodiscard]] std::string_view text() const;
  // The elements; empty if this is no array.
  [[nodiscard]] const Array& elements() const;

 private:
  Data data_;
};

struct JsonMember {
  std::string name;
  JsonValue value;
};
// NOLINTEND(misc-no-recursion)

// Shorthands for building documents.
JsonValue json_text(std::string_view text);
JsonValue json_object(JsonValue::Object members);
JsonValue json_array(JsonValue::Array elements);

// Arrays and objects nested deeper than this are rejected, so that a hostile
// document cannot exhaust the stack.
inline constexpr std::size_t json_max_depth = 64;

// Parses a complete document. Throws std::runtime_error, with the offset, if
// it is not valid JSON.
JsonValue parse_json(std::string_view document);

// Writes a document with an indentation of two spaces and a final newline.
std::string write_json(const JsonValue& value);
}  // namespace whence::details
