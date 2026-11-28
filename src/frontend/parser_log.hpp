// src/frontend/parser_log.hpp
#pragma once

#include "../utils/log.hpp"
#include "parser.hpp"

#include <cstddef>
#include <string>

namespace sirl_log {

inline std::string indent(int level) {
  return std::string(static_cast<size_t>(level) * 2, ' ');
}

inline std::string safeStr(const char *str) {
  return str ? std::string(str) : "<null>";
}

inline const char *nodeKind(parser::Node::Kind kind) {
  switch (kind) {
  case parser::Node::Kind::Expr:
    return "Expr";
  case parser::Node::Kind::Stmt:
    return "Stmt";
  }

  return "Unknown";
}

inline const char *exprKind(SirlExprKind kind) {
  switch (kind) {
  case SirlExprKind::Import:
    return "Import";
  case SirlExprKind::Literal:
    return "Literal";
  case SirlExprKind::Binary:
    return "Binary";
  case SirlExprKind::Bitwise:
    return "Bitwise";
  case SirlExprKind::Assign:
    return "Assign";
  case SirlExprKind::Identifier:
    return "Identifier";
  case SirlExprKind::Variable:
    return "Variable";
  case SirlExprKind::ListLiteral:
    return "ListLiteral";
  case SirlExprKind::Attribute:
    return "Attribute";
  case SirlExprKind::Template:
    return "Template";
  }

  return "UnknownExpr";
}

inline const char *stmtKind(SirlStmtKind kind) {
  switch (kind) {
  case SirlStmtKind::Expr:
    return "Expr";
  case SirlStmtKind::Block:
    return "Block";
  case SirlStmtKind::Function:
    return "Function";
  case SirlStmtKind::Loop:
    return "Loop";
  case SirlStmtKind::DoWhile:
    return "DoWhile";
  case SirlStmtKind::While:
    return "While";
  case SirlStmtKind::If:
    return "If";
  case SirlStmtKind::Else:
    return "Else";
  case SirlStmtKind::ElseIf:
    return "ElseIf";
  case SirlStmtKind::Match:
    return "Match";
  case SirlStmtKind::Class:
    return "Class";
  case SirlStmtKind::Struct:
    return "Struct";
  case SirlStmtKind::Enum:
    return "Enum";
  case SirlStmtKind::Macro:
    return "Macro";
  }

  return "UnknownStmt";
}

inline const char *loopKind(SirlLoopKind kind) {
  switch (kind) {
  case SirlLoopKind::Infinite:
    return "Infinite";
  case SirlLoopKind::Range:
    return "Range";
  case SirlLoopKind::Iterator:
    return "Iterator";
  case SirlLoopKind::While:
    return "While";
  case SirlLoopKind::DoWhile:
    return "DoWhile";
  }

  return "UnknownLoop";
}

inline const char *opName(OPName op) {
  switch (op) {
  case OPName::ADD:
    return "ADD";
  case OPName::SUB:
    return "SUB";
  case OPName::MUL:
    return "MUL";
  case OPName::DIV:
    return "DIV";
  case OPName::MOD:
    return "MOD";
  case OPName::BIT_AND:
    return "BIT_AND";
  case OPName::BIT_XOR:
    return "BIT_XOR";
  case OPName::BIT_OR:
    return "BIT_OR";
  case OPName::LOGIC_AND:
    return "LOGIC_AND";
  case OPName::LOGIC_OR:
    return "LOGIC_OR";
  case OPName::LOGIC_NOT:
    return "LOGIC_NOT";
  case OPName::NEG:
    return "NEG";
  case OPName::POS:
    return "POS";
  case OPName::BIT_NOT:
    return "BIT_NOT";
  case OPName::REF:
    return "REF";
  case OPName::DEREF:
    return "DEREF";
  case OPName::EMPTY:
    return "EMPTY";
  }

  return "UNKNOWN_OP";
}

inline void logExpr(const SirlExpr *expr, int level);
inline void logStmt(const SirlStmt *stmt, int level);
inline void logNode(const parser::Node *node, int level);

inline void logStringArray(char **arr, size_t count, int level) {
  if (!arr || count == 0) {
    Log::write(LogType::General, indent(level) + "[]");
    return;
  }

  Log::write(LogType::General, indent(level) + "[");

  for (size_t i = 0; i < count; ++i) {
    Log::write(LogType::General,
               indent(level + 1) + "\"" + safeStr(arr[i]) + "\"");
  }

  Log::write(LogType::General, indent(level) + "]");
}

inline void logExprArray(SirlExpr **arr, size_t count, int level) {
  if (!arr || count == 0) {
    Log::write(LogType::General, indent(level) + "[]");
    return;
  }

  Log::write(LogType::General, indent(level) + "[");

  for (size_t i = 0; i < count; ++i) {
    logExpr(arr[i], level + 1);
  }

  Log::write(LogType::General, indent(level) + "]");
}

inline void logStmtArray(SirlStmt **arr, size_t count, int level) {
  if (!arr || count == 0) {
    Log::write(LogType::General, indent(level) + "[]");
    return;
  }

  Log::write(LogType::General, indent(level) + "[");

  for (size_t i = 0; i < count; ++i) {
    logStmt(arr[i], level + 1);
  }

  Log::write(LogType::General, indent(level) + "]");
}

inline void logExpr(const SirlExpr *expr, int level) {
  if (!expr) {
    Log::write(LogType::General, indent(level) + "<null Expr>");
    return;
  }

  Log::write(LogType::General,
             indent(level) + "Expr(" + std::string(exprKind(expr->kind)) + ")");

  switch (expr->kind) {

  case SirlExprKind::Literal:
    Log::write(LogType::General, indent(level + 1) + "value: \"" +
                                     safeStr(expr->data.literal.val) + "\"");
    break;

  case SirlExprKind::Identifier:
    Log::write(LogType::General, indent(level + 1) + "name: \"" +
                                     safeStr(expr->data.identifier.name) +
                                     "\"");

    Log::write(LogType::General, indent(level + 1) + "operator: " +
                                     opName(expr->data.identifier.op));
    break;

  case SirlExprKind::Import:
    Log::write(LogType::General, indent(level + 1) + "alias: \"" +
                                     safeStr(expr->data.import.alias) + "\"");

    Log::write(LogType::General, indent(level + 1) + "value:");

    logExpr(expr->data.import.val, level + 2);
    break;

  case SirlExprKind::Binary:
    Log::write(LogType::General,
               indent(level + 1) + "operator: " + opName(expr->data.binary.op));

    Log::write(LogType::General, indent(level + 1) + "left:");

    logExpr(expr->data.binary.left, level + 2);

    Log::write(LogType::General, indent(level + 1) + "right:");

    logExpr(expr->data.binary.right, level + 2);
    break;

  case SirlExprKind::Bitwise:
    Log::write(LogType::General, indent(level + 1) + "operator: " +
                                     opName(expr->data.bitwise.op));

    Log::write(LogType::General, indent(level + 1) + "left:");

    logExpr(expr->data.bitwise.left, level + 2);

    Log::write(LogType::General, indent(level + 1) + "right:");

    logExpr(expr->data.bitwise.right, level + 2);
    break;

  case SirlExprKind::Assign:
    Log::write(LogType::General, indent(level + 1) + "name: \"" +
                                     safeStr(expr->data.assign.name) + "\"");

    Log::write(LogType::General, indent(level + 1) + "value:");

    logExpr(expr->data.assign.val, level + 2);
    break;

  case SirlExprKind::Variable:
    Log::write(LogType::General,
               indent(level + 1) + "typeCount: " +
                   std::to_string(expr->data.variable.typeCount));

    Log::write(LogType::General, indent(level + 1) + "types:");

    logStringArray(expr->data.variable.types, expr->data.variable.typeCount,
                   level + 2);

    Log::write(LogType::General, indent(level + 1) + "value:");

    logExpr(expr->data.variable.val, level + 2);
    break;

  case SirlExprKind::ListLiteral:
    Log::write(LogType::General, indent(level + 1) + "elemCount: " +
                                     std::to_string(expr->data.list.elemCount));

    Log::write(LogType::General, indent(level + 1) + "elements:");

    logExprArray(expr->data.list.elem, expr->data.list.elemCount, level + 2);
    break;

  case SirlExprKind::Attribute:
    Log::write(LogType::General,
               indent(level + 1) + "nameCount: " +
                   std::to_string(expr->data.attribute.nameCount));

    Log::write(LogType::General, indent(level + 1) + "names:");

    logStringArray(expr->data.attribute.name, expr->data.attribute.nameCount,
                   level + 2);

    Log::write(LogType::General,
               indent(level + 1) + "target: " +
                   (expr->data.attribute.target ? "<non-null>" : "<null>"));
    break;

  case SirlExprKind::Template:
    Log::write(LogType::General,
               indent(level + 1) +
                   "packCount: " + std::to_string(expr->data.templt.packCount));

    Log::write(LogType::General, indent(level + 1) + "packages:");

    logStringArray(expr->data.templt.packs, expr->data.templt.packCount,
                   level + 2);

    Log::write(LogType::General,
               indent(level + 1) + "target: " +
                   (expr->data.templt.target ? "<non-null>" : "<null>"));
    break;
  }
}

inline void logStmt(const SirlStmt *stmt, int level) {
  if (!stmt) {
    Log::write(LogType::General, indent(level) + "<null Stmt>");
    return;
  }

  Log::write(LogType::General,
             indent(level) + "Stmt(" + std::string(stmtKind(stmt->kind)) + ")");

  switch (stmt->kind) {

  case SirlStmtKind::Expr:
    Log::write(LogType::General, indent(level + 1) + "value:");

    logExpr(stmt->data.expr.val, level + 2);
    break;

  case SirlStmtKind::Block:
    Log::write(LogType::General, indent(level + 1) + "count: " +
                                     std::to_string(stmt->data.block.count));

    Log::write(LogType::General, indent(level + 1) + "statements:");

    logStmtArray(stmt->data.block.val, stmt->data.block.count, level + 2);
    break;

  case SirlStmtKind::Function:
    Log::write(LogType::General, indent(level + 1) + "name: \"" +
                                     safeStr(stmt->data.function.name) + "\"");

    Log::write(LogType::General,
               indent(level + 1) +
                   "idCount: " + std::to_string(stmt->data.function.idCount));

    Log::write(LogType::General, indent(level + 1) + "ids:");

    logStringArray(stmt->data.function.ids, stmt->data.function.idCount,
                   level + 2);

    Log::write(LogType::General,
               indent(level + 1) +
                   "argCount: " + std::to_string(stmt->data.function.argCount));

    Log::write(LogType::General, indent(level + 1) + "arguments:");

    logExprArray(stmt->data.function.args, stmt->data.function.argCount,
                 level + 2);

    Log::write(LogType::General, indent(level + 1) + "body:");

    logStmt(stmt->data.function.block, level + 2);
    break;

  case SirlStmtKind::Loop:
    Log::write(LogType::General, indent(level + 1) + "loopKind: " +
                                     loopKind(stmt->data.loop.kind));

    Log::write(LogType::General, indent(level + 1) + "type: \"" +
                                     safeStr(stmt->data.loop.type) + "\"");

    Log::write(LogType::General, indent(level + 1) + "pattern: \"" +
                                     safeStr(stmt->data.loop.pattern) + "\"");

    Log::write(LogType::General,
               indent(level + 1) + "expressionCount: " +
                   std::to_string(stmt->data.loop.expressionCount));

    Log::write(LogType::General, indent(level + 1) + "expressions:");

    logExprArray(stmt->data.loop.expressions, stmt->data.loop.expressionCount,
                 level + 2);

    Log::write(LogType::General, indent(level + 1) + "body:");

    logStmt(stmt->data.loop.block, level + 2);
    break;

  case SirlStmtKind::DoWhile:
  case SirlStmtKind::While:
  case SirlStmtKind::If:
  case SirlStmtKind::Else:
  case SirlStmtKind::ElseIf:
    Log::write(LogType::General, indent(level + 1) + "name: \"" +
                                     safeStr(stmt->data.condition.name) + "\"");

    Log::write(LogType::General,
               indent(level + 1) + "argCount: " +
                   std::to_string(stmt->data.condition.argCount));

    Log::write(LogType::General, indent(level + 1) + "arguments:");

    logExprArray(stmt->data.condition.args, stmt->data.condition.argCount,
                 level + 2);

    Log::write(LogType::General, indent(level + 1) + "body:");

    logStmt(stmt->data.condition.block, level + 2);
    break;

  case SirlStmtKind::Match:
    Log::write(LogType::General, indent(level + 1) + "pattern:");

    logExpr(stmt->data.match.pattern, level + 2);

    Log::write(LogType::General, indent(level + 1) + "armCount: " +
                                     std::to_string(stmt->data.match.armCount));

    Log::write(LogType::General, indent(level + 1) + "arms:");

    logExprArray(stmt->data.match.arms, stmt->data.match.armCount, level + 2);

    Log::write(LogType::General,
               indent(level + 1) +
                   "bodyCount: " + std::to_string(stmt->data.match.bodyCount));

    Log::write(LogType::General, indent(level + 1) + "bodies:");

    logStmtArray(stmt->data.match.bodies, stmt->data.match.bodyCount,
                 level + 2);
    break;

  case SirlStmtKind::Struct:
    Log::write(LogType::General, indent(level + 1) + "name: \"" +
                                     safeStr(stmt->data.structDecl.name) +
                                     "\"");

    Log::write(LogType::General,
               indent(level + 1) + "fieldCount: " +
                   std::to_string(stmt->data.structDecl.fieldCount));

    Log::write(LogType::General, indent(level + 1) + "fields:");

    logStringArray(stmt->data.structDecl.fields,
                   stmt->data.structDecl.fieldCount, level + 2);

    Log::write(LogType::General,
               indent(level + 1) + "methodCount: " +
                   std::to_string(stmt->data.structDecl.methodCount));

    Log::write(LogType::General, indent(level + 1) + "methods:");

    logStmtArray(stmt->data.structDecl.methods,
                 stmt->data.structDecl.methodCount, level + 2);
    break;

  case SirlStmtKind::Class:
    Log::write(LogType::General, indent(level + 1) + "name: \"" +
                                     safeStr(stmt->data.classDecl.name) + "\"");

    Log::write(LogType::General,
               indent(level + 1) + "fieldCount: " +
                   std::to_string(stmt->data.classDecl.fieldCount));

    Log::write(LogType::General, indent(level + 1) + "fields:");

    logStringArray(stmt->data.classDecl.fields, stmt->data.classDecl.fieldCount,
                   level + 2);

    Log::write(LogType::General,
               indent(level + 1) + "methodCount: " +
                   std::to_string(stmt->data.classDecl.methodCount));

    Log::write(LogType::General, indent(level + 1) + "methods:");

    logStmtArray(stmt->data.classDecl.methods, stmt->data.classDecl.methodCount,
                 level + 2);
    break;

  case SirlStmtKind::Enum:
    Log::write(LogType::General, indent(level + 1) + "name: \"" +
                                     safeStr(stmt->data.enumDecl.name) + "\"");

    Log::write(LogType::General,
               indent(level + 1) + "variantCount: " +
                   std::to_string(stmt->data.enumDecl.variantCount));

    Log::write(LogType::General, indent(level + 1) + "variants:");

    logStringArray(stmt->data.enumDecl.variants,
                   stmt->data.enumDecl.variantCount, level + 2);
    break;

  case SirlStmtKind::Macro:
    Log::write(LogType::General, indent(level + 1) + "name: \"" +
                                     safeStr(stmt->data.macro.name) + "\"");

    Log::write(LogType::General,
               indent(level + 1) +
                   "packCount: " + std::to_string(stmt->data.macro.packCount));

    Log::write(LogType::General, indent(level + 1) + "packages:");

    logStringArray(stmt->data.macro.packs, stmt->data.macro.packCount,
                   level + 2);

    Log::write(LogType::General, indent(level + 1) + "argCount: " +
                                     std::to_string(stmt->data.macro.argCount));

    Log::write(LogType::General, indent(level + 1) + "arguments:");

    logStringArray(stmt->data.macro.args, stmt->data.macro.argCount, level + 2);

    Log::write(LogType::General, indent(level + 1) + "body:");

    logStmt(stmt->data.macro.body, level + 2);
    break;
  }
}

inline void logNode(const parser::Node *node, int level) {
  if (!node) {
    Log::write(LogType::General, indent(level) + "<null Node>");
    return;
  }

  switch (node->kind) {
  case parser::Node::Kind::Expr:
    logExpr(static_cast<const SirlExpr *>(node), level);
    break;

  case parser::Node::Kind::Stmt:
    logStmt(static_cast<const SirlStmt *>(node), level);
    break;
  }
}

} // namespace sirl_log

inline void SirlParser::logAST() {
  Log::write(LogType::General, "========== SIRL AST ==========");

  if (ast.empty()) {
    Log::write(LogType::General, "<empty AST>");
    Log::write(LogType::General, "==============================");
    return;
  }
  size_t i = 0;
  for (auto node : ast) {
    Log::write(LogType::General, "ROOT[" + std::to_string(i) + "]");

    sirl_log::logNode(node, 1);
    i++;
  }

  Log::write(LogType::General, "==============================");
}
