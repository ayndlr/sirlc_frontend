// src/frontend/parser_pred.hpp
#pragma once
#include "parser.hpp"

#include <cstring>

void *SirlParser::allocStr() {
  const size_t size = peek().lexeme.size();

  char *dst = static_cast<char *>(arena.alloc(size + 1));

  std::memcpy(dst, peek().lexeme.data(), size);
  dst[size] = '\0';

  return dst;
}

bool SirlParser::isColon(size_t offset) { return check(":", offset); }

bool SirlParser::isDoubleColon(size_t offset) {
  return isColon(offset) && isColon(offset + 1);
}

bool SirlParser::isDoubleColonAccess(size_t offset) {
  return isDoubleColon(offset) && isIdentifier(offset + 2);
}

bool SirlParser::isHyphen(size_t offset) { return check("-", offset); }

bool SirlParser::isPtrDot(size_t offset) {
  return isHyphen(offset) && isGreater(offset + 1);
}

bool SirlParser::isPrtDotAccess(size_t offset) {
  return isPtrDot(offset) && isIdentifier(offset + 2);
}

bool SirlParser::isDot(size_t offset) { return check(".", offset); }

bool SirlParser::isDotAccess(size_t offset) {
  return isDot(offset) && isIdentifier(offset + 1);
}

bool SirlParser::isSemiColon(size_t offset) { return check(";", offset); }

bool SirlParser::isComma(size_t offset) { return check(",", offset); }

bool SirlParser::isOpenBrace(size_t offset) { return check("(", offset); }

bool SirlParser::isCloseBrace(size_t offset) { return check(")", offset); }

bool SirlParser::isOpenBracket(size_t offset) { return check("[", offset); }

bool SirlParser::isCloseBracket(size_t offset) { return check("]", offset); }

bool SirlParser::isOpenCurlyBrace(size_t offset) { return check("{", offset); }

bool SirlParser::isCloseCurlyBrace(size_t offset) { return check("}", offset); }

bool SirlParser::isAmpersand(size_t offset) { return check("&", offset); }

bool SirlParser::isPipe(size_t offset) { return check("|", offset); }

bool SirlParser::isPlus(size_t offset) { return check("+", offset); }

bool SirlParser::isStar(size_t offset) { return check("*", offset); }

bool SirlParser::isSlash(size_t offset) { return check("/", offset); }

bool SirlParser::isPercent(size_t offset) { return check("%", offset); }

bool SirlParser::isTilde(size_t offset) { return check("~", offset); }

bool SirlParser::isCaret(size_t offset) { return check("^", offset); }

bool SirlParser::isEqaul(size_t offset) { return check("=", offset); }

bool SirlParser::isEqualID(size_t offset) {
  return isEqaul(offset) && isIdentifier(offset + 1);
}

bool SirlParser::isOR(size_t offset) {
  return isPipe(offset) && isPipe(offset + 1);
}

bool SirlParser::isAND(size_t offset) {
  return isAmpersand(offset) && isAmpersand(offset + 1);
}

bool SirlParser::isGreater(size_t offset) { return check(">", offset); }

bool SirlParser::isLess(size_t offset) { return check("<", offset); }

bool SirlParser::isFatArrow(size_t offset) {
  return isEqaul(offset) && isGreater(offset + 1);
}

bool SirlParser::isNotEqual(size_t offset) {
  return check("!", offset) && isEqaul(offset + 1);
}

bool SirlParser::isLessEqual(size_t offset) {
  return isLess(offset) && isEqaul(offset + 1);
}

bool SirlParser::isGreaterEqual(size_t offset) {
  return isGreater(offset) && isEqaul(offset + 1);
}

bool SirlParser::isCondtionType(size_t offset) {
  return isIf(offset) || isElse(offset) || isElseIf(offset) ||
         isMatch(offset) || isLoop(offset) || isFor(offset) || isWhile(offset);
}

bool SirlParser::isAndLiteral(size_t offset) {
  return isElemLiteral(offset) && isAND(offset + 1) &&
         isElemLiteral(offset + 2);
}

bool SirlParser::isOrLiteral(size_t offset) {
  return isElemLiteral(offset) && isOR(offset + 1) && isElemLiteral(offset + 2);
}

bool SirlParser::isGreaterLit(size_t offset) {
  return isElemLiteral(offset) && isGreater(offset + 1) &&
         isElemLiteral(offset + 2);
}

bool SirlParser::isLessLit(size_t offset) {
  return isElemLiteral(offset) && isLess(offset + 1) &&
         isElemLiteral(offset + 2);
}

bool SirlParser::isConditionLiteral(size_t offset) {
  return isAndLiteral(offset) || isOrLiteral(offset) || isGreaterLit(offset) ||
         isLessLit(offset);
}

bool SirlParser::isIf(size_t offset) { return check("if", offset); }

bool SirlParser::isElse(size_t offset) { return check("else", offset); }

bool SirlParser::isElseIf(size_t offset) {
  return isElse(offset) && isIf(offset + 1);
}

bool SirlParser::isMatch(size_t offset) { return check("match", offset); }

bool SirlParser::isLoop(size_t offset) { return check("loop", offset); }

bool SirlParser::isFor(size_t offset) { return check("for", offset); }

bool SirlParser::isWhile(size_t offset) { return check("while", offset); }

bool SirlParser::isEmptyBraces(size_t offset) {
  return isOpenBrace(offset) && isCloseBrace(offset + 1);
}

bool SirlParser::isFunctionDecl(size_t offset) {
  size_t i = offset;

  if (check("void", i))
    ++i;
  else {
    while (isTypeHint(i))
      ++i;
  }

  if (!isIdentifier(i))
    return false;

  ++i;

  return isOpenBrace(i);
}

bool SirlParser::isFunction(size_t offset) { return isFunctionDecl(offset); }

bool SirlParser::isFunctionArgList(size_t offset) {
  if (!isOpenBrace(offset))
    return false;

  if (isCloseBrace(offset + 1))
    return true;

  size_t i = offset + 1;

  while (!isAtEnd() && !isCloseBrace(i)) {

    if (isTypeHint(i)) {
      ++i;

      if (!isIdentifier(i))
        return false;

      ++i;
    } else if (isIdentifier(i)) {
      ++i;
    } else {
      return false;
    }

    if (isComma(i)) {
      ++i;
      continue;
    }

    break;
  }

  return isCloseBrace(i);
}

bool SirlParser::isIdentifier(size_t offset) {
  return check(lexer::TokenType::Identifier, offset);
}

bool SirlParser::isString(size_t offset) {
  return check(lexer::TokenType::String, offset);
}

bool SirlParser::isChar(size_t offset) {
  return check(lexer::TokenType::Char, offset);
}

bool SirlParser::isNumber(size_t offset) {
  return check(lexer::TokenType::Number, offset);
}

bool SirlParser::isLiteral(size_t offset) {
  return isString(offset) || isNumber(offset) || isChar(offset) ||
         check("true", offset) || check("false", offset);
}

bool SirlParser::isElemLiteral(size_t offset) {
  return isLiteral(offset) || isIdentifier(offset);
}

bool SirlParser::isImport(size_t offset) { return check("use", offset); }

bool SirlParser::isOpenListSep(size_t offset) { return isOpenBracket(offset); }

bool SirlParser::isCloseListSep(size_t offset) {
  return isCloseBracket(offset);
}

bool SirlParser::isListListeral(size_t offset) {
  if (!isOpenListSep(offset))
    return false;

  return isCloseListSep(offset + 1) || isElemLiteral(offset + 1) ||
         isOpenListSep(offset + 1);
}

bool SirlParser::isOpenListAndLit(size_t offset) {
  return isOpenListSep(offset) &&
         (isElemLiteral(offset + 1) || isOpenListSep(offset + 1));
}

bool SirlParser::isOpenBraceAndLit(size_t offset) {
  return isOpenBrace(offset) &&
         (isElemLiteral(offset + 1) || isOpenBrace(offset + 1));
}

bool SirlParser::isLitAndComma(size_t offset) {
  return isElemLiteral(offset) && isComma(offset + 1);
}

bool SirlParser::isBlockBrace(size_t offset) {
  return isOpenCurlyBrace(offset);
}

bool SirlParser::isTypeHint(size_t offset) {
  return isIdentifier(offset) && type::isType(peek(offset).lexeme);
}

bool SirlParser::isVariableDeclHint(size_t offset) {
  size_t i = offset;

  if (!isTypeHint(i))
    return false;

  while (isTypeHint(i))
    ++i;

  return isIdentifier(i);
}

bool SirlParser::isAssignDeclHint(size_t offset) {
  size_t i = offset;

  if (!isTypeHint(i))
    return false;

  while (isTypeHint(i))
    ++i;

  if (!isIdentifier(i))
    return false;

  return isEqaul(i + 1);
}