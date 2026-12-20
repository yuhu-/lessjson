/*
 * Copyright (C) 2026 Roland Jax
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstdint>
#include <cstddef>
#include <functional>
#include <string_view>

namespace lessjson {

/// Non-owning view over a contiguous byte range.
class ByteView {
 public:
  constexpr ByteView() : data_(nullptr), size_(0) {}
  constexpr ByteView(const uint8_t* data, std::size_t size) : data_(data), size_(size) {}

  constexpr const uint8_t* data() const { return data_; }
  constexpr std::size_t size() const { return size_; }
  constexpr bool empty() const { return size_ == 0; }

 private:
  const uint8_t* data_;
  std::size_t size_;
};

/// Chunk sink used by JsonWriter for streaming output.
using JsonChunkVisitor = std::function<void(std::string_view chunk)>;

}  // namespace lessjson
