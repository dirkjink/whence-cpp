// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/private/json.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
bool rejects(std::string_view document) {
  try {
    static_cast<void>(whence::details::parse_json(document));
  } catch (const std::runtime_error&) {
    return true;
  }
  return false;
}
}  // namespace

int main() {
  // What is tested: parse_json() on valid and on malformed documents, and
  //   write_json() on what was parsed.
  // Success criteria: members, elements and escapes (surrogate pairs
  //   included) have the values RFC 8259 gives them; every malformed document
  //   and one nested too deeply throws std::runtime_error; writing and
  //   parsing again gives the same text.
  // Why it matters: every fact about a component comes through this parser;
  //   a document accepted by mistake would give a wrong license or origin.
  using whence::details::json_max_depth;
  using whence::details::JsonValue;
  using whence::details::parse_json;
  using whence::details::write_json;

  const JsonValue value = parse_json(
      R"( {"a": ["x", -1.5e+3, true, false, null, []], "b": {"c": "\"\\\/\n\u00e9\ud83d\ude00"}} )");
  const JsonValue* list = value.find("a");
  if (list == nullptr || list->elements().size() != 6 ||
      list->elements().front().text() != "x") {
    return 1;
  }
  const JsonValue* inner = value.find("b");
  if (inner == nullptr || inner->find("c") == nullptr ||
      inner->find("c")->text() != "\"\\/\n\xC3\xA9\xF0\x9F\x98\x80") {
    return 2;
  }
  // Expected absence is no error.
  if (value.find("missing") != nullptr || !value.text().empty() ||
      !value.elements().empty() || list->find("a") != nullptr) {
    return 3;
  }

  constexpr std::array<std::string_view, 21> malformed{"",
                                                       "{",
                                                       "[1,]",
                                                       R"({"a"})",
                                                       R"({"a":1,})",
                                                       "[1] 2",
                                                       "01",
                                                       "1.",
                                                       "-",
                                                       "1e",
                                                       "nope",
                                                       R"("a)",
                                                       "\"\n\"",
                                                       R"("\x")",
                                                       R"("\u12g4")",
                                                       R"("\ud83d")",
                                                       R"("\ud83dA")",
                                                       R"("\ud83d\u0041")",
                                                       R"("\ude00")",
                                                       "'a'",
                                                       "{a: 1}"};
  for (const std::string_view document : malformed) {
    if (!rejects(document)) {
      return 4;
    }
  }

  const auto nested = [](std::size_t depth) {
    return std::string(depth, '[') + std::string(depth, ']');
  };
  if (rejects(nested(json_max_depth)) || !rejects(nested(100'000))) {
    return 5;
  }

  const std::string written = write_json(value);
  if (write_json(parse_json(written)) != written ||
      !written.contains(R"("c": "\"\\/\n)")) {
    return 6;
  }
  return 0;
}
