// src/frontend/parser_impl.hpp
#pragma once

#include "parser.hpp"

namespace {

static std::string escapeTokenText(const std::string &text) {

  std::string out;

  for (unsigned char c : text) {
    switch (c) {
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
      if (c >= 0x20 && c <= 0x7E)
        out += static_cast<char>(c);
      else
        out += "\\x";

      break;
    }
  }

  return out;
}

static std::string tokenDescription(const scl::lexer::Token &token) {

  std::string result;

  result += scl::lexer::tokenTypeName(token.ttype);
  result += "(\"";
  result += escapeTokenText(token.lexeme);
  result += "\")";

  return result;
}

} // namespace

std::vector<parser::Node *> SirlParser::parse() {
  if (!ast.empty())
    return ast;

  current = 0;

  while (!isAtEnd()) {

    const size_t before = current;
    const lexer::Token &tok = peekRef();

    /*
     * Lexer error.
     */
    if (tok.isError) {
      Log::write(LogType::General,
                 "error: lexer token at " + std::to_string(tok.line) + ":" +
                     std::to_string(tok.column) + ": " + tok.errMsg + " [" +
                     tokenDescription(tok) + "]");

      advance();
      continue;
    }

    /*
     * Empty statement.
     */
    if (isSemiColon()) {
      advance();
      continue;
    }

    /*
     * Import.
     */
    if (isImport()) {
      SirlExpr *expr = nullptr;

      parseImport(expr);

      if (expr)
        ast.push_back(static_cast<parser::Node *>(expr));

      goto progress_check;
    }

    /*
     * class
     */
    if (check("class")) {
      SirlStmt *stmt = nullptr;

      parseClass(stmt);

      if (stmt)
        ast.push_back(static_cast<parser::Node *>(stmt));

      goto progress_check;
    }

    /*
     * struct
     */
    if (check("struct")) {
      SirlStmt *stmt = nullptr;

      parseStruct(stmt);

      if (stmt)
        ast.push_back(static_cast<parser::Node *>(stmt));

      goto progress_check;
    }

    /*
     * enum
     */
    if (check("enum")) {
      SirlStmt *stmt = nullptr;

      parseEnum(stmt);

      if (stmt)
        ast.push_back(static_cast<parser::Node *>(stmt));

      goto progress_check;
    }

    /*
     * Function.
     */
    if (isFunctionDecl()) {
      SirlStmt *stmt = nullptr;

      parseFunction(stmt);

      if (stmt)
        ast.push_back(static_cast<parser::Node *>(stmt));

      goto progress_check;
    }

    /*
     * Conditional.
     */
    if (isCondtionType()) {
      SirlStmt *stmt = nullptr;

      parseCondition(stmt);

      if (stmt)
        ast.push_back(static_cast<parser::Node *>(stmt));

      goto progress_check;
    }

    /*
     * Variable declaration.
     */
    if (isVariableDeclHint()) {
      SirlExpr *expr = nullptr;

      parseVariable(expr);

      if (expr)
        ast.push_back(static_cast<parser::Node *>(expr));

      goto progress_check;
    }

    /*
     * Assignment.
     */
    if (isIdentifier() && isEqaul(1)) {
      SirlExpr *expr = nullptr;

      parseAssign(expr);

      if (expr)
        ast.push_back(static_cast<parser::Node *>(expr));

      goto progress_check;
    }

    /*
     * Template.
     */
    if (check("template")) {
      SirlExpr *expr = nullptr;

      parseTemplate(expr);

      if (expr)
        ast.push_back(static_cast<parser::Node *>(expr));

      goto progress_check;
    }

    /*
     * Block.
     */
    if (isBlockBrace()) {
      SirlStmt *stmt = nullptr;

      parseBlock(stmt);

      if (stmt)
        ast.push_back(static_cast<parser::Node *>(stmt));

      goto progress_check;
    }

    /*
     * Expression.
     */
    if (isLiteral() || isIdentifier() || isOpenBrace() || isOpenListSep()) {

      SirlExpr *expr = nullptr;

      parseBinary(expr);

      if (expr)
        ast.push_back(static_cast<parser::Node *>(expr));

      if (isSemiColon())
        advance();

      goto progress_check;
    }

    /*
     * Unknown token.
     */
    Log::write(LogType::General,
               "error: unexpected token at " + std::to_string(tok.line) + ":" +
                   std::to_string(tok.column) + ": " + tokenDescription(tok));

    advance();

  progress_check:

    /*
     * Every successful parser routine MUST make
     * progress.
     *
     * This catches parser functions that return
     * without consuming anything.
     */
    if (current == before) {

      const lexer::Token &stuck = peekRef();

      Log::write(LogType::General, "error: parser made no progress at " +
                                       std::to_string(stuck.line) + ":" +
                                       std::to_string(stuck.column) + ": " +
                                       tokenDescription(stuck));

      advance();
    }
  }

  return ast;
}
