/*
 * Copyright (C) 2026 Roland Jax
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include "lessjson/protocol_limits.hpp"

namespace lessjson {

/// Formats a float into a buffer with scientific/fixed switching.
/// Returns pointer to one past the last written char.
char* format_float(float value, int precision, char* buffer, std::size_t buffer_size,
                   float lower_threshold, float upper_threshold);

/// Fast ISO8601 formatter: converts ms since epoch to
/// "YYYY-MM-DDTHH:MM:SS.mmmZ". Writes into out buffer.
void format_iso8601_fast(std::uint64_t ms_since_epoch, char* out);

}  // namespace lessjson
