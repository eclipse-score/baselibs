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
#include "score/json/internal/parser/vajson/number_parser.h"

#include "gtest/gtest.h"

namespace score::json::internal::parser
{

/// @brief           Tests if IsDigit works as expected.
/// @trace           CREQ-Json-ProvidedSerializers
TEST(NumberParserTest, IsDigitAcceptsOnlyDecimalDigits)
{
    ASSERT_FALSE(IsDigit('/'));
    ASSERT_TRUE(IsDigit('0'));
    ASSERT_TRUE(IsDigit('9'));
    ASSERT_FALSE(IsDigit(':'));
}

/// @brief           Tests if IsHexDigit works as expected.
TEST(NumberParserTest, IsHexDigitAcceptsOnlyHexadecimalDigits)
{
    RecordProperty("PartiallyVerifies", "comp_req__vajson__hex_integers");
    RecordProperty("Description",
                   "Check that decimal digits and uppercase and lowercase hexadecimal letters are accepted as "
                   "hexadecimal digits, while other characters are rejected.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    ASSERT_TRUE(IsHexDigit('0'));
    ASSERT_TRUE(IsHexDigit('9'));
    ASSERT_TRUE(IsHexDigit('a'));
    ASSERT_TRUE(IsHexDigit('f'));
    ASSERT_TRUE(IsHexDigit('A'));
    ASSERT_TRUE(IsHexDigit('F'));
    ASSERT_FALSE(IsHexDigit('g'));
    ASSERT_FALSE(IsHexDigit('G'));
    ASSERT_FALSE(IsHexDigit('x'));
    ASSERT_FALSE(IsHexDigit('\0'));
}

}  // namespace score::json::internal::parser
