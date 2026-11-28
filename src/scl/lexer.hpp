// src/scl/lexer.hpp
#pragma once

#include "../utils/file.hpp"

#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lexer {

enum class TokenType {
  Identifier,
  String,
  Char,
  Number,
  Separator,
  Operator,
  Invalid
};

inline const char *tokenTypeName(TokenType type) {
  switch (type) {
  case TokenType::Identifier:
    return "Identifier";
  case TokenType::String:
    return "String";
  case TokenType::Char:
    return "Char";
  case TokenType::Number:
    return "Number";
  case TokenType::Separator:
    return "Separator";
  case TokenType::Operator:
    return "Operator";
  case TokenType::Invalid:
    return "Invalid";
  }

  return "Unknown";
}

struct Token {
  TokenType ttype = TokenType::Invalid;

  // Exact source bytes belonging to the token.
  std::string lexeme;

  // 1-based source position.
  size_t line = 1;
  size_t column = 1;

  // Byte offsets into the original source.
  size_t start = 0;
  size_t end = 0;

  bool isError = false;
  std::string errMsg;

  bool valid() const { return !isError && ttype != TokenType::Invalid; }
};

enum class Encoding { UTF8, UTF16LE, UTF16BE, UTF32LE, UTF32BE };

struct Utf {
  size_t byte = 0;
  uint32_t cp = 0;
  bool valid = false;
};

inline uint16_t read16LE(const uint8_t *p) {
  return uint16_t(p[0]) | (uint16_t(p[1]) << 8);
}

inline uint16_t read16BE(const uint8_t *p) {
  return uint16_t(p[1]) | (uint16_t(p[0]) << 8);
}

inline uint32_t read32LE(const uint8_t *p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) |
         (uint32_t(p[3]) << 24);
}

inline uint32_t read32BE(const uint8_t *p) {
  return uint32_t(p[3]) | (uint32_t(p[2]) << 8) | (uint32_t(p[1]) << 16) |
         (uint32_t(p[0]) << 24);
}

inline Utf decodeUtf8(const uint8_t *b, size_t remaining) {
  if (remaining == 0)
    return {};

  const uint8_t b0 = b[0];

  if (b0 <= 0x7F)
    return {1, b0, true};

  if (b0 >= 0xC2 && b0 <= 0xDF) {
    if (remaining < 2)
      return {1, 0, false};

    const uint8_t b1 = b[1];

    if ((b1 & 0xC0) != 0x80)
      return {1, 0, false};

    uint32_t cp = ((uint32_t(b0) & 0x1F) << 6) | (uint32_t(b1) & 0x3F);

    return {2, cp, true};
  }

  if (b0 >= 0xE0 && b0 <= 0xEF) {
    if (remaining < 3)
      return {1, 0, false};

    const uint8_t b1 = b[1];
    const uint8_t b2 = b[2];

    if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80)
      return {1, 0, false};

    if (b0 == 0xE0 && b1 < 0xA0)
      return {1, 0, false};

    if (b0 == 0xED && b1 >= 0xA0)
      return {1, 0, false};

    uint32_t cp = ((uint32_t(b0) & 0x0F) << 12) | ((uint32_t(b1) & 0x3F) << 6) |
                  (uint32_t(b2) & 0x3F);

    return {3, cp, true};
  }

  if (b0 >= 0xF0 && b0 <= 0xF4) {
    if (remaining < 4)
      return {1, 0, false};

    const uint8_t b1 = b[1];
    const uint8_t b2 = b[2];
    const uint8_t b3 = b[3];

    if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80 || (b3 & 0xC0) != 0x80)
      return {1, 0, false};

    if (b0 == 0xF0 && b1 < 0x90)
      return {1, 0, false};

    if (b0 == 0xF4 && b1 > 0x8F)
      return {1, 0, false};

    uint32_t cp = ((uint32_t(b0) & 0x07) << 18) |
                  ((uint32_t(b1) & 0x3F) << 12) | ((uint32_t(b2) & 0x3F) << 6) |
                  (uint32_t(b3) & 0x3F);

    return {4, cp, true};
  }

  return {1, 0, false};
}

inline Utf decodeUtf16(uint16_t b0, uint16_t b1) {
  if (b0 < 0xD800 || b0 > 0xDFFF)
    return {2, uint32_t(b0), true};

  if (b0 >= 0xDC00)
    return {2, 0, false};

  if (b1 < 0xDC00 || b1 > 0xDFFF)
    return {2, 0, false};

  uint32_t cp =
      0x10000u + ((uint32_t(b0) - 0xD800u) << 10) + (uint32_t(b1) - 0xDC00u);

  return {4, cp, true};
}

inline Utf decodeUtf32(uint32_t cp) {
  if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
    return {4, 0, false};

  return {4, cp, true};
}

struct LexerState {
  size_t current = 0;
  size_t line = 1;
  size_t column = 1;
};

class Lexer {
public:
  std::string path;
  std::string src;

  Encoding encoding = Encoding::UTF8;
  LexerState lexState{};

  std::vector<Token> tokens;

  std::array<bool, 256> separatorLut{};
  std::array<bool, 256> operatorLut{};

  Lexer(std::string _path, LexerState _lexState = {},
        Encoding _encoding = Encoding::UTF8)
      : path(std::move(_path)), encoding(_encoding), lexState(_lexState) {

    if (lexState.line == 0)
      lexState.line = 1;

    if (lexState.column == 0)
      lexState.column = 1;

    FileSys::read_buff(path, src);

    // UTF-8 BOM.
    if (encoding == Encoding::UTF8 && src.size() >= 3 &&
        static_cast<unsigned char>(src[0]) == 0xEF &&
        static_cast<unsigned char>(src[1]) == 0xBB &&
        static_cast<unsigned char>(src[2]) == 0xBF) {
      lexState.current = 3;
    }
  }

  ~Lexer() = default;

  std::vector<Token> tokenize() {
    tokens.clear();

    while (isSafe()) {
      Utf utf = decodeNext();

      if (!utf.valid) {
        size_t start = lexState.current;
        size_t startColumn = lexState.column;

        size_t bytes = utf.byte ? utf.byte : 1;

        advanceRaw(bytes);

        tokens.push_back(
            makeErrorToken("invalid UTF encoding", start, startColumn));

        continue;
      }

      uint32_t cp = utf.cp;

      if (cp == ' ' || cp == '\t') {
        advance();
        continue;
      }

      if (cp == '\r' || cp == '\n') {
        newlineH();
        continue;
      }

      if (cp == '"') {
        stringH();
        continue;
      }

      if (cp == '\'') {
        charH();
        continue;
      }

      if (cp == 'r' &&
          decodeNextCodepoint(lexState.current + utf.byte) == '"') {
        rawStringH();
        continue;
      }

      if (isDecimalDigit(cp) ||
          (cp == '.' && isDecimalDigit(peekCodepoint(1)))) {
        numberH();
        continue;
      }

      if (isIdentifierStart(cp)) {
        identifierH();
        continue;
      }

      if (cp <= 0xFF) {
        unsigned char c = static_cast<unsigned char>(cp);

        if (operatorLut[c]) {
          operatorH();
          continue;
        }

        if (separatorLut[c]) {
          separatorH();
          continue;
        }
      }

      size_t start = lexState.current;
      size_t startColumn = lexState.column;

      advance();

      tokens.push_back(
          makeErrorToken("unexpected character", start, startColumn));
    }

    return tokens;
  }

private:
  static bool isDecimalDigit(uint32_t cp) { return cp >= '0' && cp <= '9'; }

  /*
   * Unicode identifier support.

   * This deliberately accepts Unicode code points rather than
   * feeding truncated UTF-8 bytes into <cctype>.
   *
   * This is a practical compiler lexer policy rather than a
   * complete Unicode XID implementation.
   */
  static bool isIdentifierStart(uint32_t cp) {
    if (cp == '_')
      return true;

    if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z'))
      return true;

    // Common Unicode letter ranges.
    if ((cp >= 0x00C0 && cp <= 0x02FF) || (cp >= 0x0370 && cp <= 0x052F) ||
        (cp >= 0x1E00 && cp <= 0x1FFF) || (cp >= 0x3040 && cp <= 0x30FF) ||
        (cp >= 0x3400 && cp <= 0x4DBF) || (cp >= 0x4E00 && cp <= 0x9FFF) ||
        (cp >= 0xAC00 && cp <= 0xD7AF)) {
      return true;
    }

    return false;
  }

  static bool isIdentifierContinue(uint32_t cp) {
    return isIdentifierStart(cp) || isDecimalDigit(cp);
  }

  uint32_t peekCodepoint(size_t offset = 0) const {
    size_t pos = lexState.current;

    for (size_t i = 0; i < offset; ++i) {
      if (pos >= src.size())
        return 0;

      Utf utf = decodeNextAt(pos);

      if (!utf.valid || utf.byte == 0)
        return 0;

      pos += utf.byte;
    }

    if (pos >= src.size())
      return 0;

    Utf utf = decodeNextAt(pos);

    return utf.valid ? utf.cp : 0;
  }

  Utf decodeNextAt(size_t pos) const {
    if (pos >= src.size())
      return {};

    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(src.data() + pos);

    switch (encoding) {

    case Encoding::UTF8:
      return decodeUtf8(bytes, src.size() - pos);

    case Encoding::UTF16LE: {
      if (pos + 1 >= src.size())
        return {1, 0, false};

      uint16_t b0 = read16LE(bytes);

      if (b0 < 0xD800 || b0 > 0xDFFF)
        return {2, uint32_t(b0), true};

      if (b0 >= 0xDC00)
        return {2, 0, false};

      if (pos + 3 >= src.size())
        return {2, 0, false};

      uint16_t b1 = read16LE(bytes + 2);

      return decodeUtf16(b0, b1);
    }

    case Encoding::UTF16BE: {
      if (pos + 1 >= src.size())
        return {1, 0, false};

      uint16_t b0 = read16BE(bytes);

      if (b0 < 0xD800 || b0 > 0xDFFF)
        return {2, uint32_t(b0), true};

      if (b0 >= 0xDC00)
        return {2, 0, false};

      if (pos + 3 >= src.size())
        return {2, 0, false};

      uint16_t b1 = read16BE(bytes + 2);

      return decodeUtf16(b0, b1);
    }

    case Encoding::UTF32LE:
      if (pos + 3 >= src.size())
        return {1, 0, false};

      return decodeUtf32(read32LE(bytes));

    case Encoding::UTF32BE:
      if (pos + 3 >= src.size())
        return {1, 0, false};

      return decodeUtf32(read32BE(bytes));
    }

    return {1, 0, false};
  }

  Utf decodeNext() const { return decodeNextAt(lexState.current); }

  uint32_t decodeNextCodepoint(size_t pos) const {
    Utf utf = decodeNextAt(pos);

    return utf.valid ? utf.cp : 0;
  }

  void advanceRaw(size_t count) {
    while (count-- && isSafe())
      ++lexState.current;
  }

  void advance() {
    if (!isSafe())
      return;

    Utf utf = decodeNext();

    if (!utf.valid || utf.byte == 0) {
      ++lexState.current;
      ++lexState.column;
      return;
    }

    lexState.current += utf.byte;
    ++lexState.column;
  }

  void advanceNewline() {
    if (!isSafe())
      return;

    Utf utf = decodeNext();

    if (!utf.valid) {
      ++lexState.current;
      ++lexState.line;
      lexState.column = 1;
      return;
    }

    size_t firstBytes = utf.byte;

    // CRLF.
    if (utf.cp == '\r') {
      size_t next = lexState.current + firstBytes;

      if (next < src.size()) {
        Utf nextUtf = decodeNextAt(next);

        if (nextUtf.valid && nextUtf.cp == '\n') {
          lexState.current += firstBytes + nextUtf.byte;

          ++lexState.line;
          lexState.column = 1;
          return;
        }
      }
    }

    lexState.current += firstBytes;
    ++lexState.line;
    lexState.column = 1;
  }

  bool isSafe() const { return lexState.current < src.size(); }

  Token makeToken(TokenType type, std::string lexeme, size_t start,
                  size_t startColumn) {

    Token token;

    token.ttype = type;
    token.lexeme = std::move(lexeme);
    token.line = lexState.line;
    token.column = startColumn;
    token.start = start;
    token.end = lexState.current;
    token.isError = false;
    token.errMsg.clear();

    return token;
  }

  Token makeErrorToken(std::string message, size_t start, size_t startColumn) {

    Token token;

    token.ttype = TokenType::Invalid;
    token.lexeme = src.substr(start, lexState.current - start);

    token.line = lexState.line;
    token.column = startColumn;
    token.start = start;
    token.end = lexState.current;

    token.isError = true;
    token.errMsg = std::move(message);

    return token;
  }

  void identifierH();
  void numberH();
  void separatorH();
  void operatorH();
  void newlineH();
  void stringH();
  void rawStringH();
  void multilineStringH();
  void charH();

public:
  void addSeparator(char c) {
    separatorLut[static_cast<unsigned char>(c)] = true;
  }

  void addOperator(char c) {
    operatorLut[static_cast<unsigned char>(c)] = true;
  }

  void addSeparators(std::string_view chars) {
    for (char c : chars)
      addSeparator(c);
  }

  void addOperators(std::string_view chars) {
    for (char c : chars)
      addOperator(c);
  }
};

} // namespace lexer

inline void lexer::Lexer::identifierH() {
  size_t start = lexState.current;
  size_t startColumn = lexState.column;

  while (isSafe()) {
    Utf utf = decodeNext();

    if (!utf.valid)
      break;

    if (!isIdentifierContinue(utf.cp))
      break;

    advance();
  }

  tokens.push_back(makeToken(TokenType::Identifier,
                             src.substr(start, lexState.current - start), start,
                             startColumn));
}

inline void lexer::Lexer::numberH() {
  size_t start = lexState.current;
  size_t startColumn = lexState.column;

  bool hasDot = false;
  bool hasExponent = false;

  while (isSafe()) {
    Utf utf = decodeNext();

    if (!utf.valid)
      break;

    uint32_t cp = utf.cp;

    if (isDecimalDigit(cp)) {
      advance();
      continue;
    }

    if (cp == '.' && !hasDot && !hasExponent) {
      hasDot = true;
      advance();
      continue;
    }

    if ((cp == 'e' || cp == 'E') && !hasExponent) {
      hasExponent = true;
      advance();

      if (isSafe()) {
        uint32_t next = peekCodepoint();

        if (next == '+' || next == '-')
          advance();
      }

      continue;
    }

    // Numeric suffixes such as:
    // 5u8
    // 5.0f
    if (isIdentifierStart(cp)) {
      advance();

      while (isSafe()) {
        Utf suffix = decodeNext();

        if (!suffix.valid || !isIdentifierContinue(suffix.cp))
          break;

        advance();
      }

      break;
    }

    break;
  }

  tokens.push_back(makeToken(TokenType::Number,
                             src.substr(start, lexState.current - start), start,
                             startColumn));
}

inline void lexer::Lexer::separatorH() {
  size_t start = lexState.current;
  size_t startColumn = lexState.column;

  advance();

  tokens.push_back(makeToken(TokenType::Separator,
                             src.substr(start, lexState.current - start), start,
                             startColumn));
}

inline void lexer::Lexer::operatorH() {
  size_t start = lexState.current;
  size_t startColumn = lexState.column;

  advance();

  tokens.push_back(makeToken(TokenType::Operator,
                             src.substr(start, lexState.current - start), start,
                             startColumn));
}

inline void lexer::Lexer::newlineH() {
  size_t start = lexState.current;
  size_t startColumn = lexState.column;

  advanceNewline();

  tokens.push_back(makeToken(TokenType::Separator,
                             src.substr(start, lexState.current - start), start,
                             startColumn));
}

inline void lexer::Lexer::stringH() {
  size_t start = lexState.current;
  size_t startColumn = lexState.column;

  advance();

  bool closed = false;

  while (isSafe()) {
    Utf utf = decodeNext();

    if (!utf.valid) {
      size_t badStart = lexState.current;

      advanceRaw(utf.byte ? utf.byte : 1);

      tokens.push_back(makeErrorToken("invalid UTF encoding inside string",
                                      badStart, lexState.column));

      return;
    }

    if (utf.cp == '"') {
      advance();
      closed = true;
      break;
    }

    if (utf.cp == '\\') {
      advance();

      if (isSafe())
        advance();

      continue;
    }

    if (utf.cp == '\n' || utf.cp == '\r') {
      break;
    }

    advance();
  }

  if (!closed) {
    tokens.push_back(
        makeErrorToken("unterminated string literal", start, startColumn));

    return;
  }

  tokens.push_back(makeToken(TokenType::String,
                             src.substr(start, lexState.current - start), start,
                             startColumn));
}

inline void lexer::Lexer::rawStringH() {
  size_t start = lexState.current;
  size_t startColumn = lexState.column;

  advance(); // r
  advance(); // "

  bool closed = false;

  while (isSafe()) {
    Utf utf = decodeNext();

    if (!utf.valid) {
      advanceRaw(utf.byte ? utf.byte : 1);

      tokens.push_back(makeErrorToken("invalid UTF encoding inside raw string",
                                      start, startColumn));

      return;
    }

    if (utf.cp == '"') {
      advance();
      closed = true;
      break;
    }

    advance();
  }

  if (!closed) {
    tokens.push_back(
        makeErrorToken("unterminated raw string literal", start, startColumn));

    return;
  }

  tokens.push_back(makeToken(TokenType::String,
                             src.substr(start, lexState.current - start), start,
                             startColumn));
}

inline void lexer::Lexer::multilineStringH() {
  size_t start = lexState.current;
  size_t startColumn = lexState.column;

  advance();
  advance();
  advance();

  while (isSafe()) {
    Utf utf = decodeNext();

    if (!utf.valid) {
      advanceRaw(utf.byte ? utf.byte : 1);

      tokens.push_back(makeErrorToken(
          "invalid UTF encoding inside multiline string", start, startColumn));

      return;
    }

    if (utf.cp == '"') {
      size_t p1 = lexState.current + utf.byte;

      if (p1 < src.size()) {
        Utf second = decodeNextAt(p1);

        if (second.valid && second.cp == '"') {
          size_t p2 = p1 + second.byte;

          if (p2 < src.size()) {
            Utf third = decodeNextAt(p2);

            if (third.valid && third.cp == '"') {
              advance();
              advance();
              advance();

              tokens.push_back(
                  makeToken(TokenType::String,
                            src.substr(start, lexState.current - start), start,
                            startColumn));

              return;
            }
          }
        }
      }
    }

    advance();
  }

  tokens.push_back(makeErrorToken("unterminated multiline string literal",
                                  start, startColumn));
}

inline void lexer::Lexer::charH() {
  size_t start = lexState.current;
  size_t startColumn = lexState.column;

  advance();

  if (!isSafe()) {
    tokens.push_back(
        makeErrorToken("unterminated character literal", start, startColumn));

    return;
  }

  Utf utf = decodeNext();

  if (!utf.valid) {
    advanceRaw(utf.byte ? utf.byte : 1);

    tokens.push_back(makeErrorToken("invalid UTF encoding in character literal",
                                    start, startColumn));

    return;
  }

  if (utf.cp == '\\') {
    advance();

    if (!isSafe()) {
      tokens.push_back(
          makeErrorToken("unterminated character escape", start, startColumn));

      return;
    }

    advance();
  } else {
    advance();
  }

  if (!isSafe() || decodeNextCodepoint(lexState.current) != '\'') {
    tokens.push_back(
        makeErrorToken("unterminated character literal", start, startColumn));

    return;
  }

  advance();

  tokens.push_back(makeToken(TokenType::Char,
                             src.substr(start, lexState.current - start), start,
                             startColumn));
}
