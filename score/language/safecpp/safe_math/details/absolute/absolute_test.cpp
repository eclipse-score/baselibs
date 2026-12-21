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
#include "score/language/safecpp/safe_math/details/absolute/absolute.h"

#include <score/math.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

namespace score::safe_math
{
namespace
{

TEST(AbsTest, CanAbsMinimumValue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that the magnitude of the minimum 64-bit signed value is representable as unsigned.");

    const auto val{std::numeric_limits<std::int64_t>::lowest()};
    // Also in the test we must work around the fact that the lowest value of a signed integer may not be put into abs
    const auto expected_val = static_cast<std::uint64_t>(score::cpp::abs(val + 1)) + 1;
    EXPECT_EQ(Abs(val), expected_val);
}

TEST(AbsTest, CanAbsMinimumValueWithSmallType)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that the magnitude of the minimum 8-bit signed value is representable as unsigned.");

    const auto val{std::numeric_limits<std::int8_t>::lowest()};
    // Also in the test we must work around the fact that the lowest value of a signed integer may not be put into abs
    const auto expected_val = static_cast<std::uint8_t>(score::cpp::abs(val + 1)) + 1;
    EXPECT_EQ(Abs(val), expected_val);
}

TEST(AbsTest, CanAbsNegativeValue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the absolute value of a negative integer is positive.");

    const std::int64_t val{-1};
    const auto expected_val = static_cast<std::uint64_t>(score::cpp::abs(val));
    EXPECT_EQ(Abs(val), expected_val);
}

TEST(AbsTest, CanAbsPositiveValue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the absolute value of a positive integer is unchanged.");

    const std::int64_t val{1};
    const auto expected_val = static_cast<std::uint64_t>(score::cpp::abs(val));
    EXPECT_EQ(Abs(val), expected_val);
}

TEST(AbsTest, CanAbsZero)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the absolute value of zero is zero.");

    const std::int64_t val{0};
    const std::uint64_t expected_val{0U};
    EXPECT_EQ(Abs(val), expected_val);
}

using FloatingTypes = ::testing::Types<float, double>;

template <class T>
class FloatAbsTest : public ::testing::Test
{
};

TYPED_TEST_SUITE(FloatAbsTest, FloatingTypes, /* unused */);

TYPED_TEST(FloatAbsTest, CanAbsNegativeFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that the absolute value of a negative floating-point value is positive.");

    const TypeParam val{-1.0};
    const TypeParam expected_val{1.0};
    EXPECT_EQ(Abs(val), expected_val);
}

TYPED_TEST(FloatAbsTest, CanAbsLowestFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that the absolute value of the lowest finite floating-point value is representable.");

    const TypeParam val{std::numeric_limits<TypeParam>::lowest()};
    const TypeParam expected_val{std::numeric_limits<TypeParam>::max()};
    EXPECT_EQ(Abs(val), expected_val);
}

TYPED_TEST(FloatAbsTest, CanAbsPositiveFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that the absolute value of a positive floating-point value is unchanged.");

    const TypeParam val{1.0};
    const TypeParam expected_val{1.0};
    EXPECT_EQ(Abs(val), expected_val);
}

TYPED_TEST(FloatAbsTest, CanAbsHighestFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that the absolute value of the highest finite floating-point value is unchanged.");

    const TypeParam val{std::numeric_limits<TypeParam>::max()};
    const TypeParam expected_val{std::numeric_limits<TypeParam>::max()};
    EXPECT_EQ(Abs(val), expected_val);
}

TYPED_TEST(FloatAbsTest, CanAbsNegativeZeroFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that the absolute value of negative zero is positive zero.");

    const TypeParam val{-0.0};
    const TypeParam expected_val{0.0};
    EXPECT_EQ(Abs(val), expected_val);
}

TYPED_TEST(FloatAbsTest, CanAbsPositiveZeroFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that the absolute value of positive zero is zero.");

    const TypeParam val{0.0};
    const TypeParam expected_val{0.0};
    EXPECT_EQ(Abs(val), expected_val);
}

TYPED_TEST(FloatAbsTest, CanAbsNegativeInfFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that the absolute value of negative infinity is positive infinity.");

    const TypeParam val{-std::numeric_limits<TypeParam>::infinity()};
    const TypeParam expected_val{std::numeric_limits<TypeParam>::infinity()};
    EXPECT_EQ(Abs(val), expected_val);
}

TYPED_TEST(FloatAbsTest, CanAbsPositiveInfFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that the absolute value of positive infinity remains infinite.");

    const TypeParam val{std::numeric_limits<TypeParam>::infinity()};
    const TypeParam expected_val{std::numeric_limits<TypeParam>::infinity()};
    EXPECT_EQ(Abs(val), expected_val);
}

TYPED_TEST(FloatAbsTest, CanAbsNegativeSilentNaNFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that the absolute value of a negative NaN remains NaN.");

    const TypeParam val{-std::numeric_limits<TypeParam>::quiet_NaN()};
    EXPECT_TRUE(score::cpp::isnan(Abs(val)));
}

TYPED_TEST(FloatAbsTest, CanAbsPositiveSilentNaNFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that the absolute value of NaN remains NaN.");

    const TypeParam val{std::numeric_limits<TypeParam>::quiet_NaN()};
    EXPECT_TRUE(score::cpp::isnan(Abs(val)));
}

TYPED_TEST(FloatAbsTest, CanAbsNegativeSignalingNaNFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that absolute value of a negative signaling NaN remains NaN.");

    const TypeParam val{-std::numeric_limits<TypeParam>::signaling_NaN()};
    EXPECT_TRUE(score::cpp::isnan(Abs(val)));
}

TYPED_TEST(FloatAbsTest, CanAbsPositiveSignalingNaNFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that absolute value of a positive signaling NaN remains NaN.");

    const TypeParam val{std::numeric_limits<TypeParam>::signaling_NaN()};
    EXPECT_TRUE(score::cpp::isnan(Abs(val)));
}

}  // namespace
}  // namespace score::safe_math
