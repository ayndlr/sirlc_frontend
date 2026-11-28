// src/frontend/parser_expr.hpp
#include "parser.hpp"
#pragma once
#include <cstring>
#include <vector>

void SirlParser::parseImport(SirlExpr *&imp) {
  imp = arena.alloc<SirlExpr>();

  imp->kind = SirlExprKind::Import;

  imp->data.import.alias = nullptr;
  imp->data.import.val = nullptr;

  advance(1);

  if (!isIdentifier())
    return;

  imp->data.import.alias = static_cast<char *>(allocStr());

  imp->data.import.val = arena.alloc<SirlExpr>();

  imp->data.import.val->kind = SirlExprKind::Identifier;

  imp->data.import.val->data.identifier.op = OPName::EMPTY;

  imp->data.import.val->data.identifier.name = static_cast<char *>(allocStr());

  advance(1);
}

void SirlParser::parseTypes(char **&ids, size_t &count) {
  ids = nullptr;
  count = 0;

  std::vector<char *> temp;
  temp.reserve(4);

  while (!isAtEnd() && isTypeHint()) {
    temp.push_back(static_cast<char *>(allocStr()));

    advance(1);
    ++count;
  }

  if (count == 0)
    return;

  ids = static_cast<char **>(arena.alloc(count * sizeof(char *)));

  std::memcpy(ids, temp.data(), count * sizeof(char *));
}

void SirlParser::parseVariable(SirlExpr *&var) {
  var = arena.alloc<SirlExpr>();

  var->kind = SirlExprKind::Variable;

  var->data.variable.types = nullptr;
  var->data.variable.typeCount = 0;
  var->data.variable.val = nullptr;

  parseTypes(var->data.variable.types, var->data.variable.typeCount);

  if (!isIdentifier())
    return;

  char *name = static_cast<char *>(allocStr());

  advance(1);

  while (isStar())
    advance(1);

  if (!isEqaul()) {
    if (isSemiColon())
      advance(1);

    return;
  }

  SirlExpr *assign = arena.alloc<SirlExpr>();

  assign->kind = SirlExprKind::Assign;

  assign->data.assign.name = name;
  assign->data.assign.val = nullptr;

  advance(1);

  parseBinary(assign->data.assign.val);

  var->data.variable.val = assign;

  if (isSemiColon())
    advance(1);
}

void SirlParser::parseAssign(SirlExpr *&expr) {
  expr = nullptr;

  if (!isIdentifier())
    return;

  if (!isEqaul(1))
    return;

  expr = arena.alloc<SirlExpr>();

  expr->kind = SirlExprKind::Assign;

  expr->data.assign.name = static_cast<char *>(allocStr());

  expr->data.assign.val = nullptr;

  advance(1);
  advance(1);

  parseBinary(expr->data.assign.val);
}

void SirlParser::parseIdentifier(SirlExpr *&id) {
  id = nullptr;

  if (!isIdentifier())
    return;

  id = arena.alloc<SirlExpr>();

  id->kind = SirlExprKind::Identifier;

  id->data.identifier.op = OPName::EMPTY;

  id->data.identifier.name = static_cast<char *>(allocStr());

  advance(1);
}

void SirlParser::parseLiteral(SirlExpr *&value) {
  value = nullptr;

  if (!isLiteral())
    return;

  value = arena.alloc<SirlExpr>();

  value->kind = SirlExprKind::Literal;

  value->data.literal.val = static_cast<char *>(allocStr());

  advance(1);
}

void SirlParser::parseListLiteral(SirlExpr *&list) {
  list = nullptr;

  if (!isOpenListSep())
    return;

  list = arena.alloc<SirlExpr>();

  list->kind = SirlExprKind::ListLiteral;

  list->data.list.elem = nullptr;
  list->data.list.elemCount = 0;

  advance(1);

  std::vector<SirlExpr *> elems;
  elems.reserve(4);

  while (!isAtEnd() && !isCloseListSep()) {

    SirlExpr *elem = nullptr;

    parseBinary(elem);

    if (elem)
      elems.push_back(elem);

    if (isComma()) {
      advance(1);
      continue;
    }

    if (!isCloseListSep())
      break;
  }

  if (isCloseListSep())
    advance(1);

  list->data.list.elemCount = elems.size();

  if (elems.empty())
    return;

  list->data.list.elem =
      static_cast<SirlExpr **>(arena.alloc(elems.size() * sizeof(SirlExpr *)));

  std::memcpy(list->data.list.elem, elems.data(),
              elems.size() * sizeof(SirlExpr *));
}

void SirlParser::parseTemplate(SirlExpr *&templt) {
  templt = arena.alloc<SirlExpr>();

  templt->kind = SirlExprKind::Template;

  templt->data.templt.packs = nullptr;
  templt->data.templt.packCount = 0;
  templt->data.templt.target = nullptr;

  advance(1);

  std::vector<char *> packs;
  packs.reserve(4);

  while (!isAtEnd() && isIdentifier()) {

    packs.push_back(static_cast<char *>(allocStr()));

    advance(1);
  }

  templt->data.templt.packCount = packs.size();

  if (!packs.empty()) {
    templt->data.templt.packs =
        static_cast<char **>(arena.alloc(packs.size() * sizeof(char *)));

    std::memcpy(templt->data.templt.packs, packs.data(),
                packs.size() * sizeof(char *));
  }
}

void SirlParser::parseBinary(SirlExpr *&expr) { parseLogicalOr(expr); }

void SirlParser::parseLogicalOr(SirlExpr *&expr) {
  parseLogicalAnd(expr);

  while (isOR()) {
    SirlExpr *left = expr;

    advance(2);

    SirlExpr *right = nullptr;
    parseLogicalAnd(right);

    if (!right)
      break;

    SirlExpr *bin = arena.alloc<SirlExpr>();

    bin->kind = SirlExprKind::Binary;

    bin->data.binary.left = left;
    bin->data.binary.right = right;
    bin->data.binary.op = OPName::LOGIC_OR;

    expr = bin;
  }
}

void SirlParser::parseLogicalAnd(SirlExpr *&expr) {
  parseBitwiseOr(expr);

  while (isAND()) {
    SirlExpr *left = expr;

    advance(2);

    SirlExpr *right = nullptr;
    parseBitwiseOr(right);

    if (!right)
      break;

    SirlExpr *bin = arena.alloc<SirlExpr>();

    bin->kind = SirlExprKind::Binary;

    bin->data.binary.left = left;
    bin->data.binary.right = right;
    bin->data.binary.op = OPName::LOGIC_AND;

    expr = bin;
  }
}

void SirlParser::parseBitwiseOr(SirlExpr *&expr) {
  parseBitwiseXor(expr);

  while (isPipe() && !isOR()) {
    SirlExpr *left = expr;

    advance(1);

    SirlExpr *right = nullptr;
    parseBitwiseXor(right);

    if (!right)
      break;

    SirlExpr *bin = arena.alloc<SirlExpr>();

    bin->kind = SirlExprKind::Bitwise;

    bin->data.bitwise.left = left;
    bin->data.bitwise.right = right;
    bin->data.bitwise.op = OPName::BIT_OR;

    expr = bin;
  }
}

void SirlParser::parseBitwiseXor(SirlExpr *&expr) {
  parseBitwiseAnd(expr);

  while (isCaret()) {
    SirlExpr *left = expr;

    advance(1);

    SirlExpr *right = nullptr;
    parseBitwiseAnd(right);

    if (!right)
      break;

    SirlExpr *bin = arena.alloc<SirlExpr>();

    bin->kind = SirlExprKind::Bitwise;

    bin->data.bitwise.left = left;
    bin->data.bitwise.right = right;
    bin->data.bitwise.op = OPName::BIT_XOR;

    expr = bin;
  }
}

void SirlParser::parseBitwiseAnd(SirlExpr *&expr) {
  parseEquality(expr);

  while (isAmpersand() && !isAND()) {
    SirlExpr *left = expr;

    advance(1);

    SirlExpr *right = nullptr;
    parseEquality(right);

    if (!right)
      break;

    SirlExpr *bin = arena.alloc<SirlExpr>();

    bin->kind = SirlExprKind::Bitwise;

    bin->data.bitwise.left = left;
    bin->data.bitwise.right = right;
    bin->data.bitwise.op = OPName::BIT_AND;

    expr = bin;
  }
}

void SirlParser::parseEquality(SirlExpr *&expr) {
  parseComparison(expr);

  while (true) {
    OPName op;

    if (isEqaul() && isEqaul(1)) {

      op = OPName::EQ;
      advance(2);

    } else if (isNotEqual()) {

      op = OPName::NEQ;
      advance(2);

    } else {
      break;
    }

    SirlExpr *left = expr;
    SirlExpr *right = nullptr;

    parseComparison(right);

    if (!right)
      break;

    SirlExpr *bin = arena.alloc<SirlExpr>();

    bin->kind = SirlExprKind::Binary;

    bin->data.binary.left = left;
    bin->data.binary.right = right;
    bin->data.binary.op = op;

    expr = bin;
  }
}

void SirlParser::parseComparison(SirlExpr *&expr) {
  parseAdditive(expr);

  while (true) {
    OPName op;

    if (isLessEqual()) {
      op = OPName::LTE;
      advance(2);

    } else if (isGreaterEqual()) {
      op = OPName::GTE;
      advance(2);

    } else if (isLess()) {
      op = OPName::LT;
      advance(1);

    } else if (isGreater()) {
      op = OPName::GT;
      advance(1);

    } else {
      break;
    }

    SirlExpr *left = expr;
    SirlExpr *right = nullptr;

    parseAdditive(right);

    if (!right)
      break;

    SirlExpr *bin = arena.alloc<SirlExpr>();

    bin->kind = SirlExprKind::Binary;

    bin->data.binary.left = left;
    bin->data.binary.right = right;
    bin->data.binary.op = op;

    expr = bin;
  }
}

void SirlParser::parseAdditive(SirlExpr *&expr) {
  parseMultiplicative(expr);

  while (isPlus() || isHyphen()) {

    if (isPtrDot())
      break;

    SirlExpr *left = expr;

    OPName op = isPlus() ? OPName::ADD : OPName::SUB;

    advance(1);

    SirlExpr *right = nullptr;
    parseMultiplicative(right);

    if (!right)
      break;

    SirlExpr *bin = arena.alloc<SirlExpr>();

    bin->kind = SirlExprKind::Binary;

    bin->data.binary.left = left;
    bin->data.binary.right = right;
    bin->data.binary.op = op;

    expr = bin;
  }
}

void SirlParser::parseMultiplicative(SirlExpr *&expr) {
  parseUnary(expr);

  while (isStar() || isSlash() || isPercent()) {

    SirlExpr *left = expr;

    OPName op;

    if (isStar())
      op = OPName::MUL;
    else if (isSlash())
      op = OPName::DIV;
    else
      op = OPName::MOD;

    advance(1);

    SirlExpr *right = nullptr;
    parseUnary(right);

    if (!right)
      break;

    SirlExpr *bin = arena.alloc<SirlExpr>();

    bin->kind = SirlExprKind::Binary;

    bin->data.binary.left = left;
    bin->data.binary.right = right;
    bin->data.binary.op = op;

    expr = bin;
  }
}

void SirlParser::parseUnary(SirlExpr *&expr) {
  if (isHyphen()) {

    advance(1);

    SirlExpr *value = nullptr;
    parseUnary(value);

    expr = arena.alloc<SirlExpr>();

    expr->kind = SirlExprKind::Binary;

    expr->data.binary.left = nullptr;
    expr->data.binary.right = value;
    expr->data.binary.op = OPName::NEG;

    return;
  }

  if (isPlus()) {

    advance(1);

    SirlExpr *value = nullptr;
    parseUnary(value);

    expr = arena.alloc<SirlExpr>();

    expr->kind = SirlExprKind::Binary;

    expr->data.binary.left = nullptr;
    expr->data.binary.right = value;
    expr->data.binary.op = OPName::POS;

    return;
  }

  if (isTilde()) {

    advance(1);

    SirlExpr *value = nullptr;
    parseUnary(value);

    expr = arena.alloc<SirlExpr>();

    expr->kind = SirlExprKind::Bitwise;

    expr->data.bitwise.left = nullptr;
    expr->data.bitwise.right = value;
    expr->data.bitwise.op = OPName::BIT_NOT;

    return;
  }

  parsePostfix(expr);
}

void SirlParser::parsePostfix(SirlExpr *&expr) {
  parsePrimary(expr);

  if (!expr)
    return;

  while (!isAtEnd()) {

    if (isDoubleColon()) {

      advance(2);

      if (!isIdentifier())
        break;

      SirlExpr *right = nullptr;
      parseIdentifier(right);

      if (!right)
        break;

      SirlExpr *bin = arena.alloc<SirlExpr>();

      bin->kind = SirlExprKind::Binary;

      bin->data.binary.left = expr;
      bin->data.binary.right = right;
      bin->data.binary.op = OPName::EMPTY;

      expr = bin;
      continue;
    }

    if (isDot()) {

      advance(1);

      if (!isIdentifier())
        break;

      SirlExpr *right = nullptr;
      parseIdentifier(right);

      if (!right)
        break;

      SirlExpr *bin = arena.alloc<SirlExpr>();

      bin->kind = SirlExprKind::Binary;

      bin->data.binary.left = expr;
      bin->data.binary.right = right;
      bin->data.binary.op = OPName::EMPTY;

      expr = bin;
      continue;
    }

    if (isPtrDot()) {

      advance(2);

      if (!isIdentifier())
        break;

      SirlExpr *right = nullptr;
      parseIdentifier(right);

      if (!right)
        break;

      SirlExpr *bin = arena.alloc<SirlExpr>();

      bin->kind = SirlExprKind::Binary;

      bin->data.binary.left = expr;
      bin->data.binary.right = right;
      bin->data.binary.op = OPName::EMPTY;

      expr = bin;
      continue;
    }

    if (isOpenBrace()) {

      advance(1);

      while (!isAtEnd() && !isCloseBrace()) {

        SirlExpr *arg = nullptr;
        parseBinary(arg);

        if (isComma()) {
          advance(1);
          continue;
        }

        if (!isCloseBrace())
          break;
      }

      if (isCloseBrace())
        advance(1);

      continue;
    }

    break;
  }
}

void SirlParser::parsePrimary(SirlExpr *&expr) {
  expr = nullptr;

  if (isLiteral()) {
    parseLiteral(expr);
    return;
  }

  if (isIdentifier()) {
    parseIdentifier(expr);
    return;
  }

  if (isOpenListSep()) {
    parseListLiteral(expr);
    return;
  }

  if (isOpenBrace()) {

    advance(1);

    parseBinary(expr);

    if (isCloseBrace())
      advance(1);

    return;
  }
}
