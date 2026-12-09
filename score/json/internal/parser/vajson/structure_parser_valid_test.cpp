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
/// @brief  Contains tests concerning the parsing of valid JSON.

#include "score/json/internal/parser/vajson/structure_parser.h"

#include "gtest/gtest.h"
#include "score/json/internal/parser/vajson/json_data.h"
#include "score/json/internal/parser/vajson/structure_parser_stub.h"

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

using DynamicAnyParser = StructureParserStub;

}  // namespace

/// Test that vaJson can parse a simple integer value.
/// @trace           CREQ-Json-Deserialization
TEST(StructureParserValidTest, AcceptsNumber)
{
    JsonData data{std::string_view{"42"}};
    DynamicAnyParser parser{data};
    ASSERT_TRUE(parser.Parse().has_value());
}

/// Test that vaJson can parse a simple boolean value.
/// @trace           CREQ-Json-Deserialization
TEST(StructureParserValidTest, AcceptsBool)
{
    JsonData data{std::string_view{"true"}};
    DynamicAnyParser parser{data};
    ASSERT_TRUE(parser.Parse().has_value());
}

/// Test that vaJson can parse a null value.
/// @trace           CREQ-Json-Deserialization
TEST(StructureParserValidTest, AcceptsNull)
{
    JsonData data{std::string_view{"null"}};
    DynamicAnyParser parser{data};
    ASSERT_TRUE(parser.Parse().has_value());
}

/// Test that vaJson can parse a JSON object.
/// @trace           CREQ-Json-Deserialization
TEST(StructureParserValidTest, AcceptsObject)
{
    JsonData data{std::string_view{R"({"key": 42, "flag": true, "name": "test"})"}};
    DynamicAnyParser parser{data};
    ASSERT_TRUE(parser.Parse().has_value());
}

/// Test that vaJson can parse a JSON array.
/// @trace           CREQ-Json-Deserialization
TEST(StructureParserValidTest, AcceptsArray)
{
    JsonData data{std::string_view{R"([1, 2, 3, null, true, false, "str"])"}};
    DynamicAnyParser parser{data};
    ASSERT_TRUE(parser.Parse().has_value());
}

/// Test that vaJson can parse a nested JSON structure.
/// @trace           CREQ-Json-Deserialization
TEST(StructureParserValidTest, AcceptsNestedContainers)
{
    JsonData data{std::string_view{R"({"a": [1, {"b": 2}], "c": null})"}};
    DynamicAnyParser parser{data};
    ASSERT_TRUE(parser.Parse().has_value());
}

}  // namespace unit_test
}  // namespace vajson
}  // namespace json
}  // namespace score
