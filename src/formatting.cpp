/*
 * Copyright (C) 2026 Roland Jax
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "lessjson/formatting.hpp"

namespace lessjson {

char* format_float(float value, int precision, char* buffer, std::size_t buffer_size,
                   float lower_threshold, float upper_threshold) {
  return buffer;
}

void format_iso8601_fast(std::uint64_t ms_since_epoch, char* out) {}

}  // namespace lessjson
