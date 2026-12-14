/********************************************************************************
 * Copyright (c) 2025 Contributors to the Eclipse Foundation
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
#include "score/language/safecpp/safe_math/error.h"
#include "gtest/gtest.h"

namespace score::safe_math
{
namespace
{
class ErrorDomainTest : public ::testing::Test
{
  protected:
    ErrorDomain message_obj;

    auto verifyErrorMessage(ErrorCode errorCode, std::string_view errorOutput)
    {
        const auto errorCodeTest = message_obj.MessageFor(static_cast<score::result::ErrorCode>(errorCode));
        ASSERT_EQ(errorCodeTest, errorOutput);
    }
};

TEST_F(ErrorDomainTest, kUnknown)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that an unknown safe-math error has its documented message.");

    verifyErrorMessage(ErrorCode::kUnknown, "Unknown error");
}

TEST_F(ErrorDomainTest, kExceedsNumericLimits)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that numeric-limit failures have their documented safe-math message.");

    verifyErrorMessage(ErrorCode::kExceedsNumericLimits, "Operation exceeds numeric limits");
}

TEST_F(ErrorDomainTest, kImplicitRounding)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that implicit-rounding failures have their documented safe-math message.");

    verifyErrorMessage(ErrorCode::kImplicitRounding, "Operation implicitly rounds result");
}

TEST_F(ErrorDomainTest, kDivideByZero)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that division-by-zero failures have their documented safe-math message.");

    verifyErrorMessage(ErrorCode::kDivideByZero, "Division by zero");
}

TEST_F(ErrorDomainTest, defaultValue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that an unrecognized safe-math error code uses the documented unknown-error message.");

    // Errorcode has enum until value from 0, to use default case use -1.
    int ValueOutOfRange = -1;
    verifyErrorMessage(static_cast<ErrorCode>(ValueOutOfRange), "Unknown error");
}
}  // namespace
}  // namespace score::safe_math
