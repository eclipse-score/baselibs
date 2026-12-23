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

#include "score/json/internal/utf8/utf8_validation.h"

#include <gtest/gtest.h>

#include <array>
#include <string_view>

namespace score::json::internal
{
namespace
{

using namespace std::string_view_literals;

TEST(Utf8ValidationTest, AcceptsWellFormedSequencesAtTheirBoundaries)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization_utf8, comp_req__json__serialization_utf8");
    RecordProperty("Description",
                   "Check that the first and last well-formed sequence of each row of Unicode table 3-7 is accepted.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    constexpr std::array kWellFormed{
        ""sv,
        "\x00"sv,              // U+0000
        "\x7F"sv,              // U+007F
        "\xC2\x80"sv,          // U+0080
        "\xDF\xBF"sv,          // U+07FF
        "\xE0\xA0\x80"sv,      // U+0800
        "\xE0\xBF\xBF"sv,      // U+0FFF
        "\xE1\x80\x80"sv,      // U+1000
        "\xEC\xBF\xBF"sv,      // U+CFFF
        "\xED\x80\x80"sv,      // U+D000
        "\xED\x9F\xBF"sv,      // U+D7FF, the last code point before the surrogates
        "\xEE\x80\x80"sv,      // U+E000, the first code point after the surrogates
        "\xEF\xBF\xBF"sv,      // U+FFFF, a noncharacter
        "\xF0\x90\x80\x80"sv,  // U+10000
        "\xF0\xBF\xBF\xBF"sv,  // U+3FFFF
        "\xF1\x80\x80\x80"sv,  // U+40000
        "\xF3\xBF\xBF\xBF"sv,  // U+FFFFF
        "\xF4\x80\x80\x80"sv,  // U+100000
        "\xF4\x8F\xBF\xBF"sv,  // U+10FFFF
        "a\xE2\x82\xAC"
        "b"sv,  // U+20AC between ASCII characters
    };

    for (const auto text : kWellFormed)
    {
        SCOPED_TRACE(testing::PrintToString(text));
        EXPECT_TRUE(IsValidUtf8(text));
    }
}

TEST(Utf8ValidationTest, RejectsIllFormedSequences)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization_utf8, comp_req__json__serialization_utf8");
    RecordProperty("Description",
                   "Check that byte sequences just outside each row of Unicode table 3-7 and truncated sequences are "
                   "rejected.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    constexpr std::array kIllFormed{
        "\x80"sv,              // lone continuation byte, lowest value
        "\xBF"sv,              // lone continuation byte, highest value
        "\xC0\x80"sv,          // overlong encoding of U+0000
        "\xC1\xBF"sv,          // overlong encoding of U+007F
        "\xC2\x7F"sv,          // second byte below the continuation range
        "\xDF\xC0"sv,          // second byte above the continuation range
        "\xE0\x9F\xBF"sv,      // overlong encoding of U+07FF
        "\xE1\x80\x7F"sv,      // third byte below the continuation range
        "\xED\xA0\x80"sv,      // U+D800, the first surrogate
        "\xED\xBF\xBF"sv,      // U+DFFF, the last surrogate
        "\xF0\x8F\xBF\xBF"sv,  // overlong encoding of U+FFFF
        "\xF3\xBF\xBF\xC0"sv,  // fourth byte above the continuation range
        "\xF4\x90\x80\x80"sv,  // U+110000, above the last code point
        "\xF5\x80\x80\x80"sv,  // lead byte of a code point above U+13FFFF
        "\xFF"sv,              // byte that never occurs in UTF-8
        "\xC2"sv,              // truncated two byte sequence
        "\xE2\x82"sv,          // truncated three byte sequence
        "\xF0\x9F\x98"sv,      // truncated four byte sequence
        "\xE2\x82"
        "a"sv,  // three byte sequence interrupted by an ASCII character
        "a\xFF"
        "b"sv,  // invalid byte between ASCII characters
    };

    for (const auto text : kIllFormed)
    {
        SCOPED_TRACE(testing::PrintToString(text));
        EXPECT_FALSE(IsValidUtf8(text));
    }
}

}  // namespace
}  // namespace score::json::internal
