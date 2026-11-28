// src/sirlc.hpp

// Constains all sirlc includes used my src/main.cpp

#pragma once

#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"
#include "utils/log.hpp"
#include <cstring>
#include <string>

// ========================================
// Operating System
// ========================================

#if defined(__android__)
#define OS "Android"

#elif defined(_WIN32)
#define OS "Windows"

#elif defined(__APPLE__)
#define OS "macOS"

#elif defined(__linux__)
#define OS "Linux"

#else
#define OS "Unknown OS"
#endif

// ========================================
// Architecture
// ========================================

#if defined(__x86_64__) || defined(_M_X64)
#define ARCH "x86_64"

#elif defined(__aarch64__) || defined(_M_ARM64)
#define ARCH "aarch64"

#elif defined(__i386__) || defined(_M_IX86)
#define ARCH "x86"

#elif defined(__arm__) || defined(_M_ARM)
#define ARCH "aarch"

#elif defined(__riscv)
#define ARCH "RISC-V"

#else
#define ARCH "Unknown Arch"
#endif

// ========================================
// Bitness
// ========================================

#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) ||        defined(_M_X64) || defined(_M_ARM64)

#define BITS "64-bit"

#else
#define BITS "32-bit"
#endif

// ========================================
// Compiler Information
// ========================================

inline constexpr const char *version = "0.0.0-alpha";

inline constexpr const char *os = OS;
inline constexpr const char *arch = ARCH;
inline constexpr const char *bits = BITS;

inline bool archH(std::string arch) { return false; }

class SIRLC {
  std::string path;

public:
  SIRLC() = default;
  SIRLC(std::string _path) : path(_path) {}

  int run() {
      SirlLexer lexer = SirlLexer(path);
      SirlParser parser = SirlParser();
      parser.setTokens(lexer.tokenize());
      
      parser.parse();
      parser.logAST();
    return 0;
}

  void outputLex() {}

  void outputLexFile(std::string out) {}

  void formatSON() {}

  void outputParser() {}

  void outputParserFile() {}

  int genExec() { return 1; }
};
