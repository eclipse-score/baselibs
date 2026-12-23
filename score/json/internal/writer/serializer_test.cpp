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
#include "score/json/internal/writer/serializer.h"

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>

namespace score::json::internal::writer
{
namespace
{

/// One byte sequence of each class of invalid UTF-8.
constexpr std::array<std::string_view, 6U> kInvalidUtf8{
    "\xFF",              // byte that never occurs in UTF-8
    "\x80",              // continuation byte without a lead byte
    "\xC0\xAF",          // overlong encoding of '/'
    "\xE2\x82",          // truncated sequence
    "\xED\xA0\x80",      // encoded surrogate U+D800
    "\xF4\x90\x80\x80",  // code point above U+10FFFF
};

TEST(SerializerTest, SerializesNestedAnyToCompactJson)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "serializing a nested Any of objects, lists, booleans, strings and null into compact JSON, cf. "
                   "RFC-8259 section 2");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    Object nested_object{};
    nested_object["number"] = Any{std::int32_t{7}};
    List list{};
    list.emplace_back(Any{Null{}});
    list.emplace_back(Any{std::move(nested_object)});
    Object root{};
    root["boolean"] = Any{true};
    root["list"] = Any{std::move(list)};
    root["string"] = Any{std::string{"line1\n\"quoted\"\\line2"}};
    const auto result{SerializeToBuffer(Any{std::move(root)}, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result,
              std::string{
                  "{\"boolean\":true,\"list\":[null,{\"number\":7}],\"string\":\"line1\\n\\\"quoted\\\"\\\\line2\"}"});
}
TEST(SerializerTest, SerializesObjectKeysUsingStringComparisonAdaptor)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty(
        "Description",
        "serializing object members addressed by std::string_view and by string literal keys, cf. RFC-8259 section 4");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    Object object{};
    object[std::string_view{"alpha"}] = Any{std::string{"a"}};
    object["beta"] = Any{std::uint32_t{2U}};
    const auto result{SerializeToBuffer(object, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{"{\"alpha\":\"a\",\"beta\":2}"});
}
// RFC 8259, section 7 does not allow characters in the range U+0000 to U+001F to appear unescaped in a string.
TEST(SerializerTest, EscapesControlCharactersWithoutShortEscapeSequence)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "escaping control characters that have no short escape sequence as \\uXXXX, cf. RFC-8259 section 7");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    Object object{};
    object["value"] = Any{std::string{"\x01\x0b\x1f"}};
    const auto result{SerializeToBuffer(object, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{"{\"value\":\"\\u0001\\u000b\\u001f\"}"});
}
TEST(SerializerTest, EscapesNullCharacterInsideString)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "escaping the null character embedded in a string, cf. RFC-8259 section 7");
    RecordProperty("TestType", "requirements-based");              // requirements test
    RecordProperty("DerivationTechnique", "equivalence-classes");  // boundary values

    Object object{};
    object["value"] = Any{std::string{std::string_view{"a\0b", 3U}}};
    const auto result{SerializeToBuffer(object, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{"{\"value\":\"a\\u0000b\"}"});
}
TEST(SerializerTest, EscapesControlCharactersInObjectKeys)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "escaping control characters appearing in object keys, cf. RFC-8259 section 7");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    Object object{};
    object[std::string{
        "a\x1e"
        "b"}] = Any{std::string{"v"}};
    const auto result{SerializeToBuffer(object, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{"{\"a\\u001eb\":\"v\"}"});
}
TEST(SerializerTest, PrefersShortEscapeSequencesOverUnicodeEscapes)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "using the two-character escape sequences for backspace, form feed, line feed, carriage return and "
                   "tab, cf. RFC-8259 section 7");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    Object object{};
    object["value"] = Any{std::string{"\b\f\n\r\t"}};
    const auto result{SerializeToBuffer(object, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{"{\"value\":\"\\b\\f\\n\\r\\t\"}"});
}
TEST(SerializerTest, EscapesEveryControlCharacterAndNothingElse)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "escaping every character in the range U+0000 to U+001F while leaving the printable characters "
                   "untouched, cf. RFC-8259 section 7");
    RecordProperty("TestType", "requirements-based");              // requirements test
    RecordProperty("DerivationTechnique", "equivalence-classes");  // boundary values

    std::string value{};
    for (std::uint32_t character{0U}; character <= 0x7FU; ++character)
    {
        value.push_back(static_cast<char>(character));
    }
    Object object{};
    object["value"] = Any{value};
    const auto result{SerializeToBuffer(object, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());

    // No unescaped control character may survive in the output.
    for (const char serialized : *result)
    {
        EXPECT_GE(std::char_traits<char>::to_int_type(serialized), 0x20)
            << "unescaped control character in serialized output";
    }
    // The printable characters are written as they are, with only the quote and the backslash escaped.
    EXPECT_NE(result->find("!\\\"#$%&'()*+,-./0123456789:;<=>?"), std::string::npos);
    EXPECT_NE(result->find("[\\\\]^_`abcdefghijklmnopqrstuvwxyz{|}~\x7f"), std::string::npos);
}
TEST(SerializerTest, PassesMultiByteUtf8CharactersThrough)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty("Description",
                   "Check that two, three and four byte UTF-8 characters are written unescaped and unchanged.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    Object object{};
    object["value"] = Any{std::string{"\u00e4\u20ac\U0001F600"}};
    const auto result{SerializeToBuffer(object, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{"{\"value\":\"\u00e4\u20ac\U0001F600\"}"});
}
TEST(SerializerTest, SerializesFiniteDouble)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "serializing a finite double value, cf. RFC-8259 section 6");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    Object object{};
    object["number"] = Any{double{1.5}};
    const auto result{SerializeToBuffer(object, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{"{\"number\":1.5}"});
}
TEST(SerializerTest, PreservesDoublePrecision)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "serializing a double that is not representable as a float without narrowing it, cf. RFC-8259 "
                   "section 6");
    RecordProperty("TestType", "requirements-based");  // requirements test
    RecordProperty("DerivationTechnique", "equivalence-classes");

    Object object{};
    object["third"] = Any{1.0 / 3.0};
    object["pi"] = Any{3.14159265358979311599796346854};
    const auto result{SerializeToBuffer(object, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{R"({"pi":3.141592653589793,"third":0.3333333333333333})"});
}
TEST(SerializerTest, SerializesNumbersOfEveryArithmeticType)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty("Description",
                   "Check that numbers created from every arithmetic type are written with their exact value, a float "
                   "with all digits of the equal double.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    Object object{};
    object["u8"] = Any{std::uint8_t{255U}};
    object["u16"] = Any{std::numeric_limits<std::uint16_t>::max()};
    object["u32"] = Any{std::numeric_limits<std::uint32_t>::max()};
    object["u64"] = Any{std::numeric_limits<std::uint64_t>::max()};
    object["i8"] = Any{std::int8_t{-128}};
    object["i16"] = Any{std::numeric_limits<std::int16_t>::min()};
    object["i32"] = Any{std::numeric_limits<std::int32_t>::min()};
    object["i64"] = Any{std::numeric_limits<std::int64_t>::min()};
    object["f"] = Any{0.1F};
    object["d"] = Any{0.1};
    const auto result{SerializeToBuffer(object, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(
        *result,
        std::string{
            R"({"d":0.1,"f":0.10000000149011612,"i16":-32768,"i32":-2147483648,"i64":-9223372036854775808,"i8":-128,)"
            R"("u16":65535,"u32":4294967295,"u64":18446744073709551615,"u8":255})"});
}
// RFC 8259, section 6 has no representation for infinity or NaN, hence they cannot be serialized.
TEST(SerializerTest, RejectsInfiniteDouble)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty(
        "Description",
        "failure in serializing positive infinity, which has no JSON representation, cf. RFC-8259 section 6");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "error-guessing");

    Object object{};
    object["number"] = Any{std::numeric_limits<double>::infinity()};
    const auto result{SerializeToBuffer(object, Formatting::kPrettyPrint)};
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::kInvalidValue);
}
TEST(SerializerTest, RejectsNegativeInfiniteFloat)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty(
        "Description",
        "failure in serializing negative infinity, which has no JSON representation, cf. RFC-8259 section 6");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "error-guessing");

    Object object{};
    object["number"] = Any{-std::numeric_limits<float>::infinity()};
    const auto result{SerializeToBuffer(object, Formatting::kPrettyPrint)};
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::kInvalidValue);
}
TEST(SerializerTest, RejectsNotANumber)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty("Description",
                   "failure in serializing NaN, which has no JSON representation, cf. RFC-8259 section 6");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "error-guessing");

    List list{};
    list.emplace_back(Any{std::numeric_limits<double>::quiet_NaN()});
    const auto result{SerializeToBuffer(list, Formatting::kPrettyPrint)};
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::kInvalidValue);
}
TEST(SerializerTest, RejectsNotANumberOnStream)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty(
        "Description",
        "failure in serializing NaN to a stream without writing the non-representable number, cf. RFC-8259 section 6");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "error-guessing");

    Object object{};
    object["number"] = Any{std::numeric_limits<double>::quiet_NaN()};
    std::ostringstream out_stream{};
    const auto result{SerializeToStream(out_stream, object, Formatting::kPrettyPrint)};
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::kInvalidValue);
    // The non-representable number itself must not have been written.
    EXPECT_EQ(out_stream.str().find("nan"), std::string::npos);
}
// RFC 8259, section 8.1 requires UTF-8, hence a string that is not valid UTF-8 cannot be serialized.
TEST(SerializerTest, RejectsInvalidUtf8InString)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization_utf8");
    RecordProperty("Description",
                   "Check that serializing a string value with each class of invalid UTF-8 to a stream fails with an "
                   "invalid value error and writes neither the string nor anything after it.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    for (const std::string_view invalid : kInvalidUtf8)
    {
        SCOPED_TRACE(testing::PrintToString(invalid));
        List list{};
        list.emplace_back(Any{std::string{"a"} + std::string{invalid}});
        list.emplace_back(Any{std::string{"b"}});
        std::ostringstream out_stream{};
        const auto result{SerializeToStream(out_stream, list, Formatting::kCompact)};
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), Error::kInvalidValue);
        EXPECT_EQ(out_stream.str(), std::string{"["});
    }
}
TEST(SerializerTest, RejectsInvalidUtf8InObjectKey)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization_utf8");
    RecordProperty("Description",
                   "Check that serializing an object key with each class of invalid UTF-8 fails with an invalid value "
                   "error.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    for (const std::string_view invalid : kInvalidUtf8)
    {
        SCOPED_TRACE(testing::PrintToString(invalid));
        Object object{};
        object[std::string{"k"} + std::string{invalid}] = Any{std::string{"v"}};
        const auto result{SerializeToBuffer(object, Formatting::kCompact)};
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), Error::kInvalidValue);
    }
}
TEST(SerializerTest, SerializesBothBooleanValues)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "serializing both boolean literals, cf. RFC-8259 section 3");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    List list{};
    list.emplace_back(Any{true});
    list.emplace_back(Any{false});
    const auto result{SerializeToBuffer(list, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{"[true,false]"});
}
TEST(SerializerTest, SerializesTopLevelList)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "serializing a list as the top-level JSON value, cf. RFC-8259 section 2");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    List list{};
    list.emplace_back(Any{std::uint8_t{5U}});
    list.emplace_back(Any{std::string{"value"}});
    const auto result{SerializeToBuffer(list, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{"[5,\"value\"]"});
}
TEST(SerializerTest, PrettyPrintsNestedAny)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty("Description",
                   "Check that pretty-printing nested objects and lists emits four-space indentation at every level.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    Object nested_object{};
    nested_object["number"] = Any{std::int32_t{7}};
    List nested_list{};
    nested_list.emplace_back(Any{true});
    List list{};
    list.emplace_back(Any{Null{}});
    list.emplace_back(Any{std::move(nested_object)});
    list.emplace_back(Any{std::move(nested_list)});
    Object root{};
    root["list"] = Any{std::move(list)};
    root["string"] = Any{std::string{"text"}};
    const auto result{SerializeToBuffer(Any{std::move(root)}, Formatting::kPrettyPrint)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{R"({
    "list": [
        null,
        {
            "number": 7
        },
        [
            true
        ]
    ],
    "string": "text"
})"});
}
TEST(SerializerTest, PrettyPrintsEmptyContainersOnOneLine)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "pretty printing empty objects and lists without inner whitespace, cf. RFC-8259 section 4 and 5");
    RecordProperty("TestType", "requirements-based");  // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");

    List list{};
    list.emplace_back(Any{Object{}});
    list.emplace_back(Any{List{}});
    Object root{};
    root["empty_list"] = Any{List{}};
    root["empty_object"] = Any{Object{}};
    root["list"] = Any{std::move(list)};
    const auto result{SerializeToBuffer(root, Formatting::kPrettyPrint)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{R"({
    "empty_list": [],
    "empty_object": {},
    "list": [
        {},
        []
    ]
})"});
    EXPECT_EQ(SerializeToBuffer(Object{}, Formatting::kPrettyPrint).value(), std::string{"{}"});
    EXPECT_EQ(SerializeToBuffer(List{}, Formatting::kPrettyPrint).value(), std::string{"[]"});
}
TEST(SerializerTest, PrettyPrintsTopLevelScalarWithoutWhitespace)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "pretty printing a scalar top-level value, cf. RFC-8259 section 2");
    RecordProperty("TestType", "requirements-based");  // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");

    const auto result{SerializeToBuffer(Any{std::string{"value"}}, Formatting::kPrettyPrint)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{"\"value\""});
}
TEST(SerializerTest, PrettyPrintsToStream)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "pretty printing a list into a stream, cf. RFC-8259 section 2 and 5");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    List list{};
    list.emplace_back(Any{std::uint8_t{5U}});
    list.emplace_back(Any{std::string{"value"}});
    std::ostringstream out_stream{};
    const auto result{SerializeToStream(out_stream, list, Formatting::kPrettyPrint)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(out_stream.str(), std::string{"[\n    5,\n    \"value\"\n]"});
}
TEST(SerializerTest, SerializesEmptyContainersCompactly)
{
    RecordProperty("Verifies", "SCR-5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "serializing empty objects and lists into compact JSON, cf. RFC-8259 section 4 and 5");
    RecordProperty("TestType", "requirements-based");  // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");

    Object root{};
    root["empty_list"] = Any{List{}};
    root["empty_object"] = Any{Object{}};
    const auto result{SerializeToBuffer(root, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{R"({"empty_list":[],"empty_object":{}})"});
}
Object MakeMixedDocument()
{
    List empty_containers{};
    empty_containers.emplace_back(Any{Object{}});
    empty_containers.emplace_back(Any{List{}});
    List tags{};
    tags.emplace_back(Any{std::string{"a"}});
    Object first_member{};
    first_member["id"] = Any{std::int32_t{1}};
    first_member["tags"] = Any{std::move(tags)};
    Object second_member{};
    second_member["id"] = Any{std::int32_t{2}};
    second_member["tags"] = Any{List{}};
    List members{};
    members.emplace_back(Any{std::move(first_member)});
    members.emplace_back(Any{std::move(second_member)});
    Object root{};
    root["empty_containers"] = Any{std::move(empty_containers)};
    root["members"] = Any{std::move(members)};
    return root;
}
TEST(SerializerTest, PrettyPrintsMixedNesting)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty("Description",
                   "Check that pretty-printing an object holding a list of objects and a list of empty containers "
                   "indents every level and writes empty containers as {} and [].");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    const auto result{SerializeToBuffer(Any{MakeMixedDocument()}, Formatting::kPrettyPrint)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{R"({
    "empty_containers": [
        {},
        []
    ],
    "members": [
        {
            "id": 1,
            "tags": [
                "a"
            ]
        },
        {
            "id": 2,
            "tags": []
        }
    ]
})"});
}
TEST(SerializerTest, SerializesMixedNestingCompactly)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty("Description",
                   "Check that an object holding a list of objects and a list of empty containers is serialized "
                   "without insignificant whitespace.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    const auto result{SerializeToBuffer(MakeMixedDocument(), Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result,
              std::string{R"({"empty_containers":[{},[]],"members":[{"id":1,"tags":["a"]},{"id":2,"tags":[]}]})"});
}
TEST(SerializerTest, SerializesTopLevelScalars)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty("Description",
                   "Check that a string, a number, a boolean and null are each serialized as the top-level value.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto string_result{SerializeToBuffer(Any{std::string{"text"}}, Formatting::kCompact)};
    ASSERT_TRUE(string_result.has_value());
    EXPECT_EQ(*string_result, std::string{"\"text\""});
    const auto number_result{SerializeToBuffer(Any{std::int32_t{-42}}, Formatting::kCompact)};
    ASSERT_TRUE(number_result.has_value());
    EXPECT_EQ(*number_result, std::string{"-42"});
    const auto bool_result{SerializeToBuffer(Any{false}, Formatting::kCompact)};
    ASSERT_TRUE(bool_result.has_value());
    EXPECT_EQ(*bool_result, std::string{"false"});
    const auto null_result{SerializeToBuffer(Any{Null{}}, Formatting::kCompact)};
    ASSERT_TRUE(null_result.has_value());
    EXPECT_EQ(*null_result, std::string{"null"});
}
TEST(SerializerTest, EscapesObjectKeysInNestedObjects)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty("Description", "Check that the key of a member of a nested object is escaped.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    Object inner{};
    inner[std::string{"a\"b\\c\n"}] = Any{std::int32_t{1}};
    Object root{};
    root["outer"] = Any{std::move(inner)};
    const auto result{SerializeToBuffer(root, Formatting::kCompact)};
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, std::string{R"({"outer":{"a\"b\\c\n":1}})"});
}
TEST(SerializerTest, RejectsNonFiniteNumberNestedDeepInsideContainers)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__serialization");
    RecordProperty("Description",
                   "Check that infinity nested four containers deep, after valid siblings, fails the serialization.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "error-guessing");

    List innermost{};
    innermost.emplace_back(Any{std::int32_t{1}});
    innermost.emplace_back(Any{std::numeric_limits<float>::infinity()});
    Object inner{};
    inner["valid"] = Any{true};
    inner["values"] = Any{std::move(innermost)};
    List outer{};
    outer.emplace_back(Any{std::string{"valid"}});
    outer.emplace_back(Any{std::move(inner)});
    Object root{};
    root["outer"] = Any{std::move(outer)};
    EXPECT_FALSE(SerializeToBuffer(Any{std::move(root)}, Formatting::kCompact).has_value());
}
}  // namespace
}  // namespace score::json::internal::writer
