/*
 * Copyright (C) 2026 Roland Jax
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "lessjson/protocol_limits.hpp"
#include "lessjson/types.hpp"

namespace lessjson {

/**
 * @brief Minimal zero-allocation Pull-Parser for JSON.
 * Operates directly on a string_view and provides tokens.
 */
class JsonReader {
 public:
  enum class Token {
    end,
    object_start,
    object_end,
    array_start,
    array_end,
    key,
    string,
    number,
    boolean,
    null,
    error,
    need_more_data
  };

  JsonReader();
  explicit JsonReader(std::string_view json);
  JsonReader(char* buffer, std::size_t size);

  void reset();
  Token next();
  std::string_view value() const { return value_; }
  std::string_view raw_value();
  bool find_key(std::string_view target_key);

  template <typename Predicate>
  bool find(Predicate pred);

  template <typename Func>
  void for_each_field(Func func);

  void skip_value();
  void skip_composite(Token start_token);

  static bool validate(std::string_view json);

  Token get(std::string_view path);

  template <typename T>
  T as_num() const;

  template <typename T>
  std::optional<T> as_num_strict() const;

  bool as_bool() const { return value_ == "true"; }

  void feed(std::string_view chunk);
  void end_of_input();
  bool needs_more_data() const { return need_more_data_; }
  std::string_view remaining() const { return json_.substr(pos_); }

 private:
  std::string_view json_;
  std::string_view value_;
  std::size_t pos_ = 0;
  std::string buffer_;
  std::string_view fixed_buffer_;
  std::size_t buffer_pos_ = 0;
  bool ended_ = false;
  bool need_more_data_ = false;
  bool streaming_mode_ = false;
  std::size_t raw_value_start_ = 0;
  bool raw_value_in_progress_ = false;
  bool skip_to_closing_in_string_ = false;
  int skip_to_closing_depth_ = 1;

  void skip_whitespace();
  void skip_to_closing();
  std::string_view read_string();
  static std::optional<std::size_t> parse_index(std::string_view s);
};

}  // namespace lessjson
