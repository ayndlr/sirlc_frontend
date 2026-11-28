// utils/file.hpp

#pragma once
#include "log.hpp"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

class FileSys {
public:
  bool static is_open(std::fstream *file) { return file && file->is_open(); }

  bool static exist(std::string path, std::string &type) {
    // 🔐 FIX: type must be reference (you were losing data before)
    try {
      if (std::filesystem::is_directory(path)) {
        type = "dir";
        return true;
      }

      if (std::filesystem::exists(path)) {
        type = "file";
        return true;
      }

      type = "none";
      return false;

    } catch (const std::filesystem::filesystem_error &e) {
      Log::write(LogType::Critical,
                 std::string("Filesystem error: ") + e.what());
      type = "error";
      return false;
    }
  }

  std::fstream static write_buff(std::string path, std::string_view src) {
    std::fstream file(path, std::ios::out | std::ios::trunc);

    if (!file.is_open()) {
      Log::write(LogType::Critical, "Cannot open file for writing: " + path);
      return std::fstream(); // 🔐 safe empty stream
    }

    file << src;

    if (file.fail()) {
      Log::write(LogType::Critical, "Failed writing to file: " + path);
    }

    file.flush();
    return file; // ok to return by value (moved)
  }

  static std::fstream read_buff(const std::string &path,  std::string &src) {
    std::fstream file(path, std::ios::in | std::ios::binary);

    if (!file.is_open()) {
      Log::write(LogType::Critical, "Cannot open file for reading: " + path);

      src.clear(); // 🔐 guarantee no garbage state
      return std::fstream();
    }

    // 🔐 SAFE READ (no iterator UB if file is bad state)
    try {
      src.assign(std::istreambuf_iterator<char>(file),
                 std::istreambuf_iterator<char>());
    } catch (const std::exception &e) {
      Log::write(LogType::Critical, std::string("Read error: ") + e.what());
      src.clear();
    }

    if (file.bad()) {
      Log::write(LogType::Critical, "File stream corruption detected: " + path);
      src.clear();
    }

    return file;
  }

  void static watch_file() {
    // TODO: safe watcher (future)
  }

  void static watch_dirs() {
    // TODO: safe watcher (future)
  }
};
