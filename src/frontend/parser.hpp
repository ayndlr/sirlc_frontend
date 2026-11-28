// src/frontend/parser.hpp
#pragma once

#include "../scl/scl.hpp"
#include "../utils/util.hpp"

#include <cstring>
#include <string>
#include <vector>

enum class OPName {
  ADD,
  SUB,
  MUL,
  DIV,
  MOD,

  BIT_AND,
  BIT_XOR,
  BIT_OR,

  LOGIC_AND,
  LOGIC_OR,
  LOGIC_NOT,

  NEG,
  POS,
  BIT_NOT,

  REF,
  DEREF,

  EQ,
  NEQ,
  LT,
  LTE,
  GT,
  GTE,

  EMPTY
};

enum class SirlExprKind {
  Import,
  Literal,
  Binary,
  Bitwise,
  Assign,
  Identifier,
  Variable,
  ListLiteral,
  Attribute,
  Template
};

struct SirlExpr : public parser::Node {
  SirlExprKind kind = SirlExprKind::Literal;

  union Data {
    struct {
      char *alias;
      SirlExpr *val;
    } import;

    struct {
      OPName op;
      char *name;
    } identifier;

    struct {
      char *val;
    } literal;

    struct {
      SirlExpr *left;
      SirlExpr *right;
      OPName op;
    } binary;

    struct {
      SirlExpr *left;
      SirlExpr *right;
      OPName op;
    } bitwise;

    struct {
      char *name;
      SirlExpr *val;
    } assign;

    struct {
      char **types;
      size_t typeCount;
      SirlExpr *val;
    } variable;

    struct {
      SirlExpr **elem;
      size_t elemCount;
    } list;

    struct {
      char **name;
      size_t nameCount;
      void *target;
    } attribute;

    struct {
      char **packs;
      size_t packCount;
      void *target;
    } templt;

    Data() { std::memset(this, 0, sizeof(Data)); }
  } data;

  SirlExpr()
      : parser::Node(parser::Node::Kind::Expr) {}
};

enum class SirlStmtKind {
  Expr,
  Block,
  Function,
  Loop,
  DoWhile,
  While,
  If,
  Else,
  ElseIf,
  Match,
  Class,
  Struct,
  Enum,
  Macro
};

enum class SirlLoopKind { Infinite, Range, Iterator, While, DoWhile };

struct SirlStmt : public parser::Node {
  SirlStmtKind kind = SirlStmtKind::Expr;

  union Data {
    struct {
      SirlExpr *val;
    } expr;

    struct {
      SirlStmt **val;
      size_t count;
    } block;

    struct {
      char **ids;
      size_t idCount;

      char *name;

      SirlExpr **args;
      size_t argCount;

      SirlStmt *block;
    } function;

    struct {
      SirlLoopKind kind;

      char *type;
      char *pattern;

      SirlExpr **expressions;
      size_t expressionCount;

      SirlStmt *block;
    } loop;

    struct {
      char *name;

      SirlExpr **args;
      size_t argCount;

      SirlStmt *block;
    } condition;

    struct {
      SirlExpr *pattern;

      SirlExpr **arms;
      size_t armCount;

      SirlStmt **bodies;
      size_t bodyCount;
    } match;

    struct {
      char *name;

      char **fields;
      size_t fieldCount;

      SirlStmt **methods;
      size_t methodCount;
    } structDecl;

    struct {
      char *name;

      char **fields;
      size_t fieldCount;

      SirlStmt **methods;
      size_t methodCount;
    } classDecl;

    struct {
      char *name;

      char **variants;
      size_t variantCount;
    } enumDecl;

    struct {
      char *name;

      char **packs;
      size_t packCount;

      char **args;
      size_t argCount;

      SirlStmt *body;
    } macro;

    Data() { std::memset(this, 0, sizeof(Data)); }
  } data;

  SirlStmt()
      : parser::Node(parser::Node::Kind::Stmt) {}
};

class SirlParser : public scl::parser::Parser {
public:
  SirlParser() = default;

  ~SirlParser() override = default;

  using type = GlobalTypes;

  std::vector<parser::Node *> parse() override;

  void *allocStr();

  bool isColon(size_t offset = 0);
  bool isDoubleColon(size_t offset = 0);
  bool isDoubleColonAccess(size_t offset = 0);

  bool isHyphen(size_t offset = 0);
  bool isPtrDot(size_t offset = 0);
  bool isPrtDotAccess(size_t offset = 0);

  bool isDot(size_t offset = 0);
  bool isDotAccess(size_t offset = 0);

  bool isSemiColon(size_t offset = 0);
  bool isComma(size_t offset = 0);

  bool isOpenBrace(size_t offset = 0);
  bool isCloseBrace(size_t offset = 0);

  bool isOpenBracket(size_t offset = 0);
  bool isCloseBracket(size_t offset = 0);

  bool isOpenCurlyBrace(size_t offset = 0);
  bool isCloseCurlyBrace(size_t offset = 0);

  bool isAmpersand(size_t offset = 0);
  bool isPipe(size_t offset = 0);

  bool isPlus(size_t offset = 0);
  bool isStar(size_t offset = 0);
  bool isSlash(size_t offset = 0);
  bool isPercent(size_t offset = 0);
  bool isTilde(size_t offset = 0);
  bool isCaret(size_t offset = 0);

  bool isEqaul(size_t offset = 0);
  bool isEqualID(size_t offset = 0);

  bool isOR(size_t offset = 0);
  bool isAND(size_t offset = 0);

  bool isGreater(size_t offset = 0);
  bool isLess(size_t offset = 0);

  bool isFatArrow(size_t offset = 0);

  bool isNotEqual(size_t offset = 0);
  bool isLessEqual(size_t offset = 0);
  bool isGreaterEqual(size_t offset = 0);

  bool isCondtionType(size_t offset = 0);

  bool isAndLiteral(size_t offset = 0);
  bool isOrLiteral(size_t offset = 0);
  bool isGreaterLit(size_t offset = 0);
  bool isLessLit(size_t offset = 0);
  bool isConditionLiteral(size_t offset = 0);

  bool isIf(size_t offset = 0);
  bool isElse(size_t offset = 0);
  bool isElseIf(size_t offset = 0);
  bool isMatch(size_t offset = 0);
  bool isLoop(size_t offset = 0);
  bool isFor(size_t offset = 0);
  bool isWhile(size_t offset = 0);

  bool isEmptyBraces(size_t offset = 0);

  bool isFunction(size_t offset = 0);
  bool isFunctionDecl(size_t offset = 0);
  bool isFunctionArgList(size_t offset = 0);

  bool isIdentifier(size_t offset = 0);
  bool isString(size_t offset = 0);
  bool isChar(size_t offset = 0);
  bool isNumber(size_t offset = 0);

  bool isLiteral(size_t offset = 0);
  bool isElemLiteral(size_t offset = 0);

  bool isImport(size_t offset = 0);

  bool isOpenListSep(size_t offset = 0);
  bool isCloseListSep(size_t offset = 0);
  bool isListListeral(size_t offset = 0);

  bool isBlockBrace(size_t offset = 0);

  bool isOpenListAndLit(size_t offset = 0);
  bool isOpenBraceAndLit(size_t offset = 0);
  bool isLitAndComma(size_t offset = 0);

  bool isTypeHint(size_t offset = 0);
  bool isVariableDeclHint(size_t offset = 0);
  bool isAssignDeclHint(size_t offset = 0);

  void parseImport(SirlExpr *&imp);

  void parseTypes(char **&ids, size_t &count);

  void parseVariable(SirlExpr *&var);
  void parseAssign(SirlExpr *&expr);

  void parseIdentifier(SirlExpr *&id);
  void parseLiteral(SirlExpr *&value);
  void parseListLiteral(SirlExpr *&list);

  void parseTemplate(SirlExpr *&templt);

  void parseBinary(SirlExpr *&expr);

  void parseLogicalOr(SirlExpr *&expr);
  void parseLogicalAnd(SirlExpr *&expr);
  void parsePostfix(SirlExpr *&expr);

  void parseBitwiseOr(SirlExpr *&expr);
  void parseBitwiseXor(SirlExpr *&expr);
  void parseBitwiseAnd(SirlExpr *&expr);

  void parseEquality(SirlExpr *&expr);
  void parseComparison(SirlExpr *&expr);

  void parseAdditive(SirlExpr *&expr);
  void parseMultiplicative(SirlExpr *&expr);

  void parseUnary(SirlExpr *&expr);
  void parsePrimary(SirlExpr *&expr);

  void parseBlock(SirlStmt *&blk);
  void parseFunction(SirlStmt *&func);

  void parseCondition(SirlStmt *&cond);

  void parseIf(SirlStmt *&ifstmt);
  void parseElse(SirlStmt *&elsestm);
  void parseElseIf(SirlStmt *&elseIfStmt);

  void parseMatch(SirlStmt *&matchStmt);

  void parseLoop(SirlStmt *&loopStmt);
  void parseSimpleLoop(SirlStmt *&sloop);
  void parseWhileLoop(SirlStmt *&whileLoop);
  void parseForLoop(SirlStmt *&forLoop);

  void parseEnum(SirlStmt *&enumStmt);
  void parseStruct(SirlStmt *&structStmt);
  void parseClass(SirlStmt *&classStmt);
  void parseMacro(SirlStmt *&macro);

  void logAST();

  std::string safeStr(const char *str) const;

  size_t safeArrayLength(char **arr) const;
  size_t safeArrayLength(SirlExpr **arr) const;
  size_t safeArrayLength(SirlStmt **arr) const;

  std::string safeArrayToString(char **arr) const;
  std::string safeArrayToString(SirlExpr **arr) const;
  std::string safeArrayToString(SirlStmt **arr) const;

  std::string safeExprArrayToString(SirlExpr **arr, int indent) const;

  std::string safeStmtArrayToString(SirlStmt **arr, int indent) const;

private:
  std::string indentStr(int indent) const;

  std::string opNameToString(OPName op) const;

  std::string exprKindToString(SirlExprKind kind) const;

  std::string stmtKindToString(SirlStmtKind kind) const;

  std::string exprToString(SirlExpr *expr, int indent) const;

  std::string stmtToString(SirlStmt *stmt, int indent) const;
};

class SonParser : public scl::parser::Parser {
public:
  SonParser() = default;

  std::vector<parser::Node *> parse() override;

  void allocStr(void *&dst);
};
