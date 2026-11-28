// src/frontend/lexer.hpp
#pragma once

#include "../scl/scl.hpp"

class SirlLexer {
  scl::lexer::Lexer lex;

public:
  ~SirlLexer() = default;

  explicit SirlLexer(std::string path)
      : lex(std::move(path), {0, 1, 1}, scl::lexer::Encoding::UTF8) {

    lex.addSeparators(";:,(){}[]");
    lex.addOperators("+-*/=<>!&|^~%@#");
  }

  auto tokenize() { return lex.tokenize(); }
};

class SonLexer {
  scl::lexer::Lexer lex;

public:
  ~SonLexer() = default;

  explicit SonLexer(std::string path)
      : lex(std::move(path), {0, 1, 1}, scl::lexer::Encoding::UTF8) {

    lex.addSeparators("{}[]:,");
  }

  auto tokenize() { return lex.tokenize(); }
};
