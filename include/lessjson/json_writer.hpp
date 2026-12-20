/*
 * Copyright (C) 2026 Roland Jax
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cassert>
#include <charconv>
#include <cstring>
#include <functional>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

#include "lessjson/protocol_limits.hpp"
#include "lessjson/types.hpp"

namespace lessjson {

class JsonWriter {
 public:
  class Scope {
   public:
    enum Type { object, array };

    Scope(JsonWriter& writer, Type type);
    ~Scope();
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

   private:
    JsonWriter& writer_;
    Type type_;
  };

  explicit JsonWriter(JsonChunkVisitor visitor, bool pretty = false);
  ~JsonWriter();

  Scope object_scope();
  Scope array_scope();
  Scope object_scope(std::string_view key);
  Scope array_scope(std::string_view key);

  void write(std::string_view s);
  void flush();

  void external_value();
  void start_object();
  void end_object();
  void start_array();
  void end_array();
  void append_key(std::string_view key);
  void write_escaped(std::string_view s);

  void write_value(std::monostate);
  template <typename... Ts>
  void write_value(const std::variant<Ts...>& val);
  void write_value(std::string_view val);
  void write_value(float val);
  template <typename T>
  void write_value(T val);

  void write_value_float(float val, int precision = 2);
  void write_hex_value(ByteView data);

  void write_raw(std::string_view s);
  void write_field(std::string_view key, std::string_view val);
  template <typename... Ts>
  void write_field(std::string_view key, const std::variant<Ts...>& val);
  void write_field(std::string_view key, const char* val);
  void write_field(bool key_val, std::string_view key);
  template <typename T>
  void write_field(std::string_view key, T val);
  void write_field_float(std::string_view key, float val, int precision = 2);
  void write_hex_field(std::string_view key, ByteView data);
  void write_field_hex(std::string_view key, ByteView data);
  void write_timestamp_field(std::string_view key, std::uint64_t ms);

  bool is_first() const { return first_; }

 private:
  JsonChunkVisitor visitor_;
  char buffer_[JsonLimits::writer_buffer_size];
  std::size_t pos_ = 0;
  bool first_ = true;
  bool pretty_ = false;
  int indent_level_ = 0;
  bool after_key_ = false;

  void before_value();
  void after_value();
  void write_indent();
};

}  // namespace lessjson
