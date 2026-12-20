/*
 * Copyright (C) 2026 Roland Jax
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "lessjson/json_writer.hpp"

namespace lessjson {

JsonWriter::Scope::Scope(JsonWriter& writer, Type type) : writer_(writer), type_(type) {}
JsonWriter::Scope::~Scope() {}

JsonWriter::JsonWriter(JsonChunkVisitor visitor, bool pretty) {}

JsonWriter::~JsonWriter() {}

JsonWriter::Scope JsonWriter::object_scope() { return Scope(*this, Scope::object); }
JsonWriter::Scope JsonWriter::array_scope() { return Scope(*this, Scope::array); }
JsonWriter::Scope JsonWriter::object_scope(std::string_view key) { return Scope(*this, Scope::object); }
JsonWriter::Scope JsonWriter::array_scope(std::string_view key) { return Scope(*this, Scope::array); }

void JsonWriter::write(std::string_view s) {}
void JsonWriter::flush() {}
void JsonWriter::external_value() {}
void JsonWriter::start_object() {}
void JsonWriter::end_object() {}
void JsonWriter::start_array() {}
void JsonWriter::end_array() {}
void JsonWriter::append_key(std::string_view key) {}
void JsonWriter::write_escaped(std::string_view s) {}

void JsonWriter::write_value(std::monostate) {}
void JsonWriter::write_value(std::string_view val) {}
void JsonWriter::write_value_float(float val, int precision) {}
void JsonWriter::write_hex_value(ByteView data) {}
void JsonWriter::write_raw(std::string_view s) {}
void JsonWriter::write_field(std::string_view key, std::string_view val) {}
void JsonWriter::write_field(std::string_view key, const char* val) {}
void JsonWriter::write_field_float(std::string_view key, float val, int precision) {}
void JsonWriter::write_hex_field(std::string_view key, ByteView data) {}
void JsonWriter::write_timestamp_field(std::string_view key, std::uint64_t ms) {}

}  // namespace lessjson
