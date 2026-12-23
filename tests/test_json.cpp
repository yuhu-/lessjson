/*
 * Copyright (C) 2026 Roland Jax
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <algorithm>
#include <catch2/catch_all.hpp>
#include <lessjson/json_reader.hpp>
#include <lessjson/json_writer.hpp>
#include <string>
#include <vector>

using namespace lessjson;

TEST_CASE("JSON Utils: Streaming Writer", "[utils][json]") {
  std::string result;
  auto visitor = [&](std::string_view chunk) { result.append(chunk); };

  SECTION("Object with mixed types") {
    result.clear();
    {
      JsonWriter writer(visitor);
      writer.startObject();
      writer.writeField("string", "hello \"world\"");
      writer.writeField("bool", true);
      writer.writeField("int", static_cast<int64_t>(-123));
      writer.writeField("uint", static_cast<uint64_t>(456));
      writer.writeFieldFloat("float", 12.345f, 1);
      writer.writeHexField("hex", ByteView({0xDE, 0xAD}));
      writer.endObject();
    }
    // Note: JsonWriter handles escaping internally via writeEscaped
    CAPTURE(result);
    REQUIRE(result.find("\"string\":\"hello \\\"world\\\"\"") !=
            std::string::npos);
    REQUIRE(result.find("\"bool\":true") != std::string::npos);
    REQUIRE(result.find("\"int\":-123") != std::string::npos);
    REQUIRE(result.find("\"uint\":456") != std::string::npos);
    REQUIRE(result.find("\"float\":12.3") != std::string::npos);
    REQUIRE(result.find("\"hex\":\"dead\"") != std::string::npos);
  }

  SECTION("Nested arrays and objects") {
    result.clear();
    {
      JsonWriter writer(visitor);
      writer.startObject();
      writer.appendKey("list");
      writer.startArray();
      writer.write("1");
      writer.write(",");
      writer.write("2");
      writer.endArray();
      writer.endObject();
    }
    REQUIRE(result == "{\"list\":[1,2]}");
  }

  SECTION("Deeply nested commas and delimiters") {
    result.clear();
    {
      JsonWriter writer(visitor);
      writer.startObject();
      writer.writeField("outer_val", 1);

      writer.appendKey("nested_obj");
      writer.startObject();
      writer.writeField("inner_val", 2);
      writer.endObject();

      writer.appendKey("nested_arr");
      writer.startArray();
      // Manual calls to startObject in array (simulating user loops)
      writer.startObject();
      writer.writeField("id", 1);
      writer.endObject();

      writer.startObject();
      writer.writeField("id", 2);
      writer.endObject();
      writer.endArray();

      writer.writeField("tail", 3);
      writer.endObject();
    }
    // Verify exact sequence of commas and braces
    REQUIRE(result ==
            "{\"outer_val\":1,\"nested_obj\":{\"inner_val\":2},\"nested_arr\":["
            "{\"id\":1},{\"id\":2}],\"tail\":3}");
  }

  SECTION("Deep recursion and stack safety test") {
    result.clear();
    {
      JsonWriter writer(visitor);
      // Manually trigger deep nesting
      writer.startObject();
      for (int i = 0; i < 10; ++i) {
        writer.appendKey("nest");
        writer.startObject();
      }
      writer.writeField("leaf", true);
      for (int i = 0; i < 10; ++i) {
        writer.endObject();
      }
      writer.endObject();
    }
    // Check that we didn't crash and the leaf is reachable
    REQUIRE(result.find("\"leaf\":true") != std::string::npos);
    REQUIRE(std::count(result.begin(), result.end(), '{') == 11);
    REQUIRE(std::count(result.begin(), result.end(), '}') == 11);
  }

  SECTION("Externally produced value composes correctly") {
    result.clear();
    {
      JsonWriter writer(visitor);
      writer.startObject();
      writer.writeField("a", 1);
      // Simulate a nested fetch (e.g. fetchDevices) emitting through its
      // own writer on the same visitor.
      writer.appendKey("arr");
      writer.flush();
      {
        JsonWriter inner(visitor);
        inner.startArray();
        inner.writeValue(1);
        inner.writeValue(2);
        inner.endArray();
      }
      writer.externalValue();
      writer.writeField("b", 2);
      writer.endObject();
    }
    REQUIRE(result == "{\"a\":1,\"arr\":[1,2],\"b\":2}");
  }
}

namespace {
// Reuses the stack frames freed by the writer-creating helper below, so a
// stale pointer into them faults instead of accidentally still working.
void burn_stack(int depth) {
  volatile char scratch[256];
  for (int i = 0; i < 256; ++i) scratch[i] = static_cast<char>(i);
  if (depth > 0) burn_stack(depth - 1);
}
}  // namespace

TEST_CASE("JSON Utils: Visitor owns a temporary lambda", "[utils][json]") {
  // Regression: JsonChunkVisitor must own its closure. The natural
  // one-liner binds a temporary lambda that dies at the end of the
  // construction statement, while the writer flushes later (e.g. from
  // Scope destructors) — a non-owning sink dangles here.
  auto make_writer = [](std::string& out) {
    return JsonWriter([&out](std::string_view chunk) { out.append(chunk); });
  };

  std::string result;
  {
    JsonWriter writer = make_writer(result);  // temp lambda dies here
    burn_stack(4);                            // overwrite the dead frame
    auto root = writer.objectScope();
    writer.writeField("k", "v");
  }
  REQUIRE(result == "{\"k\":\"v\"}");
}

TEST_CASE("JSON Utils: Pull-Parser Extraction", "[utils][json]") {
  std::string_view json = R"({
    "bus": { "window_us": 4500, "active": true },
    "meta": "none",
    "list": [10, 20]
  })";

  SECTION("Path-based extraction with get()") {
    JsonReader reader(json);
    REQUIRE(reader.get("bus.window_us") == JsonReader::Token::number);
    REQUIRE(reader.asNum<int>() == 4500);

    // Reset reader and search another path
    JsonReader reader2(json);
    REQUIRE(reader2.get("bus.active") == JsonReader::Token::boolean);
    REQUIRE(reader2.asBool() == true);

    JsonReader reader3(json);
    REQUIRE(reader3.get("meta") == JsonReader::Token::string);
    REQUIRE(reader3.value() == "none");
  }

  SECTION("Path-based extraction with array indexing") {
    std::string_view array_json = R"({
      "data_points": [
        {"id": 1, "value": 100},
        {"id": 2, "value": 200}
      ],
      "names": ["alpha", "beta"]
    })";

    JsonReader reader(array_json);
    REQUIRE(reader.get("data_points.0.value") == JsonReader::Token::number);
    REQUIRE(reader.asNum<int>() == 100);
  }
}

TEST_CASE("JSON Reader: Find and Reset", "[utils][json]") {
  std::string_view json = "[10, 20, 30, 40]";
  JsonReader reader(json);

  SECTION("reset() returns to the beginning") {
    REQUIRE(reader.next() == JsonReader::Token::array_start);
    REQUIRE(reader.next() == JsonReader::Token::number);
    REQUIRE(reader.asNum<int>() == 10);

    reader.reset();
    REQUIRE(reader.next() == JsonReader::Token::array_start);
    REQUIRE(reader.next() == JsonReader::Token::number);
    REQUIRE(reader.asNum<int>() == 10);
  }

  SECTION("find() searches elements in an array") {
    REQUIRE(reader.next() == JsonReader::Token::array_start);

    // Search for 30
    bool found = reader.find([](JsonReader& r) {
      // Each iteration of find rewinds to the start of the element.
      // So next() here gets the current element's token type.
      return r.next() == JsonReader::Token::number && r.asNum<int>() == 30;
    });
    REQUIRE(found);
    REQUIRE(reader.asNum<int>() == 30);

    // Search for next element (40)
    bool found_next = reader.find([](JsonReader& r) {
      return r.next() == JsonReader::Token::number && r.asNum<int>() == 40;
    });
    REQUIRE(found_next);
    REQUIRE(reader.asNum<int>() == 40);

    // Reach end
    REQUIRE(!reader.find([](JsonReader&) { return true; }));
  }

  SECTION("find() with nested objects in array") {
    std::string_view obj_array = R"([{"id":1}, {"id":2}, {"id":3}])";
    JsonReader r(obj_array);
    REQUIRE(r.next() == JsonReader::Token::array_start);

    bool found = r.find([](JsonReader& inner) {
      if (inner.next() != JsonReader::Token::object_start) return false;
      if (inner.findKey("id")) {
        inner.next();
        return inner.asNum<int>() == 2;
      }
      return false;
    });

    REQUIRE(found);
    // Reader should be positioned where the predicate left it (at the number 2)
    REQUIRE(r.asNum<int>() == 2);
    REQUIRE(r.next() == JsonReader::Token::object_end);
  }
}

TEST_CASE("JSON Reader: forEachField", "[utils][json]") {
  std::string_view json =
      R"({"a": 1, "b": [1, 2], "c": {"inner": true}, "d": 4})";
  JsonReader reader(json);
  REQUIRE(reader.next() == JsonReader::Token::object_start);

  int count = 0;
  reader.forEachField([&](std::string_view key, JsonReader& r) {
    count++;
    if (key == "a") {
      REQUIRE(r.next() == JsonReader::Token::number);
      REQUIRE(r.asNum<int>() == 1);
      return true;
    }
    if (key == "d") {
      REQUIRE(r.next() == JsonReader::Token::number);
      REQUIRE(r.asNum<int>() == 4);
      return true;
    }
    return false;  // auto-skip b and c
  });
  REQUIRE(count == 4);
  REQUIRE(reader.next() == JsonReader::Token::end);
}

TEST_CASE("JSON Utils: Pretty Printing", "[utils][json]") {
  std::string result;
  auto visitor = [&](std::string_view chunk) { result.append(chunk); };

  SECTION("Basic pretty object") {
    JsonWriter writer(visitor, true);
    writer.startObject();
    writer.writeField("a", 1);
    writer.writeField("b", true);
    writer.endObject();
    REQUIRE(result == "{\n  \"a\": 1,\n  \"b\": true\n}");
  }

  SECTION("Nested pretty structures") {
    JsonWriter writer(visitor, true);
    writer.startObject();
    writer.appendKey("list");
    writer.startArray();
    writer.writeValue(10);
    writer.endArray();
    writer.endObject();
    REQUIRE(result == "{\n  \"list\": [\n    10\n  ]\n}");
  }
}

TEST_CASE("JSON Reader: Strict Validation", "[utils][json]") {
  SECTION("Valid JSON") {
    REQUIRE(JsonReader::validate("{}"));
    REQUIRE(JsonReader::validate("[]"));
    REQUIRE(JsonReader::validate(
        R"({"key": "val", "num": 123, "arr": [1, 2, 3]})"));
    REQUIRE(JsonReader::validate(R"({"obj": {"inner": true}, "empty": []})"));
  }

  SECTION("Invalid JSON - Structural") {
    REQUIRE_FALSE(JsonReader::validate("{"));
    REQUIRE_FALSE(JsonReader::validate("}"));
    REQUIRE_FALSE(JsonReader::validate(R"({"missing": "colon" "value"})"));
    REQUIRE_FALSE(
        JsonReader::validate(R"({"extra": "comma",})"));  // Trailing comma
    REQUIRE_FALSE(JsonReader::validate(
        R"({"key": "val" "key2": "val2"})"));  // Missing comma
    REQUIRE_FALSE(
        JsonReader::validate(R"({"bad": [1, 2,})"));  // Trailing comma in array
    REQUIRE_FALSE(JsonReader::validate("[1, 2 3]"));  // Missing comma in array
  }

  SECTION("Invalid JSON - Types") {
    REQUIRE_FALSE(JsonReader::validate(R"({123: "number key"})"));
    REQUIRE_FALSE(JsonReader::validate(R"({"bad": tru})"));
  }
}

TEST_CASE("JSON Reader: Streaming Support", "[utils][json][streaming]") {
  SECTION("Basic streaming parse") {
    JsonReader reader;
    reader.feed(R"({"a": 1})");
    reader.endOfInput();

    REQUIRE(reader.next() == JsonReader::Token::object_start);
    REQUIRE(reader.next() == JsonReader::Token::key);
    REQUIRE(reader.value() == "a");
    REQUIRE(reader.next() == JsonReader::Token::number);
    REQUIRE(reader.asNum<int>() == 1);
    REQUIRE(reader.next() == JsonReader::Token::object_end);
    REQUIRE(reader.next() == JsonReader::Token::end);
  }

  SECTION("Streaming in multiple chunks") {
    JsonReader reader;
    reader.feed(R"json({"a":)json");
    REQUIRE(reader.next() == JsonReader::Token::object_start);
    REQUIRE(reader.next() == JsonReader::Token::key);
    REQUIRE(reader.value() == "a");
    REQUIRE(reader.next() == JsonReader::Token::need_more_data);

    reader.feed(R"( 1})");
    REQUIRE(reader.next() == JsonReader::Token::number);
    REQUIRE(reader.asNum<int>() == 1);
    REQUIRE(reader.next() == JsonReader::Token::object_end);
    reader.endOfInput();
    REQUIRE(reader.next() == JsonReader::Token::end);
  }

  SECTION("String split across chunks") {
    JsonReader reader;
    reader.feed(R"json({"key":"hel)json");
    REQUIRE(reader.next() == JsonReader::Token::object_start);
    REQUIRE(reader.next() == JsonReader::Token::key);
    REQUIRE(reader.value() == "key");
    REQUIRE(reader.next() == JsonReader::Token::need_more_data);

    reader.feed(R"(lo world"})");
    REQUIRE(reader.next() == JsonReader::Token::string);
    REQUIRE(reader.value() == "hello world");
    REQUIRE(reader.next() == JsonReader::Token::object_end);
    reader.endOfInput();
    REQUIRE(reader.next() == JsonReader::Token::end);
  }

  SECTION("Number split across chunks") {
    JsonReader reader;
    reader.feed(R"json({"num":123)json");
    REQUIRE(reader.next() == JsonReader::Token::object_start);
    REQUIRE(reader.next() == JsonReader::Token::key);
    REQUIRE(reader.value() == "num");
    REQUIRE(reader.next() == JsonReader::Token::need_more_data);

    reader.feed(R"(.45})");
    REQUIRE(reader.next() == JsonReader::Token::number);
    REQUIRE(reader.asNum<double>() == 123.45);
    REQUIRE(reader.next() == JsonReader::Token::object_end);
    reader.endOfInput();
    REQUIRE(reader.next() == JsonReader::Token::end);
  }

  SECTION("Keyword split across chunks") {
    JsonReader reader;
    reader.feed(R"json({"flag":tru)json");
    REQUIRE(reader.next() == JsonReader::Token::object_start);
    REQUIRE(reader.next() == JsonReader::Token::key);
    REQUIRE(reader.value() == "flag");
    REQUIRE(reader.next() == JsonReader::Token::need_more_data);

    reader.feed(R"(e})");
    REQUIRE(reader.next() == JsonReader::Token::boolean);
    REQUIRE(reader.asBool() == true);
    REQUIRE(reader.next() == JsonReader::Token::object_end);
    reader.endOfInput();
    REQUIRE(reader.next() == JsonReader::Token::end);
  }

  SECTION("Array streaming") {
    JsonReader reader;
    reader.feed(R"json([1,2,)json");
    REQUIRE(reader.next() == JsonReader::Token::array_start);
    REQUIRE(reader.next() == JsonReader::Token::number);
    REQUIRE(reader.asNum<int>() == 1);
    REQUIRE(reader.next() == JsonReader::Token::number);
    REQUIRE(reader.asNum<int>() == 2);
    REQUIRE(reader.next() == JsonReader::Token::need_more_data);

    reader.feed(R"(3])");
    REQUIRE(reader.next() == JsonReader::Token::number);
    REQUIRE(reader.asNum<int>() == 3);
    REQUIRE(reader.next() == JsonReader::Token::array_end);
    reader.endOfInput();
    REQUIRE(reader.next() == JsonReader::Token::end);
  }

  SECTION("needsMoreData and remaining") {
    JsonReader reader;
    reader.feed(R"json({"a":1)json");
    REQUIRE(reader.needsMoreData() == false);  // Has data to parse

    reader.next();  // object_start
    reader.next();  // key
    REQUIRE(reader.next() ==
            JsonReader::Token::need_more_data);  // number at buffer end
    REQUIRE(reader.needsMoreData() == true);
    REQUIRE(reader.remaining() == "1");  // Unparsed number

    reader.feed(R"(})");
    REQUIRE(reader.needsMoreData() == false);
    REQUIRE(reader.next() ==
            JsonReader::Token::number);  // Now number is complete
    REQUIRE(reader.asNum<int>() == 1);
    REQUIRE(reader.next() == JsonReader::Token::object_end);
    reader.endOfInput();
    REQUIRE(reader.next() == JsonReader::Token::end);
  }

  SECTION("Escape sequence split across chunks") {
    JsonReader reader;
    reader.feed(R"json({"s":"hel\)json");
    REQUIRE(reader.next() == JsonReader::Token::object_start);
    REQUIRE(reader.next() == JsonReader::Token::key);
    REQUIRE(reader.value() == "s");
    REQUIRE(reader.next() == JsonReader::Token::need_more_data);

    reader.feed(R"(n"})");
    REQUIRE(reader.next() == JsonReader::Token::string);
    REQUIRE(reader.value() == "hel\\n");  // Raw content: hel + backslash + n
    REQUIRE(reader.next() == JsonReader::Token::object_end);
    reader.endOfInput();
    REQUIRE(reader.next() == JsonReader::Token::end);
  }

  SECTION("Backward compatibility - constructor with string_view") {
    std::string_view json = R"({"test": 42})";
    JsonReader reader(json);

    REQUIRE(reader.next() == JsonReader::Token::object_start);
    REQUIRE(reader.next() == JsonReader::Token::key);
    REQUIRE(reader.value() == "test");
    REQUIRE(reader.next() == JsonReader::Token::number);
    REQUIRE(reader.asNum<int>() == 42);
    REQUIRE(reader.next() == JsonReader::Token::object_end);
    REQUIRE(reader.next() == JsonReader::Token::end);
  }

  SECTION("reset() clears streaming state") {
    JsonReader reader;
    reader.feed(R"json({"a":1)json");
    reader.endOfInput();
    reader.next();  // object_start
    reader.next();  // key

    reader.reset();

    REQUIRE(reader.next() == JsonReader::Token::end);  // Empty after reset
    reader.feed(R"json({"b":2)json");
    reader.endOfInput();
    REQUIRE(reader.next() == JsonReader::Token::object_start);
    REQUIRE(reader.next() == JsonReader::Token::key);
    REQUIRE(reader.value() == "b");
  }

  SECTION("Deep nesting streaming") {
    JsonReader reader;
    reader.feed(R"json({"l1":{"l2":{"l3":)json");
    // Don't call endOfInput() yet - more data could come

    REQUIRE(reader.next() == JsonReader::Token::object_start);
    REQUIRE(reader.next() == JsonReader::Token::key);
    REQUIRE(reader.value() == "l1");
    REQUIRE(reader.next() == JsonReader::Token::object_start);
    REQUIRE(reader.next() == JsonReader::Token::key);
    REQUIRE(reader.value() == "l2");
    REQUIRE(reader.next() == JsonReader::Token::object_start);
    REQUIRE(reader.next() == JsonReader::Token::key);
    REQUIRE(reader.value() == "l3");
    REQUIRE(reader.next() == JsonReader::Token::need_more_data);

    reader.endOfInput();
    REQUIRE(reader.next() ==
            JsonReader::Token::end);  // No more tokens when ended
  }
}
