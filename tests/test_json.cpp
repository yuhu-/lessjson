#include <catch2/catch_all.hpp>
#include <lessjson/json_reader.hpp>
#include <lessjson/json_writer.hpp>
#include <string>
#include <string_view>
#include <vector>

TEST_CASE("lessjson skeleton compiles and links", "[lessjson][smoke]") {
  std::string result;
  auto visitor = [](std::string_view chunk) { (void)chunk; };

  // Writer construction and basic lifecycle
  lessjson::JsonWriter writer(visitor);
  writer.start_object();
  writer.end_object();

  // Reader with string_view input
  std::string_view json = R"({"key":"val"})";
  lessjson::JsonReader reader(json);

  // Stub returns end token - verifies construction + linkage only
  REQUIRE(reader.next() == lessjson::JsonReader::Token::end);
  REQUIRE(reader.value() == std::string_view{});
}

TEST_CASE("lessjson fixed-buffer reader constructor", "[lessjson][smoke]") {
  char buf[64] = {};
  lessjson::JsonReader reader(buf, sizeof(buf));
  REQUIRE(reader.next() == lessjson::JsonReader::Token::end);
}

TEST_CASE("lessjson writer scope RAII", "[lessjson][smoke]") {
  std::string result;
  auto visitor = [&](std::string_view chunk) { result.append(chunk); };

  lessjson::JsonWriter writer(visitor);
  {
    auto scope = writer.object_scope();
    (void)scope;
  }
  REQUIRE(result.empty());  // stub writer emits nothing
}
