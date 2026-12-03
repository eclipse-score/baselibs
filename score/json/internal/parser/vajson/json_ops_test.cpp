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
/// @brief  Contains tests concerning the JsonOps class.
#include "score/json/internal/parser/vajson/json_ops.h"

#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "gtest/gtest.h"
#include "score/json/error.h"
#include "score/json/internal/parser/vajson/json_data.h"
#include "score/json/internal/parser/vajson/types.h"

namespace score
{
namespace json
{
namespace vajson
{
namespace unit_test
{

namespace
{
/// @brief Helper to create a JsonData + JsonOps pair from a string.
struct TestDocument
{
    std::string input;
    JsonData data;
    internal::JsonOps ops;

    explicit TestDocument(std::string document) : input{std::move(document)}, data{input}, ops{data} {}
};
}  // namespace

/// @brief           Test that Skip can skip characters and handles eof.
/// @trace           score::json::vajson::internal::JsonOps::Skip
TEST(JsonOpsTest, SkipConsumesOnlyMatchingCharacter)
{
    TestDocument ts{"ab"};

    ASSERT_TRUE(ts.ops.Skip('a'));
    ASSERT_FALSE(ts.ops.Skip('a'));  // 'b' is next, not 'a'
    ASSERT_TRUE(ts.ops.Skip('b'));
    ASSERT_FALSE(ts.ops.Skip('b'));  // EOF
}

/// Test that Take can take characters.
/// @trace           score::json::vajson::internal::JsonOps::Take
TEST(JsonOpsTest, TakeReturnsNextCharacter)
{
    TestDocument ts{"ab"};

    ASSERT_EQ(ts.ops.Take(), 'a');
}

/// Test that TryTake returns an error if position is at end of string.
/// @trace           score::json::vajson::internal::JsonOps::TryTake
TEST(JsonOpsTest, TryTakeReturnsParsingErrorAtEndOfInput)
{
    TestDocument ts{"ab"};

    {
        const auto r1{ts.ops.TryTake()};
        ASSERT_TRUE(r1.has_value());
        ASSERT_EQ(r1.value(), 'a');
    }
    {
        const auto r2{ts.ops.TryTake()};
        ASSERT_TRUE(r2.has_value());
        ASSERT_EQ(r2.value(), 'b');
    }
    {
        const auto r3{ts.ops.TryTake()};
        ASSERT_FALSE(r3.has_value());
        ASSERT_EQ(r3.error(), Error::kParsingError);
    }
}

/// Test that Move skips the current character.
/// @trace           score::json::vajson::internal::JsonOps::Move
TEST(JsonOpsTest, MoveAdvancesToNextCharacter)
{
    TestDocument ts{"ab"};

    ASSERT_TRUE(ts.ops.Move());
    ASSERT_EQ(ts.ops.Take(), 'b');
}

/// Test that CheckString can check the next characters.
///
/// - Assert that CheckString succeeds if the expected string comes next.
/// - Assert that CheckString fails if the next string is not as expected.
/// @trace           score::json::vajson::internal::JsonOps::CheckString
TEST(JsonOpsTest, CheckStringAcceptsOnlyExpectedString)
{
    const std::string_view expected{"expected string"};

    {
        TestDocument ts{std::string{expected}};
        const auto result{ts.ops.CheckString(expected, "No error")};
        ASSERT_TRUE(result.has_value());
    }

    {
        TestDocument ts{std::string{expected}};
        const auto result{ts.ops.CheckString("different string", "No error")};
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(result.error(), Error::kParsingError);
    }
}

/// Test that ReadString aborts if the requested string is empty.
/// @trace           score::json::vajson::internal::JsonOps::ReadString
TEST(JsonOpsDeathTest, ReadStringAbortsOnEmptyString)
{
    TestDocument ts{"Does not matter"};

    ASSERT_DEATH(score::cpp::ignore = ts.ops.ReadString(""), "");
}

/// Test that SkipWhitespace skips whitespace characters.
///
/// - Assert that all whitespace characters are skipped.
/// - Assert that an EOF after whitespace characters is recognized.
/// @trace           score::json::vajson::internal::JsonOps::SkipWhitespace
TEST(JsonOpsTest, SkipWhitespaceReturnsWhetherNonWhitespaceFollows)
{
    {
        TestDocument ts{"  \t\n\r  a"};
        ASSERT_TRUE(ts.ops.SkipWhitespace());
    }
    {
        TestDocument ts{"  \t\n\r  "};
        ASSERT_FALSE(ts.ops.SkipWhitespace());
    }
}

/// Test that ReadUntil reads until the specified delimiter.
///
/// - Assert that all characters before the delimiter are appended to the buffer.
/// - Assert that the delimiter is returned and not consumed.
/// @trace           score::json::vajson::internal::JsonOps::ReadUntil
TEST(JsonOpsTest, ReadUntilAppendsContentBeforeDelimiter)
{
    TestDocument ts{"123456789:"};
    std::string buffer{"0"};

    const std::optional<char> result{ts.ops.ReadUntil(":", buffer)};

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), ':');
    EXPECT_EQ(buffer, "0123456789");
    EXPECT_TRUE(ts.ops.Skip(':'));
}

/// Test that ReadUntil reports the end of the document.
///
/// - Assert that all remaining characters are appended to the buffer if no delimiter is found.
/// - Assert that no delimiter is returned.
/// @trace           score::json::vajson::internal::JsonOps::ReadUntil
TEST(JsonOpsTest, ReadUntilReturnsNoDelimiterAtEndOfDocument)
{
    TestDocument ts{"123"};
    std::string buffer{};

    const std::optional<char> result{ts.ops.ReadUntil(":", buffer)};

    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(buffer, "123");
    EXPECT_FALSE(ts.ops.SkipWhitespace());
}

}  // namespace unit_test
}  // namespace vajson
}  // namespace json
}  // namespace score
