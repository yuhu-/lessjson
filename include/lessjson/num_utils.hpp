/*
 * Copyright (C) 2026 Roland Jax
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <optional>
#include <string_view>

#include "lessjson/protocol_limits.hpp"

namespace lessjson {

/// Lenient string-to-number converter. Stops at first non-numeric char,
/// returns 0 on error. Zero-allocation.
template <typename T>
T to_num(std::string_view s);

/// Strict string-to-number converter. Returns std::nullopt unless the
/// entire string is consumed as a valid number. Zero-allocation.
template <typename T>
std::optional<T> to_num_strict(std::string_view s);

}  // namespace lessjson
