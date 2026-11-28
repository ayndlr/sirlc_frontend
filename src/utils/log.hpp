// utils/log.hpp
#pragma once
#include <iostream>
#include <string>
#include <vector>

enum class LogType { Warning, Error, Critical, Success, Hint, General };

enum class LogMode { Line, Inline };

struct Diagnostic {
  std::string stage = "compiling";
  size_t line = 0;
  size_t column = 0;
  std::string msg = "";
  size_t code = 0;
};

struct LogEntry {
  LogType type;
  Diagnostic diag = {};
  std::string message;
  LogMode mode;
};

class Log {
private:
  static inline std::vector<LogEntry> buffer;

  // 🔐 SAFETY: prevent memory explosion
  static constexpr size_t MAX_BUFFER = 1000;

  static constexpr const char *red = "\033[31m";
  static constexpr const char *yellow = "\033[33m";
  static constexpr const char *green = "\033[32m";
  static constexpr const char *blue = "\033[34m";
  static constexpr const char *reset = "\033[0m";

  static const char *colorOf(LogType type) {
    switch (type) {
    case LogType::Warning:
      return yellow;
    case LogType::Error:
      return red;
    case LogType::Critical:
      return red;
    case LogType::Success:
      return green;
    case LogType::Hint:
      return blue;
    case LogType::General:
      return reset;
    }
    return reset;
  }

  static std::string prefixOf(LogType type) {
    switch (type) {
    case LogType::Warning:
      return "[!] warning: ";
    case LogType::Error:
      return "[x] error: ";
    case LogType::Critical:
      return "[!!] critical: ";
    case LogType::Success:
      return "[+] success: ";
    case LogType::Hint:
      return "[i] hint: ";
    case LogType::General:
      return "";
    }
    return "";
  }

public:
  static void push(LogType type, const std::string &msg,
                   LogMode mode = LogMode::Line) {

    if (buffer.size() >= MAX_BUFFER) {
      buffer.erase(buffer.begin()); // 🔐 ring-buffer behavior
    }

    buffer.push_back({type, {}, msg, mode});
  }

  static void push(LogType type, const Diagnostic &diag, const std::string &msg,
                   LogMode mode = LogMode::Line) {

    if (buffer.size() >= MAX_BUFFER) {
      buffer.erase(buffer.begin());
    }

    buffer.push_back({type, diag, msg, mode});
  }

  static void write(LogType type, std::string_view msg,
                    LogMode mode = LogMode::Line) {

    if (colorOf(type) == red) {
      std::cerr << colorOf(type) << prefixOf(type) << reset << msg;
    } else {
      std::cout << colorOf(type) << prefixOf(type) << reset << msg;
    }
    if (mode == LogMode::Line)
      std::cout << '\n';

    std::cout.flush();
  }

  static void flush(bool clearAfter = true) {

    for (const auto &l : buffer) {

      std::cout << colorOf(l.type) << prefixOf(l.type) << reset << l.diag.stage

                << " stage error: " << l.diag.msg << " at line: " << l.diag.line
                << " column: " << l.diag.column << " " << l.message;

      if (l.mode == LogMode::Line)
        std::cout << '\n';
    }

    std::cout.flush();

    if (clearAfter)
      buffer.clear();
  }

  static const std::vector<LogEntry> &getBuffer() { return buffer; }

  static void clear() { buffer.clear(); }
};
