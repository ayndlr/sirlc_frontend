// src/scl/parser.hpp
#pragma once

#include "lexer.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include <utility>
#include <vector>

namespace parser {

struct Arena {
  struct Chunk {
    uint8_t *memory = nullptr;
    size_t capacity = 0;
    size_t offset = 0;

    explicit Chunk(size_t size)
        : memory(static_cast<uint8_t *>(std::malloc(size))), capacity(size) {

      if (!memory)
        throw std::bad_alloc();
    }

    ~Chunk() { std::free(memory); }

    Chunk(const Chunk &) = delete;
    Chunk &operator=(const Chunk &) = delete;

    Chunk(Chunk &&other) noexcept
        : memory(other.memory), capacity(other.capacity), offset(other.offset) {

      other.memory = nullptr;
      other.capacity = 0;
      other.offset = 0;
    }

    Chunk &operator=(Chunk &&other) noexcept {
      if (this != &other) {
        std::free(memory);

        memory = other.memory;
        capacity = other.capacity;
        offset = other.offset;

        other.memory = nullptr;
        other.capacity = 0;
        other.offset = 0;
      }

      return *this;
    }
  };

  std::vector<Chunk> chunks;
  size_t chunk_size = 0;
  size_t total_used = 0;

  explicit Arena(size_t initial_size = 4 * 1024 * 1024)
      : chunk_size(initial_size ? initial_size : 1) {

    chunks.emplace_back(chunk_size);
  }

  ~Arena() = default;

  Arena(const Arena &) = delete;
  Arena &operator=(const Arena &) = delete;

  Arena(Arena &&other) noexcept
      : chunks(std::move(other.chunks)), chunk_size(other.chunk_size),
        total_used(other.total_used) {

    other.total_used = 0;
  }

  Arena &operator=(Arena &&other) noexcept {
    if (this != &other) {
      chunks = std::move(other.chunks);
      chunk_size = other.chunk_size;
      total_used = other.total_used;

      other.total_used = 0;
    }

    return *this;
  }

  void *alloc(size_t size, size_t alignment = alignof(std::max_align_t)) {

    if (size == 0)
      return nullptr;

    Chunk &chunk = chunks.back();

    size_t aligned = (chunk.offset + alignment - 1) & ~(alignment - 1);

    if (aligned > chunk.capacity || size > chunk.capacity - aligned) {

      size_t new_size = chunk_size;

      if (size + alignment > new_size)
        new_size = size + alignment;

      chunks.emplace_back(new_size);

      Chunk &new_chunk = chunks.back();

      size_t new_aligned =
          (new_chunk.offset + alignment - 1) & ~(alignment - 1);

      new_chunk.offset = new_aligned + size;

      total_used += size;

      return new_chunk.memory + new_aligned;
    }

    void *result = chunk.memory + aligned;

    chunk.offset = aligned + size;

    total_used += size;

    return result;
  }

  template <typename T> T *alloc() {
    return static_cast<T *>(alloc(sizeof(T), alignof(T)));
  }

  void reset() {
    if (chunks.empty())
      return;

    chunks[0].offset = 0;

    for (size_t i = 1; i < chunks.size(); ++i)
      chunks[i].offset = 0;

    if (chunks.size() > 1)
      chunks.erase(chunks.begin() + 1, chunks.end());

    total_used = 0;
  }

  size_t used() const { return total_used; }

  size_t chunkCount() const { return chunks.size(); }
};

struct Node {
  enum class Kind { Expr, Stmt };

  Kind kind;

protected:
  explicit Node(Kind nodeKind) : kind(nodeKind) {}
};

class Parser {
public:
  std::vector<lexer::Token> tokens;

  size_t current = 0;

  std::vector<Node *> ast;

  Arena arena;

  Parser() = default;

  virtual ~Parser() = default;

  virtual std::vector<Node *> parse() = 0;

  void setTokens(std::vector<lexer::Token> t) {
    tokens = std::move(t);
    current = 0;
    ast.clear();
  }

  const std::vector<lexer::Token> &getToken() const { return tokens; }

  bool isAtEnd() const { return current >= tokens.size(); }

  bool isAtStart() const { return current == 0; }

  const lexer::Token &peekRef(size_t offset = 0) const {
    static const lexer::Token eofToken{
        lexer::TokenType::Invalid, "", 1, 1, 0, 0, false, ""};

    size_t pos = current + offset;

    if (pos >= tokens.size())
      return eofToken;

    return tokens[pos];
  }

  lexer::Token peek(size_t offset = 0) const { return peekRef(offset); }

  lexer::Token previos(size_t offset = 1) const {
    if (tokens.empty())
      return lexer::Token{};

    if (current <= offset)
      return tokens[0];

    return tokens[current - offset];
  }

  bool check(const char *lexeme, size_t offset = 0) const {

    return peekRef(offset).lexeme == lexeme;
  }

  bool check(lexer::TokenType type, size_t offset = 0) const {

    return peekRef(offset).ttype == type;
  }

  bool checkError(size_t offset = 0) const { return peekRef(offset).isError; }

  void advance(size_t offset = 1) {
    if (offset == 0)
      return;

    if (current >= tokens.size()) {
      current = tokens.size();
      return;
    }

    if (offset > tokens.size() - current)
      current = tokens.size();
    else
      current += offset;
  }
};

} // namespace parser
