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
// AI Disclosure: This file was largely AI-generated. The AI-generated
// portions are made available under CC0-1.0 and not subject to the
// project's license. The human contributor has reviewed and verified
// that the content is correct.
// SPDX-License-Identifier: Apache-2.0 AND CC0-1.0
// Assisted-by: OpenAI ChatGPT (GPT-6.2)

#include "score/utils/hex.h"

#include <gtest/gtest.h>

#include <limits>

namespace score::utils
{
namespace
{

TEST(HexTest, EncodesLowercaseByDefault)
{
    RecordProperty("PartiallyVerifies", "comp_req__utils__hex_encoding");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("Description", "Check byte boundaries, leading zeroes and default lowercase encoding.");

    EXPECT_EQ(EncodeHex({0x00U, 0x01U, 0x0FU, 0x10U, 0xABU, 0xFFU}), "00010f10abff");
}

TEST(HexTest, EncodesUppercase)
{
    RecordProperty("PartiallyVerifies", "comp_req__utils__hex_encoding");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("Description", "Check that uppercase encoding produces uppercase letters without changing digits.");

    EXPECT_EQ(EncodeHex({0x0AU, 0xBCU, 0xDEU, 0xF1U}, HexCase::kUpper), "0ABCDEF1");
}

TEST(HexTest, EncodesWithSeparator)
{
    RecordProperty("FullyVerifies", "comp_req__utils__hex_encoding_separator");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("Description",
                   "Check that separators occur only between bytes for empty, single and multiple bytes.");

    EXPECT_EQ(EncodeHex({}, HexCase::kUpper, ':'), "");
    EXPECT_EQ(EncodeHex({0xABU}, HexCase::kUpper, ':'), "AB");
    EXPECT_EQ(EncodeHex({0x00U, 0xABU, 0xFFU}, HexCase::kUpper, ':'), "00:AB:FF");
    EXPECT_EQ(EncodeHex({0xABU, 0xCDU}, HexCase::kLower, '-'), "ab-cd");
}

TEST(HexTest, DecodesMixedCase)
{
    RecordProperty("PartiallyVerifies", "comp_req__utils__hex_decoding");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("Description",
                   "Check that decimal digits and mixed-case hexadecimal letters decode in input order.");

    const std::vector<std::uint8_t> expected{0x00U, 0x1AU, 0xBCU, 0xDEU, 0xFFU};
    const auto decoded{DecodeHex("001aBcDefF")};
    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded.value(), expected);
}

TEST(HexTest, DecodesWithSeparator)
{
    RecordProperty("PartiallyVerifies", "comp_req__utils__hex_decoding_separator");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("Description",
                   "Check that a chosen separator is accepted between bytes but not required for one byte.");

    const auto decoded{DecodeHex("00:aB:FF", ':')};
    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded.value(), (std::vector<std::uint8_t>{0x00U, 0xABU, 0xFFU}));
    const auto single{DecodeHex("aB", ':')};
    ASSERT_TRUE(single.has_value());
    EXPECT_EQ(single.value(), (std::vector<std::uint8_t>{0xABU}));
}

TEST(HexTest, RejectsIncompleteByte)
{
    RecordProperty("PartiallyVerifies", "comp_req__utils__hex_invalid_length");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("Description", "Check that input with an incomplete digit pair returns an invalid-length error.");

    for (const std::string_view input : {"a", "abc", "01234"})
    {
        const auto decoded{DecodeHex(input)};
        ASSERT_FALSE(decoded.has_value());
        EXPECT_EQ(decoded.error(), MakeError(HexDecodeError::kInvalidLength));
    }
    const auto separated{DecodeHex("ab:c", ':')};
    ASSERT_FALSE(separated.has_value());
    EXPECT_EQ(separated.error(), MakeError(HexDecodeError::kInvalidLength));
}

TEST(HexTest, RejectsNonHexDigits)
{
    RecordProperty("FullyVerifies", "comp_req__utils__hex_invalid_character");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("Description",
                   "Check that non-hex digits, whitespace, prefixes and embedded null bytes return errors.");

    for (const std::string_view input : {"g0", "0G", "0x12", " 0", "0 ", "ab-c", "00?f"})
    {
        const auto decoded{DecodeHex(input)};
        ASSERT_FALSE(decoded.has_value());
        EXPECT_EQ(decoded.error(), MakeError(HexDecodeError::kInvalidCharacter));
    }
    const auto embedded_null{DecodeHex(std::string_view{"a\0", 2U})};
    ASSERT_FALSE(embedded_null.has_value());
    EXPECT_EQ(embedded_null.error(), MakeError(HexDecodeError::kInvalidCharacter));
    const auto separated{DecodeHex("0g:ff", ':')};
    ASSERT_FALSE(separated.has_value());
    EXPECT_EQ(separated.error(), MakeError(HexDecodeError::kInvalidCharacter));
}

TEST(HexTest, RejectsMalformedSeparators)
{
    RecordProperty("PartiallyVerifies", "comp_req__utils__hex_decoding_separator, comp_req__utils__hex_invalid_length");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("Description", "Check that wrong, missing, leading, trailing and repeated separators are rejected.");

    const auto wrong{DecodeHex("ab-cd", ':')};
    ASSERT_FALSE(wrong.has_value());
    EXPECT_EQ(wrong.error(), MakeError(HexDecodeError::kInvalidSeparator));
    for (const std::string_view input : {"abcd", ":ab", "ab:", "ab::cd", ":"})
    {
        EXPECT_FALSE(DecodeHex(input, ':').has_value());
    }
}

TEST(HexTest, HandlesEmptyInput)
{
    RecordProperty("FullyVerifies", "comp_req__utils__hex_empty_input");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("Description",
                   "Check that empty byte input encodes to empty text and decodes to an empty byte vector.");

    EXPECT_TRUE(EncodeHex({}).empty());
    EXPECT_TRUE(EncodeHex({}, HexCase::kLower, ':').empty());
    const auto plain{DecodeHex("")};
    ASSERT_TRUE(plain.has_value());
    EXPECT_TRUE(plain.value().empty());
    const auto separated{DecodeHex("", ':')};
    ASSERT_TRUE(separated.has_value());
    EXPECT_TRUE(separated.value().empty());
}

TEST(HexTest, RoundTripsAllByteValues)
{
    RecordProperty("PartiallyVerifies",
                   "comp_req__utils__hex_encoding, comp_req__utils__hex_decoding, "
                   "comp_req__utils__hex_decoding_separator");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("Description", "Check that every byte value round-trips in both cases with and without separators.");

    std::vector<std::uint8_t> bytes;
    for (unsigned int value{0U}; value <= std::numeric_limits<std::uint8_t>::max(); ++value)
    {
        bytes.push_back(static_cast<std::uint8_t>(value));
    }
    for (const auto letter_case : {HexCase::kLower, HexCase::kUpper})
    {
        for (const auto separator :
             {std::optional<char>{}, std::optional<char>{':'}, std::optional<char>{'a'}, std::optional<char>{'\0'}})
        {
            const auto decoded{DecodeHex(EncodeHex(bytes, letter_case, separator), separator)};
            ASSERT_TRUE(decoded.has_value());
            EXPECT_EQ(decoded.value(), bytes);
        }
    }
}

}  // namespace
}  // namespace score::utils
