#pragma once

#include <algorithm>
#include <array>
#include <string_view>

class Types {};

class GlobalTypes : public Types {
public:
  // Everything here is globally known/reserved by SIRL.
  static constexpr std::array<const char *, 31> types = {
      "u8",     "u16",    "u32",   "u64",   "u128",
      "i8",     "i16",    "i32",   "i64",   "i128",

      "f32",    "f64",    "f128",  "bool",  "char",

      "if",     "else",    "else if", "match",
      "enum",   "struct",  "class",   "template",

      "break",  "continue",
      "true",   "false",

      "void",
      "const",  "static", "inline"
  };

  [[nodiscard("Must use value")]]
  static constexpr bool isType(std::string_view type) {
    return std::find(types.begin(), types.end(), type) != types.end();
  }

  // ------------------------------------------------------------
  // Actual builtin data types.
  // These may begin an ordinary variable declaration.
  // ------------------------------------------------------------
  [[nodiscard]]
  static constexpr bool isBuiltinType(std::string_view type) {
    return
        type == "u8"   ||
        type == "u16"  ||
        type == "u32"  ||
        type == "u64"  ||
        type == "u128" ||
        type == "i8"   ||
        type == "i16"  ||
        type == "i32"  ||
        type == "i64"  ||
        type == "i128" ||
        type == "f32"  ||
        type == "f64"  ||
        type == "f128" ||
        type == "bool" ||
        type == "char" ||
        type == "void";
  }

  // ------------------------------------------------------------
  // Declaration keywords.
  // ------------------------------------------------------------
  [[nodiscard]]
  static constexpr bool isDeclarationKeyword(std::string_view type) {
    return type == "struct" ||
           type == "class" ||
           type == "enum" ||
           type == "template";
  }

  // ------------------------------------------------------------
  // Control-flow keywords.
  // ------------------------------------------------------------
  [[nodiscard]]
  static constexpr bool isControlKeyword(std::string_view type) {
    return type == "if" ||
           type == "else" ||
           type == "else if" ||
           type == "match" ||
           type == "break" ||
           type == "continue";
  }

  // ------------------------------------------------------------
  // Language literals.
  // ------------------------------------------------------------
  [[nodiscard]]
  static constexpr bool isLiteralKeyword(std::string_view type) {
    return type == "true" ||
           type == "false";
  }

  // ------------------------------------------------------------
  // Declaration modifiers.
  // ------------------------------------------------------------
  [[nodiscard]]
  static constexpr bool isModifier(std::string_view type) {
    return type == "const" ||
           type == "static" ||
           type == "inline";
  }
};
