/*
 * Copyright (C) 2026 Roland Jax
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "lessjson/json_reader.hpp"

namespace lessjson {

JsonReader::JsonReader() {}
JsonReader::JsonReader(std::string_view json) {}
JsonReader::JsonReader(char* buffer, std::size_t size) {}

void JsonReader::reset() {}
JsonReader::Token JsonReader::next() { return Token::end; }
std::string_view JsonReader::raw_value() { return {}; }
bool JsonReader::find_key(std::string_view target_key) { return false; }
void JsonReader::skip_value() {}
void JsonReader::skip_composite(Token start_token) {}
bool JsonReader::validate(std::string_view json) { return false; }
JsonReader::Token JsonReader::get(std::string_view path) { return Token::error; }
void JsonReader::feed(std::string_view chunk) {}
void JsonReader::end_of_input() {}

}  // namespace lessjson
