/*
 * Copyright (C) 2026 Roland Jax
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace lessjson {

namespace detail {
/**
 * SFINAE helper to detect a contiguous byte range (vector, array, ByteView).
 * Declared before ByteView: the generic constructor below is constrained on it.
 */
template <typename T, typename = void>
struct is_byte_range : std::false_type {};

template <typename T>
struct is_byte_range<T, std::void_t<decltype(std::data(std::declval<T&>())),
                                    decltype(std::size(std::declval<T&>()))>>
    : std::is_same<std::decay_t<decltype(*std::data(std::declval<T&>()))>,
                   uint8_t> {};
}  // namespace detail

/// A lightweight, non-owning view of a byte sequence.
/// Similar to std::string_view but for uint8_t.
struct ByteView {
  constexpr ByteView() = default;
  constexpr ByteView(const uint8_t* data, std::size_t size)
      : data_(data), size_(size) {}

  // cppcheck-suppress noExplicitConstructor
  ByteView(const std::vector<uint8_t>& v) : data_(v.data()), size_(v.size()) {}

  /// Implicit conversion from any contiguous byte range (vector, array,
  /// another library's byte view, ...). Keeps call sites conversion-free.
  template <typename T,
            typename = std::enable_if_t<detail::is_byte_range<T>::value>>
  ByteView(const T& r) : data_(std::data(r)), size_(std::size(r)) {}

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

/**
 * @brief Non-owning, allocation-free reference to a callable.
 *
 * Holds a pointer to the callable plus a static invoker function — no heap,
 * no type-erasure buffer (llvm::FunctionRef pattern). The referenced callable
 * must outlive this FunctionRef: bind only to objects whose lifetime covers
 * every use (a lambda passed into a synchronous call is the typical case).
 */
template <typename Sig>
class FunctionRef;

template <typename R, typename... Args>
class FunctionRef<R(Args...)> {
 public:
  FunctionRef() noexcept = default;

  template <typename F,
            typename = std::enable_if_t<
                !std::is_same<std::decay_t<F>, FunctionRef>::value &&
                std::is_invocable_r_v<R, F, Args...>>>
  // NOLINTNEXTLINE(google-explicit-constructor) — implicit by design
  FunctionRef(F&& f) noexcept
      : obj_(static_cast<void*>(
            const_cast<std::remove_reference_t<F>*>(std::addressof(f)))),
        invoke_([](void* o, Args... args) -> R {
          return (*reinterpret_cast<std::remove_reference_t<F>*>(o))(
              std::forward<Args>(args)...);
        }) {}

  R operator()(Args... args) const {
    return invoke_(obj_, std::forward<Args>(args)...);
  }

  /// True when bound to a callable (a default-constructed FunctionRef is
  /// empty).
  explicit operator bool() const noexcept { return invoke_ != nullptr; }

 private:
  void* obj_ = nullptr;
  R (*invoke_)(void*, Args...) = nullptr;
};

/// Chunk sink used by JsonWriter for streaming output.
using JsonChunkVisitor = FunctionRef<void(std::string_view chunk)>;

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

}  // namespace detail

}  // namespace lessjson
