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
#include "score/json/json_parser.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <fstream>
#include <string>

namespace score::json
{
namespace
{

constexpr std::size_t kMaxValueCount{std::size_t{1U} << 20U};

/// @brief Returns an array with value_count values in total, including the root array.
std::string MakeDocumentWithValueCount(const std::size_t value_count)
{
    // The root, the object, its three member values, 1.5 and the empty array are 7 values; member names add none.
    constexpr std::size_t kPrefixValueCount{7U};
    std::string input{R"([{"a":null,"b":true,"c":"s"},1.5,[])"};
    for (std::size_t index{kPrefixValueCount}; index < value_count; ++index)
    {
        input += ",0";
    }
    return input + "]";
}

std::string CreateJsonFile(const std::string& json_string)
{
    const auto file_path{::testing::TempDir() + "maximum_values.json"};
    std::ofstream ofstream{file_path};
    ofstream << json_string;
    ofstream.close();
    EXPECT_FALSE(ofstream.fail()) << "Failed to create test file " << file_path;
    return file_path;
}

TEST(JsonParserValueCountTest, EnforcesMaximumValueCount)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__maximum_value_count");
    RecordProperty("Description",
                   "Check that the value count limit is inclusive and counts the root, containers and scalars, but "
                   "not member names.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    const JsonParser parser{};
    const auto rejected{parser.FromBuffer(MakeDocumentWithValueCount(kMaxValueCount + 1U))};
    ASSERT_FALSE(rejected.has_value());
    EXPECT_EQ(rejected.error(), Error::kParsingError);
    EXPECT_TRUE(parser.FromBuffer(MakeDocumentWithValueCount(kMaxValueCount)).has_value());
}

TEST(JsonParserValueCountTest, AppliesMaximumValueCountToFiles)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__maximum_value_count");
    RecordProperty("Description", "Check that the inclusive value count limit applies to JSON data parsed from files.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    const JsonParser parser{};
    const auto rejected{parser.FromFile(CreateJsonFile(MakeDocumentWithValueCount(kMaxValueCount + 1U)))};
    ASSERT_FALSE(rejected.has_value());
    EXPECT_EQ(rejected.error(), Error::kParsingError);
    EXPECT_TRUE(parser.FromFile(CreateJsonFile(MakeDocumentWithValueCount(kMaxValueCount))).has_value());
}

}  // namespace
}  // namespace score::json
