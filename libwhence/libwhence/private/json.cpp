// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/private/json.hpp>

#include <cstddef>
#include <cstdint>
#include <format>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace whence::details {
namespace {
constexpr std::uint32_t first_high_surrogate = 0xD800;
constexpr std::uint32_t first_low_surrogate = 0xDC00;
constexpr std::uint32_t last_low_surrogate = 0xDFFF;

bool is_digit(char character) { return character >= '0' && character <= '9'; }

void append_utf8(std::string& out, std::uint32_t code_point) {
  const auto append = [&out](std::uint32_t byte) {
    out.push_back(static_cast<char>(byte));
  };
  const auto append_continuation = [&append, code_point](unsigned shift) {
    append(0x80U | ((code_point >> shift) & 0x3FU));
  };
  if (code_point < 0x80) {
    append(code_point);
  } else if (code_point < 0x800) {
    append(0xC0U | (code_point >> 6U));
    append_continuation(0);
  } else if (code_point < 0x10000) {
    append(0xE0U | (code_point >> 12U));
    append_continuation(6);
    append_continuation(0);
  } else {
    append(0xF0U | (code_point >> 18U));
    append_continuation(12);
    append_continuation(6);
    append_continuation(0);
  }
}

// Recursive descent; the recursion ends at json_max_depth.
// NOLINTBEGIN(misc-no-recursion)
class Parser {
 public:
  explicit Parser(std::string_view document) : document_(document) {}

  JsonValue parse() {
    JsonValue value = parse_value(0);
    skip_whitespace();
    if (position_ != document_.size()) {
      fail("unexpected text after the document");
    }
    return value;
  }

 private:
  [[noreturn]] void fail(std::string_view what) const {
    throw std::runtime_error(
        std::format("invalid JSON at byte {}: {}", position_, what));
  }

  // The next character; '\0', which no rule accepts, at the end.
  [[nodiscard]] char peek() const {
    return position_ < document_.size() ? document_[position_] : '\0';
  }

  bool accept(char expected) {
    if (peek() != expected || position_ == document_.size()) {
      return false;
    }
    ++position_;
    return true;
  }

  void expect(char expected) {
    if (!accept(expected)) {
      fail(std::format("expected '{}'", expected));
    }
  }

  bool accept_word(std::string_view word) {
    if (!document_.substr(position_).starts_with(word)) {
      return false;
    }
    position_ += word.size();
    return true;
  }

  void skip_whitespace() {
    while (peek() == ' ' || peek() == '\t' || peek() == '\n' ||
           peek() == '\r') {
      ++position_;
    }
  }

  JsonValue parse_value(std::size_t depth) {
    if (depth > json_max_depth) {
      fail("nested too deeply");
    }
    skip_whitespace();
    if (accept('{')) {
      return JsonValue(parse_object(depth));
    }
    if (accept('[')) {
      return JsonValue(parse_array(depth));
    }
    if (accept('"')) {
      return JsonValue(parse_string());
    }
    if (accept_word("true")) {
      return JsonValue(true);
    }
    if (accept_word("false")) {
      return JsonValue(false);
    }
    if (accept_word("null")) {
      return {};
    }
    return JsonValue(parse_number());
  }

  JsonValue::Object parse_object(std::size_t depth) {
    JsonValue::Object members;
    skip_whitespace();
    if (accept('}')) {
      return members;
    }
    while (true) {
      skip_whitespace();
      expect('"');
      std::string name = parse_string();
      skip_whitespace();
      expect(':');
      JsonValue value = parse_value(depth + 1);
      members.push_back(
          JsonMember{.name = std::move(name), .value = std::move(value)});
      skip_whitespace();
      if (accept('}')) {
        return members;
      }
      expect(',');
    }
  }

  JsonValue::Array parse_array(std::size_t depth) {
    JsonValue::Array elements;
    skip_whitespace();
    if (accept(']')) {
      return elements;
    }
    while (true) {
      elements.push_back(parse_value(depth + 1));
      skip_whitespace();
      if (accept(']')) {
        return elements;
      }
      expect(',');
    }
  }

  void parse_digits() {
    if (!is_digit(peek())) {
      fail("expected a value");
    }
    while (is_digit(peek())) {
      ++position_;
    }
  }

  JsonValue::Number parse_number() {
    const std::size_t begin = position_;
    accept('-');
    if (!accept('0')) {
      parse_digits();
    }
    if (accept('.')) {
      parse_digits();
    }
    if (accept('e') || accept('E')) {
      if (!accept('+')) {
        accept('-');
      }
      parse_digits();
    }
    return {std::string(document_.substr(begin, position_ - begin))};
  }

  // The rest of a string whose opening quote has been read.
  std::string parse_string() {
    std::string text;
    while (!accept('"')) {
      if (position_ == document_.size()) {
        fail("unterminated string");
      }
      if (static_cast<unsigned char>(peek()) < 0x20) {
        fail("control character in a string");
      }
      if (accept('\\')) {
        parse_escape(text);
      } else {
        text.push_back(document_[position_++]);
      }
    }
    return text;
  }

  void parse_escape(std::string& text) {
    constexpr std::string_view escapes = "\"\\/bfnrt";
    constexpr std::string_view characters = "\"\\/\b\f\n\r\t";
    if (accept('u')) {
      append_utf8(text, parse_code_point());
      return;
    }
    const std::size_t index = escapes.find(peek());
    if (index == std::string_view::npos) {
      fail("unknown escape sequence");
    }
    ++position_;
    text.push_back(characters[index]);
  }

  std::uint32_t parse_code_point() {
    const std::uint32_t unit = parse_code_unit();
    if (unit < first_high_surrogate || unit > last_low_surrogate) {
      return unit;
    }
    if (unit >= first_low_surrogate || !accept_word("\\u")) {
      fail("unpaired surrogate");
    }
    const std::uint32_t low = parse_code_unit();
    if (low < first_low_surrogate || low > last_low_surrogate) {
      fail("unpaired surrogate");
    }
    return 0x10000 + ((unit - first_high_surrogate) << 10U) +
           (low - first_low_surrogate);
  }

  std::uint32_t parse_code_unit() {
    constexpr std::string_view digits = "0123456789abcdefABCDEF";
    std::uint32_t unit = 0;
    for (int i = 0; i < 4; ++i) {
      const std::size_t digit = digits.find(peek());
      if (digit == std::string_view::npos) {
        fail("expected four hexadecimal digits");
      }
      ++position_;
      // The upper-case digits follow the sixteen lower-case ones.
      unit = unit * 16 +
             static_cast<std::uint32_t>(digit < 16 ? digit : digit - 6);
    }
    return unit;
  }

  std::string_view document_;
  std::size_t position_ = 0;
};

void write_text(std::string& out, std::string_view text) {
  out.push_back('"');
  for (const char character : text) {
    switch (character) {
      case '"':
        out += "\\\"";
        break;
      case '\\':
        out += "\\\\";
        break;
      case '\n':
        out += "\\n";
        break;
      case '\r':
        out += "\\r";
        break;
      case '\t':
        out += "\\t";
        break;
      default:
        if (static_cast<unsigned char>(character) < 0x20) {
          std::format_to(std::back_inserter(out), "\\u{:04x}",
                         static_cast<unsigned>(character));
        } else {
          out.push_back(character);
        }
    }
  }
  out.push_back('"');
}

// The parser's limit on the depth bounds this recursion too: deeper values
// are only built by our own reports.
class Writer {
 public:
  explicit Writer(std::string& out) : out_(&out) {}

  // get_if instead of std::visit: clang-tidy reports the recursion through
  // std::visit in the standard library, where it cannot be suppressed.
  void write(const JsonValue& value) {
    const JsonValue::Data& data = value.data();
    if (const auto* boolean = std::get_if<bool>(&data)) {
      *out_ += *boolean ? "true" : "false";
    } else if (const auto* number = std::get_if<JsonValue::Number>(&data)) {
      *out_ += number->spelling;
    } else if (const auto* text = std::get_if<std::string>(&data)) {
      write_text(*out_, *text);
    } else if (const auto* elements = std::get_if<JsonValue::Array>(&data)) {
      write_list('[', ']', *elements,
                 [this](const JsonValue& element) { write(element); });
    } else if (const auto* members = std::get_if<JsonValue::Object>(&data)) {
      write_list('{', '}', *members, [this](const JsonMember& member) {
        write_text(*out_, member.name);
        *out_ += ": ";
        write(member.value);
      });
    } else {
      *out_ += "null";
    }
  }

 private:
  void write_list(char open, char close, const auto& items,
                  const auto& write_item) {
    out_->push_back(open);
    if (!items.empty()) {
      ++depth_;
      std::string_view separator;
      for (const auto& item : items) {
        *out_ += separator;
        start_line();
        write_item(item);
        separator = ",";
      }
      --depth_;
      start_line();
    }
    out_->push_back(close);
  }

  void start_line() {
    out_->push_back('\n');
    out_->append(depth_ * 2, ' ');
  }

  std::string* out_;
  std::size_t depth_ = 0;
};
// NOLINTEND(misc-no-recursion)
}  // namespace

JsonValue::JsonValue(Data data) : data_(std::move(data)) {}

const JsonValue::Data& JsonValue::data() const { return data_; }

const JsonValue* JsonValue::find(std::string_view name) const {
  if (const auto* members = std::get_if<Object>(&data_)) {
    for (const JsonMember& member : *members) {
      if (member.name == name) {
        return &member.value;
      }
    }
  }
  return nullptr;
}

std::string_view JsonValue::text() const {
  const auto* text = std::get_if<std::string>(&data_);
  return text != nullptr ? std::string_view(*text) : std::string_view();
}

const JsonValue::Array& JsonValue::elements() const {
  static const Array none;
  const auto* elements = std::get_if<Array>(&data_);
  return elements != nullptr ? *elements : none;
}

JsonValue json_text(std::string_view text) {
  return JsonValue(std::string(text));
}

JsonValue json_object(JsonValue::Object members) {
  return JsonValue(std::move(members));
}

JsonValue json_array(JsonValue::Array elements) {
  return JsonValue(std::move(elements));
}

JsonValue parse_json(std::string_view document) {
  return Parser(document).parse();
}

std::string write_json(const JsonValue& value) {
  std::string out;
  Writer(out).write(value);
  out.push_back('\n');
  return out;
}
}  // namespace whence::details
