/********************************************************************************
 * Copyright (c) 2026 Contributors to the Eclipse Foundation
 *
 * See the NOTICE file(s) distributed with this work for additional
 * information regarding copyright ownership.
 *
 * This program and the accompanying materials are made available under the
 * terms of the Apache License Version 2.0 which is available at
 * https://www.apache.org/licenses/LICENSE-2.0
 *
 * SPDX-License-Identifier: Apache-2.0
 ********************************************************************************/
/// @file
/// @brief  Contains tests concerning the parsing of strings.

#include "score/json/internal/parser/structure_parser.h"

#include "gtest/gtest.h"
#include "score/json/error.h"
#include "score/json/internal/parser/json_data.h"
#include "score/json/internal/parser/structure_parser_stub.h"
#include <optional>
#include <string>
#include <vector>

namespace score::json::internal::parser
{
namespace
{

using Strings = std::vector<std::string>;

class DynamicStringParser final : public StructureParserStub
{
  public:
    using StructureParserStub::StructureParserStub;

    Strings strings;
    Strings keys;

  private:
    auto OnString(CStringView str) noexcept -> ParserResult override
    {
        this->strings.push_back(std::string(str));
        return ParserState::kRunning;
    }

    auto OnKey(CStringView key) noexcept -> ParserResult override
    {
        this->keys.push_back(std::string(key));
        return ParserState::kRunning;
    }
};

class ErrorStringParser final : public StructureParserStub
{
  public:
    using StructureParserStub::StructureParserStub;

  private:
    auto OnString(CStringView) noexcept -> ParserResult override
    {
        return score::MakeUnexpected(Error::kParsingError, "OnString called.");
    }
};

/// Parses a document that consists of a single string and returns the decoded value.
auto ParseString(const std::string_view json) -> std::optional<std::string>
{
    JsonData data{json};
    DynamicStringParser parser{data};
    if (!parser.Parse().has_value() || (parser.strings.size() != 1U))
    {
        return std::nullopt;
    }
    return parser.strings.front();
}

}  // namespace

/// Test that string callbacks are called for a string array.
/// @trace           CREQ-Json-EventCallbacks
TEST(StructureParserStringTest, CallsOnStringForEachStringInArray)
{
    JsonData data{std::string_view{R"(["hello","world"])"}};
    DynamicStringParser parser{data};
    ASSERT_TRUE(parser.Parse().has_value());
    EXPECT_EQ(parser.strings, (Strings{"hello", "world"}));
}

/// Tests that when the overridden OnString method returns an error, that error is propagated.
/// @trace           score::json::internal::parser::StructureParser::ParseUnescapedString
TEST(StructureParserStringTest, PropagatesOnStringError)
{
    JsonData doc{std::string_view{R"("SomeString")"}};
    ErrorStringParser parser{doc};

    const auto parser_result{parser.Parse()};
    ASSERT_FALSE(parser_result.has_value());
    ASSERT_EQ(parser_result.error(), Error::kParsingError);
    ASSERT_EQ(parser_result.error().UserMessage(), std::string_view{"OnString called."});
}

/// Tests that the two-character JSON string escapes are decoded before the string callback.
TEST(StructureParserStringTest, DecodesTwoCharacterEscapes)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__string_decoding");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("Description", "Check that standard JSON string escapes are decoded before the callback.");

    const auto parsed{ParseString(R"("\"\\\/\b\f\n\r\t")")};
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed.value(), (std::string{"\"\\/\b\f\n\r\t"}));
}

/// Tests that Unicode escapes are decoded into UTF-8, for every UTF-8 sequence length.
TEST(StructureParserStringTest, DecodesUnicodeEscapesToUtf8)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__string_decoding");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("Description", "Check that Unicode escapes are decoded into UTF-8 for every sequence length.");

    // One byte: the control characters, the quotation mark and the reverse solidus.
    const auto single_byte{ParseString(R"("\u0001\u001f\u0022\u005C")")};
    ASSERT_TRUE(single_byte.has_value());
    EXPECT_EQ(single_byte.value(), (std::string{"\x01\x1F\"\\"}));

    // Two bytes: U+00E4 LATIN SMALL LETTER A WITH DIAERESIS.
    const auto two_bytes{ParseString(R"("\u00e4")")};
    ASSERT_TRUE(two_bytes.has_value());
    EXPECT_EQ(two_bytes.value(), (std::string{"\xC3\xA4"}));

    // Three bytes: U+20AC EURO SIGN.
    const auto three_bytes{ParseString(R"("\u20AC")")};
    ASSERT_TRUE(three_bytes.has_value());
    EXPECT_EQ(three_bytes.value(), (std::string{"\xE2\x82\xAC"}));

    // Four bytes: U+1F600 GRINNING FACE, escaped as a UTF-16 surrogate pair.
    const auto four_bytes{ParseString(R"("\ud83d\ude00")")};
    ASSERT_TRUE(four_bytes.has_value());
    EXPECT_EQ(four_bytes.value(), (std::string{"\xF0\x9F\x98\x80"}));
}

/// Tests Unicode escapes in context, including boundary values and non-recursive decoding.
TEST(StructureParserStringTest, DecodesUnicodeEscapesAtUtf8LengthBoundaries)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__string_decoding");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("Description",
                   "Check Unicode escapes within strings at the UTF-8 sequence length and code point range "
                   "boundaries, and ensure decoded backslashes are not reprocessed.");

    const auto control_character{ParseString(R"("a\u0001z")")};
    ASSERT_TRUE(control_character.has_value());
    EXPECT_EQ(control_character.value(), (std::string{"a\x01z"}));

    // U+0000 is decoded into an embedded null character, the string keeps its full length.
    const auto null_character{ParseString(R"("a\u0000z")")};
    ASSERT_TRUE(null_character.has_value());
    EXPECT_EQ(null_character.value(), (std::string{"a\0z", 3U}));

    const auto mixed_escapes{ParseString(R"("\u0041\n\u0042")")};
    ASSERT_TRUE(mixed_escapes.has_value());
    EXPECT_EQ(mixed_escapes.value(), (std::string{"A\nB"}));

    const auto escaped_backslash{ParseString(R"("\u005Cu0041")")};
    ASSERT_TRUE(escaped_backslash.has_value());
    EXPECT_EQ(escaped_backslash.value(), std::string{"\\u0041"});

    // U+007F is the last code point that UTF-8 encodes in a single byte, U+0080 the first one that needs two.
    const auto single_byte_boundary{ParseString(R"("\u007f")")};
    ASSERT_TRUE(single_byte_boundary.has_value());
    EXPECT_EQ(single_byte_boundary.value(), std::string{"\x7f"});

    const auto two_byte_boundary{ParseString(R"("\u0080")")};
    ASSERT_TRUE(two_byte_boundary.has_value());
    EXPECT_EQ(two_byte_boundary.value(), (std::string{"\xC2\x80"}));

    // U+07FF is the last code point that UTF-8 encodes in two bytes, U+0800 the first one that needs three.
    const auto last_two_byte{ParseString(R"("\u07ff")")};
    ASSERT_TRUE(last_two_byte.has_value());
    EXPECT_EQ(last_two_byte.value(), (std::string{"\xDF\xBF"}));

    const auto first_three_byte{ParseString(R"("\u0800")")};
    ASSERT_TRUE(first_three_byte.has_value());
    EXPECT_EQ(first_three_byte.value(), (std::string{"\xE0\xA0\x80"}));

    // U+FFFF is the last code point that UTF-8 encodes in three bytes and the last one without a surrogate pair.
    const auto last_three_byte{ParseString(R"("\uffff")")};
    ASSERT_TRUE(last_three_byte.has_value());
    EXPECT_EQ(last_three_byte.value(), (std::string{"\xEF\xBF\xBF"}));

    // U+10000 is the first code point that needs a surrogate pair and four UTF-8 bytes.
    const auto first_four_byte{ParseString(R"("\ud800\udc00")")};
    ASSERT_TRUE(first_four_byte.has_value());
    EXPECT_EQ(first_four_byte.value(), (std::string{"\xF0\x90\x80\x80"}));

    // U+10FFFF is the last Unicode code point.
    const auto last_four_byte{ParseString(R"("\udbff\udfff")")};
    ASSERT_TRUE(last_four_byte.has_value());
    EXPECT_EQ(last_four_byte.value(), (std::string{"\xF4\x8F\xBF\xBF"}));
}

/// Tests that a Unicode escape is decoded when it appears in an object key.
TEST(StructureParserStringTest, DecodesUnicodeEscapeInKey)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__string_decoding");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("Description", "Check that a required control-character escape in an object key is decoded.");

    JsonData data{std::string_view{R"({"a\u001eb":"v"})"}};
    DynamicStringParser parser{data};
    ASSERT_TRUE(parser.Parse().has_value());
    ASSERT_EQ(parser.keys.size(), 1U);
    EXPECT_EQ(parser.keys.front(),
              (std::string{"a\x1e"
                           "b"}));
}

/// Tests that valid UTF-8 present directly in the input is passed on unchanged.
TEST(StructureParserStringTest, PassesValidUtf8Through)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization, comp_req__json__deserialization_utf8");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("Description",
                   "Check that two, three and four byte UTF-8 sequences in a key and a string value, also directly "
                   "before an escape sequence, reach the callbacks unchanged.");

    JsonData data{std::string_view{"{\"k\xC3\xA4\":\"\xE2\x82\xAC\xF0\x9F\x98\x80\\n\"}"}};
    DynamicStringParser parser{data};
    ASSERT_TRUE(parser.Parse().has_value());
    EXPECT_EQ(parser.keys, (Strings{"k\xC3\xA4"}));
    EXPECT_EQ(parser.strings, (Strings{"\xE2\x82\xAC\xF0\x9F\x98\x80\n"}));
}

}  // namespace score::json::internal::parser
