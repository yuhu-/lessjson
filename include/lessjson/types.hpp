/*
 * Copyright (C) 2026 Roland Jax
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

namespace lessjson {

/// A lightweight, non-owning view of a byte sequence.
/// Similar to std::string_view but for uint8_t.
struct ByteView {
  constexpr ByteView() = default;
  constexpr ByteView(const uint8_t* data, std::size_t size)
      : data_(data), size_(size) {}

  // cppcheck-suppress noExplicitConstructor
  ByteView(const std::vector<uint8_t>& v) : data_(v.data()), size_(v.size()) {}

  constexpr const uint8_t* begin() const noexcept { return data_; }
  constexpr const uint8_t* end() const noexcept { return data_ + size_; }

  constexpr const uint8_t* data() const noexcept { return data_; }

  constexpr std::size_t size() const noexcept { return size_; }
  constexpr bool empty() const noexcept { return size_ == 0; }

  constexpr uint8_t operator[](std::size_t i) const { return data_[i]; }

  bool operator==(ByteView other) const {
    if (this == &other) return true;
    if (size_ != other.size_) return false;
    return size_ == 0 || std::memcmp(data_, other.data_, size_) == 0;
  }
  bool operator!=(ByteView other) const { return !(*this == other); }

 private:
  const uint8_t* data_ = nullptr;
  std::size_t size_ = 0;
};

/// Chunk sink used by JsonWriter for streaming output.
using JsonChunkVisitor = std::function<void(std::string_view chunk)>;

class JsonWriter;  // Forward declaration for has_to_json trait

namespace detail {
/**
 * SFINAE helper to detect if a type has a toJson method.
 */
template <typename T, typename = void>
struct has_to_json : std::false_type {};

template <typename T>
struct has_to_json<T, std::void_t<decltype(std::declval<T>().toJson(
                          std::declval<JsonWriter&>()))>> : std::true_type {};

/**
 * SFINAE helper to detect a contiguous byte range (vector, array, ByteView).
 */
template <typename T, typename = void>
struct is_byte_range : std::false_type {};

template <typename T>
struct is_byte_range<T, std::void_t<decltype(std::data(std::declval<T&>())),
                                    decltype(std::size(std::declval<T&>()))>>
    : std::is_same<std::decay_t<decltype(*std::data(std::declval<T&>()))>,
                   uint8_t> {};

}  // namespace detail

}  // namespace lessjson
