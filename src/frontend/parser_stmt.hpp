// src/frontend/parser_stmt.hpp
#pragma once

#pragma once

#include "parser.hpp"

#include <cstring>
#include <vector>

void SirlParser::parseBlock(SirlStmt *&blk) {
  blk = arena.alloc<SirlStmt>();

  blk->kind = SirlStmtKind::Block;

  blk->data.block.val = nullptr;
  blk->data.block.count = 0;

  if (isOpenCurlyBrace())
    advance(1);

  std::vector<SirlStmt *> stmts;
  stmts.reserve(4);

  while (!isAtEnd() && !isCloseCurlyBrace()) {

    if (isSemiColon()) {
      advance(1);
      continue;
    }

    SirlStmt *stmt = nullptr;

    if (check("class")) {
      parseClass(stmt);
    }

    else if (check("struct")) {
      parseStruct(stmt);
    }

    else if (check("enum")) {
      parseEnum(stmt);
    }

    else if (isFunctionDecl()) {
      parseFunction(stmt);
    }

    else if (isCondtionType()) {
      parseCondition(stmt);
    }

    else if (isVariableDeclHint()) {
      SirlExpr *expr = nullptr;

      parseVariable(expr);

      if (expr) {
        stmt = arena.alloc<SirlStmt>();

        stmt->kind = SirlStmtKind::Expr;

        stmt->data.expr.val = expr;
      }
    }

    else if (isIdentifier() && isEqaul(1)) {

      SirlExpr *expr = nullptr;

      parseAssign(expr);

      if (expr) {
        stmt = arena.alloc<SirlStmt>();

        stmt->kind = SirlStmtKind::Expr;

        stmt->data.expr.val = expr;
      }
    }

    else if (isBlockBrace()) {
      parseBlock(stmt);
    }

    else if (isLiteral() || isIdentifier() || isOpenBrace() ||
             isOpenListSep()) {

      SirlExpr *expr = nullptr;

      parseBinary(expr);

      if (expr) {
        stmt = arena.alloc<SirlStmt>();

        stmt->kind = SirlStmtKind::Expr;

        stmt->data.expr.val = expr;
      }
    }

    else {
      advance(1);
      continue;
    }

    if (stmt)
      stmts.push_back(stmt);

    if (isSemiColon())
      advance(1);
  }

  if (isCloseCurlyBrace())
    advance(1);

  blk->data.block.count = stmts.size();

  if (stmts.empty())
    return;

  blk->data.block.val =
      static_cast<SirlStmt **>(arena.alloc(stmts.size() * sizeof(SirlStmt *)));

  std::memcpy(blk->data.block.val, stmts.data(),
              stmts.size() * sizeof(SirlStmt *));
}

void SirlParser::parseFunction(SirlStmt *&func) {
  func = arena.alloc<SirlStmt>();

  func->kind = SirlStmtKind::Function;

  func->data.function.ids = nullptr;
  func->data.function.idCount = 0;
  func->data.function.name = nullptr;
  func->data.function.args = nullptr;
  func->data.function.argCount = 0;
  func->data.function.block = nullptr;

  parseTypes(func->data.function.ids, func->data.function.idCount);

  if (check("void")) {
    func->data.function.ids = static_cast<char **>(arena.alloc(sizeof(char *)));

    func->data.function.ids[0] = static_cast<char *>(allocStr());

    func->data.function.idCount = 1;

    advance(1);
  }

  if (!isIdentifier())
    return;

  func->data.function.name = static_cast<char *>(allocStr());

  advance(1);

  if (!isOpenBrace())
    return;

  advance(1);

  std::vector<SirlExpr *> args;
  args.reserve(4);

  while (!isAtEnd() && !isCloseBrace()) {

    SirlExpr *arg = nullptr;

    if (isTypeHint()) {

      std::vector<char *> types;
      types.reserve(2);

      while (isTypeHint()) {
        types.push_back(static_cast<char *>(allocStr()));

        advance(1);
      }

      if (!isIdentifier())
        break;

      char *name = static_cast<char *>(allocStr());

      advance(1);

      SirlExpr *var = arena.alloc<SirlExpr>();

      var->kind = SirlExprKind::Variable;

      var->data.variable.typeCount = types.size();

      var->data.variable.types =
          static_cast<char **>(arena.alloc(types.size() * sizeof(char *)));

      std::memcpy(var->data.variable.types, types.data(),
                  types.size() * sizeof(char *));

      var->data.variable.val = nullptr;

      arg = var;

      (void)name;
    }

    else if (isIdentifier()) {
      parseIdentifier(arg);
    }

    else {
      advance(1);
      continue;
    }

    if (arg)
      args.push_back(arg);

    if (isComma()) {
      advance(1);
      continue;
    }

    break;
  }

  if (isCloseBrace())
    advance(1);

  func->data.function.argCount = args.size();

  if (!args.empty()) {
    func->data.function.args =
        static_cast<SirlExpr **>(arena.alloc(args.size() * sizeof(SirlExpr *)));

    std::memcpy(func->data.function.args, args.data(),
                args.size() * sizeof(SirlExpr *));
  }

  if (isBlockBrace()) {
    parseBlock(func->data.function.block);
  } else if (isSemiColon()) {
    advance(1);
  }
}

void SirlParser::parseCondition(SirlStmt *&cond) {
  cond = nullptr;

  if (isIf()) {
    parseIf(cond);
    return;
  }

  if (isElseIf()) {
    parseElseIf(cond);
    return;
  }

  if (isElse()) {
    parseElse(cond);
    return;
  }

  if (isMatch()) {
    parseMatch(cond);
    return;
  }

  if (isLoop()) {
    parseLoop(cond);
    return;
  }

  if (isFor()) {
    parseForLoop(cond);
    return;
  }

  if (isWhile()) {
    parseWhileLoop(cond);
    return;
  }
}

void SirlParser::parseIf(SirlStmt *&ifstmt) {
  ifstmt = arena.alloc<SirlStmt>();

  ifstmt->kind = SirlStmtKind::If;

  ifstmt->data.condition.name = nullptr;
  ifstmt->data.condition.args = nullptr;
  ifstmt->data.condition.argCount = 0;
  ifstmt->data.condition.block = nullptr;

  advance(1);

  if (isOpenBrace())
    advance(1);

  SirlExpr *condition = nullptr;
  parseBinary(condition);

  if (condition) {
    ifstmt->data.condition.argCount = 1;

    ifstmt->data.condition.args =
        static_cast<SirlExpr **>(arena.alloc(sizeof(SirlExpr *)));

    ifstmt->data.condition.args[0] = condition;
  }

  if (isCloseBrace())
    advance(1);

  if (isBlockBrace())
    parseBlock(ifstmt->data.condition.block);

  if (isElseIf()) {
    SirlStmt *elseIfStmt = nullptr;
    parseElseIf(elseIfStmt);
  }

  else if (isElse()) {
    SirlStmt *elseStmt = nullptr;
    parseElse(elseStmt);
  }
}

void SirlParser::parseElse(SirlStmt *&elsestm) {
  elsestm = arena.alloc<SirlStmt>();

  elsestm->kind = SirlStmtKind::Else;

  elsestm->data.condition.name = nullptr;
  elsestm->data.condition.args = nullptr;
  elsestm->data.condition.argCount = 0;
  elsestm->data.condition.block = nullptr;

  advance(1);

  if (isBlockBrace())
    parseBlock(elsestm->data.condition.block);
}

void SirlParser::parseElseIf(SirlStmt *&elseIfStmt) {
  elseIfStmt = arena.alloc<SirlStmt>();

  elseIfStmt->kind = SirlStmtKind::ElseIf;

  elseIfStmt->data.condition.name = nullptr;
  elseIfStmt->data.condition.args = nullptr;
  elseIfStmt->data.condition.argCount = 0;
  elseIfStmt->data.condition.block = nullptr;

  advance(2);

  if (isOpenBrace())
    advance(1);

  SirlExpr *condition = nullptr;
  parseBinary(condition);

  if (condition) {
    elseIfStmt->data.condition.argCount = 1;

    elseIfStmt->data.condition.args =
        static_cast<SirlExpr **>(arena.alloc(sizeof(SirlExpr *)));

    elseIfStmt->data.condition.args[0] = condition;
  }

  if (isCloseBrace())
    advance(1);

  if (isBlockBrace())
    parseBlock(elseIfStmt->data.condition.block);
}

void SirlParser::parseMatch(SirlStmt *&matchStmt) {
  matchStmt = arena.alloc<SirlStmt>();

  matchStmt->kind = SirlStmtKind::Match;

  matchStmt->data.match.pattern = nullptr;
  matchStmt->data.match.arms = nullptr;
  matchStmt->data.match.armCount = 0;
  matchStmt->data.match.bodies = nullptr;
  matchStmt->data.match.bodyCount = 0;

  advance(1);

  if (!isOpenBrace())
    return;

  advance(1);

  parseBinary(matchStmt->data.match.pattern);

  if (!isCloseBrace())
    return;

  advance(1);

  if (!isOpenCurlyBrace())
    return;

  advance(1);

  std::vector<SirlExpr *> arms;
  std::vector<SirlStmt *> bodies;

  arms.reserve(4);
  bodies.reserve(4);

  while (!isAtEnd() && !isCloseCurlyBrace()) {

    SirlExpr *arm = nullptr;

    if (check("default")) {
      arm = arena.alloc<SirlExpr>();

      arm->kind = SirlExprKind::Identifier;

      arm->data.identifier.op = OPName::EMPTY;

      arm->data.identifier.name = static_cast<char *>(allocStr());

      advance(1);
    }

    else {
      parseBinary(arm);
    }

    if (!arm) {
      advance(1);
      continue;
    }

    if (!isFatArrow()) {
      advance(1);
      continue;
    }

    advance(2);

    SirlStmt *body = nullptr;

    if (isBlockBrace())
      parseBlock(body);

    if (!body)
      continue;

    arms.push_back(arm);
    bodies.push_back(body);
  }

  if (isCloseCurlyBrace())
    advance(1);

  matchStmt->data.match.armCount = arms.size();

  if (!arms.empty()) {
    matchStmt->data.match.arms =
        static_cast<SirlExpr **>(arena.alloc(arms.size() * sizeof(SirlExpr *)));

    std::memcpy(matchStmt->data.match.arms, arms.data(),
                arms.size() * sizeof(SirlExpr *));
  }

  matchStmt->data.match.bodyCount = bodies.size();

  if (!bodies.empty()) {
    matchStmt->data.match.bodies = static_cast<SirlStmt **>(
        arena.alloc(bodies.size() * sizeof(SirlStmt *)));

    std::memcpy(matchStmt->data.match.bodies, bodies.data(),
                bodies.size() * sizeof(SirlStmt *));
  }
}

void SirlParser::parseLoop(SirlStmt *&loopStmt) {
  loopStmt = arena.alloc<SirlStmt>();

  loopStmt->kind = SirlStmtKind::Loop;

  loopStmt->data.loop.kind = SirlLoopKind::Infinite;

  loopStmt->data.loop.type = nullptr;
  loopStmt->data.loop.pattern = nullptr;
  loopStmt->data.loop.expressions = nullptr;
  loopStmt->data.loop.expressionCount = 0;
  loopStmt->data.loop.block = nullptr;

  advance(1);

  if (isBlockBrace())
    parseBlock(loopStmt->data.loop.block);
}

void SirlParser::parseSimpleLoop(SirlStmt *&sloop) { parseLoop(sloop); }

void SirlParser::parseWhileLoop(SirlStmt *&whileLoop) {
  whileLoop = arena.alloc<SirlStmt>();

  whileLoop->kind = SirlStmtKind::While;

  whileLoop->data.loop.kind = SirlLoopKind::While;

  whileLoop->data.loop.type = nullptr;
  whileLoop->data.loop.pattern = nullptr;
  whileLoop->data.loop.expressions = nullptr;
  whileLoop->data.loop.expressionCount = 0;
  whileLoop->data.loop.block = nullptr;

  advance(1);

  if (isOpenBrace())
    advance(1);

  SirlExpr *condition = nullptr;
  parseBinary(condition);

  if (condition) {
    whileLoop->data.loop.expressionCount = 1;

    whileLoop->data.loop.expressions =
        static_cast<SirlExpr **>(arena.alloc(sizeof(SirlExpr *)));

    whileLoop->data.loop.expressions[0] = condition;
  }

  if (isCloseBrace())
    advance(1);

  if (isBlockBrace())
    parseBlock(whileLoop->data.loop.block);
}

void SirlParser::parseForLoop(SirlStmt *&forLoop) {
  forLoop = arena.alloc<SirlStmt>();

  forLoop->kind = SirlStmtKind::Loop;

  forLoop->data.loop.kind = SirlLoopKind::Range;

  forLoop->data.loop.type = nullptr;
  forLoop->data.loop.pattern = nullptr;
  forLoop->data.loop.expressions = nullptr;
  forLoop->data.loop.expressionCount = 0;
  forLoop->data.loop.block = nullptr;

  advance(1);

  if (isOpenBrace())
    advance(1);

  if (isTypeHint()) {
    forLoop->data.loop.type = static_cast<char *>(allocStr());

    advance(1);
  }

  if (isIdentifier()) {
    forLoop->data.loop.pattern = static_cast<char *>(allocStr());

    advance(1);
  }

  if (isColon()) {
    forLoop->data.loop.kind = SirlLoopKind::Iterator;

    advance(1);

    SirlExpr *expr = nullptr;
    parseBinary(expr);

    if (expr) {
      forLoop->data.loop.expressionCount = 1;

      forLoop->data.loop.expressions =
          static_cast<SirlExpr **>(arena.alloc(sizeof(SirlExpr *)));

      forLoop->data.loop.expressions[0] = expr;
    }
  }

  else {
    SirlExpr *expr = nullptr;
    parseBinary(expr);

    if (expr) {
      forLoop->data.loop.expressionCount = 1;

      forLoop->data.loop.expressions =
          static_cast<SirlExpr **>(arena.alloc(sizeof(SirlExpr *)));

      forLoop->data.loop.expressions[0] = expr;
    }
  }

  if (isCloseBrace())
    advance(1);

  if (isBlockBrace())
    parseBlock(forLoop->data.loop.block);
}

void SirlParser::parseEnum(SirlStmt *&enumStmt) {
  enumStmt = arena.alloc<SirlStmt>();

  enumStmt->kind = SirlStmtKind::Enum;

  enumStmt->data.enumDecl.name = nullptr;
  enumStmt->data.enumDecl.variants = nullptr;
  enumStmt->data.enumDecl.variantCount = 0;

  advance(1);

  if (isIdentifier()) {
    enumStmt->data.enumDecl.name = static_cast<char *>(allocStr());

    advance(1);
  }

  if (!isOpenCurlyBrace())
    return;

  advance(1);

  std::vector<char *> variants;
  variants.reserve(4);

  while (!isAtEnd() && !isCloseCurlyBrace()) {

    if (!isIdentifier()) {
      advance(1);
      continue;
    }

    variants.push_back(static_cast<char *>(allocStr()));

    advance(1);

    if (isOpenBrace()) {
      advance(1);

      int depth = 1;

      while (!isAtEnd() && depth > 0) {
        if (isOpenBrace())
          ++depth;
        else if (isCloseBrace())
          --depth;

        advance(1);
      }
    }

    if (isComma() || isSemiColon()) {
      advance(1);
    }
  }

  if (isCloseCurlyBrace())
    advance(1);

  if (isSemiColon())
    advance(1);

  enumStmt->data.enumDecl.variantCount = variants.size();

  if (!variants.empty()) {
    enumStmt->data.enumDecl.variants =
        static_cast<char **>(arena.alloc(variants.size() * sizeof(char *)));

    std::memcpy(enumStmt->data.enumDecl.variants, variants.data(),
                variants.size() * sizeof(char *));
  }
}

void SirlParser::parseStruct(SirlStmt *&structStmt) {
  structStmt = arena.alloc<SirlStmt>();

  structStmt->kind = SirlStmtKind::Struct;

  structStmt->data.structDecl.name = nullptr;
  structStmt->data.structDecl.fields = nullptr;
  structStmt->data.structDecl.fieldCount = 0;
  structStmt->data.structDecl.methods = nullptr;
  structStmt->data.structDecl.methodCount = 0;

  advance(1);

  if (isIdentifier()) {
    structStmt->data.structDecl.name = static_cast<char *>(allocStr());

    advance(1);
  }

  if (isSemiColon()) {
    advance(1);
    return;
  }

  if (!isOpenCurlyBrace())
    return;

  advance(1);

  std::vector<char *> fields;
  std::vector<SirlStmt *> methods;

  while (!isAtEnd() && !isCloseCurlyBrace()) {

    if (isFunctionDecl()) {
      SirlStmt *method = nullptr;
      parseFunction(method);

      if (method)
        methods.push_back(method);

      continue;
    }

    if (isTypeHint()) {
      advance(1);

      if (isIdentifier()) {
        fields.push_back(static_cast<char *>(allocStr()));

        advance(1);

        while (isStar())
          advance(1);
      }

      if (isSemiColon())
        advance(1);

      continue;
    }

    advance(1);
  }

  if (isCloseCurlyBrace())
    advance(1);

  structStmt->data.structDecl.fieldCount = fields.size();

  if (!fields.empty()) {
    structStmt->data.structDecl.fields =
        static_cast<char **>(arena.alloc(fields.size() * sizeof(char *)));

    std::memcpy(structStmt->data.structDecl.fields, fields.data(),
                fields.size() * sizeof(char *));
  }

  structStmt->data.structDecl.methodCount = methods.size();

  if (!methods.empty()) {
    structStmt->data.structDecl.methods = static_cast<SirlStmt **>(
        arena.alloc(methods.size() * sizeof(SirlStmt *)));

    std::memcpy(structStmt->data.structDecl.methods, methods.data(),
                methods.size() * sizeof(SirlStmt *));
  }
}

void SirlParser::parseClass(SirlStmt *&classStmt) {
  classStmt = arena.alloc<SirlStmt>();

  classStmt->kind = SirlStmtKind::Class;

  classStmt->data.classDecl.name = nullptr;
  classStmt->data.classDecl.fields = nullptr;
  classStmt->data.classDecl.fieldCount = 0;
  classStmt->data.classDecl.methods = nullptr;
  classStmt->data.classDecl.methodCount = 0;

  advance(1);

  if (isIdentifier()) {
    classStmt->data.classDecl.name = static_cast<char *>(allocStr());

    advance(1);
  }

  if (isSemiColon()) {
    advance(1);
    return;
  }

  if (!isOpenCurlyBrace())
    return;

  advance(1);

  std::vector<char *> fields;
  std::vector<SirlStmt *> methods;

  while (!isAtEnd() && !isCloseCurlyBrace()) {

    if (isFunctionDecl()) {
      SirlStmt *method = nullptr;
      parseFunction(method);

      if (method)
        methods.push_back(method);

      continue;
    }

    if (isTypeHint()) {
      advance(1);

      if (isIdentifier()) {
        fields.push_back(static_cast<char *>(allocStr()));

        advance(1);

        while (isStar())
          advance(1);
      }

      if (isSemiColon())
        advance(1);

      continue;
    }

    advance(1);
  }

  if (isCloseCurlyBrace())
    advance(1);

  classStmt->data.classDecl.fieldCount = fields.size();

  if (!fields.empty()) {
    classStmt->data.classDecl.fields =
        static_cast<char **>(arena.alloc(fields.size() * sizeof(char *)));

    std::memcpy(classStmt->data.classDecl.fields, fields.data(),
                fields.size() * sizeof(char *));
  }

  classStmt->data.classDecl.methodCount = methods.size();

  if (!methods.empty()) {
    classStmt->data.classDecl.methods = static_cast<SirlStmt **>(
        arena.alloc(methods.size() * sizeof(SirlStmt *)));

    std::memcpy(classStmt->data.classDecl.methods, methods.data(),
                methods.size() * sizeof(SirlStmt *));
  }
}