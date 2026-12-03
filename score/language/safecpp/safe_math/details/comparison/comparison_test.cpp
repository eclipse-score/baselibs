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
#include "score/language/safecpp/safe_math/details/comparison/comparison.h"
#include "score/language/safecpp/safe_math/details/test_type_collection.h"

#include <gtest/gtest.h>

#include <score/math.hpp>

#include <cstdint>
#include <limits>
#include <utility>

namespace score::safe_math
{
namespace
{

template <typename>
class CmpTest : public ::testing::Test
{
};

TYPED_TEST_SUITE_P(CmpTest);

TYPED_TEST_P(CmpTest, CmpEqualReturnsTrueWithBothZero)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that two zero operands compare equal.");

    const typename TypeParam::first_type first_type_zero{0};
    const typename TypeParam::second_type second_type_zero{0};
    EXPECT_TRUE(CmpEqual(first_type_zero, second_type_zero)) << first_type_zero << " == " << second_type_zero;
}

TYPED_TEST_P(CmpTest, CmpEqualReturnsFalseWithLowestAgainstOne)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that the lowest value of the first type is not equal to one.");

    const auto first_type_lowest{std::numeric_limits<typename TypeParam::first_type>::lowest()};
    const typename TypeParam::second_type second_type_one{1};
    EXPECT_FALSE(CmpEqual(first_type_lowest, second_type_one)) << first_type_lowest << " == " << second_type_one;
}

TYPED_TEST_P(CmpTest, CmpEqualReturnsFalseWithOneAgainstLowest)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that one is not equal to the lowest value of the second type.");

    const typename TypeParam::first_type first_type_one{1};
    const auto second_type_lowest{std::numeric_limits<typename TypeParam::second_type>::lowest()};
    EXPECT_FALSE(CmpEqual(first_type_one, second_type_lowest)) << first_type_one << " == " << second_type_lowest;
}

TYPED_TEST_P(CmpTest, CmpEqualReturnsFalseWithTwoAgainstThree)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that distinct numeric operands two and three compare unequal.");

    const auto first_type_two{static_cast<typename TypeParam::first_type>(2)};
    const auto second_type_three{static_cast<typename TypeParam::second_type>(3)};
    EXPECT_FALSE(CmpEqual(first_type_two, second_type_three)) << first_type_two << " == " << second_type_three;
}

TYPED_TEST_P(CmpTest, CmpNotEqualReturnsTrueWithTwoAgainstThree)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that distinct numeric operands two and three compare unequal.");

    const auto first_type_two{static_cast<typename TypeParam::first_type>(2)};
    const auto second_type_three{static_cast<typename TypeParam::second_type>(3)};
    EXPECT_TRUE(CmpNotEqual(first_type_two, second_type_three)) << first_type_two << " != " << second_type_three;
}

TYPED_TEST_P(CmpTest, CmpNotEqualReturnsFalseWithTwoAgainstTwo)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that equal numeric operands do not compare unequal.");

    const auto first_type_two{static_cast<typename TypeParam::first_type>(2)};
    const auto second_type_two{static_cast<typename TypeParam::second_type>(first_type_two)};
    EXPECT_FALSE(CmpNotEqual(first_type_two, second_type_two)) << first_type_two << " != " << second_type_two;
}

TYPED_TEST_P(CmpTest, CmpNotEqualReturnsTrueWithLowestAgainstHighest)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that the lowest and highest values of different types compare unequal.");

    const auto first_type_two{std::numeric_limits<typename TypeParam::first_type>::lowest()};
    const auto second_type_two{std::numeric_limits<typename TypeParam::second_type>::max()};
    EXPECT_TRUE(CmpNotEqual(first_type_two, second_type_two)) << first_type_two << " != " << second_type_two;
}

TYPED_TEST_P(CmpTest, CmpLessReturnsTrueWithZeroAndOne)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that zero is less than one.");

    const typename TypeParam::first_type first_type_zero{0};
    const typename TypeParam::second_type second_type_one{1};
    EXPECT_TRUE(CmpLess(first_type_zero, second_type_one)) << first_type_zero << " < " << second_type_one;
}

TYPED_TEST_P(CmpTest, CmpLessReturnsFalseWithZeroAndZero)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that zero is not less than zero.");

    const typename TypeParam::first_type first_type_zero{0};
    const typename TypeParam::second_type second_type_zero{0};
    EXPECT_FALSE(CmpLess(first_type_zero, second_type_zero)) << first_type_zero << " < " << second_type_zero;
}

TYPED_TEST_P(CmpTest, CmpLessReturnsFalseWithOneAndZero)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that one is not less than zero.");

    const typename TypeParam::first_type first_type_one{1};
    const typename TypeParam::second_type second_type_zero{0};
    EXPECT_FALSE(CmpLess(first_type_one, second_type_zero)) << first_type_one << " < " << second_type_zero;
}

TYPED_TEST_P(CmpTest, CmpLessReturnsTrueWithMinusOneAndZero)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that negative one is less than zero for signed operands.");

    if (!std::is_signed<typename TypeParam::first_type>::value)
    {
        GTEST_SKIP();
    }

    const auto first_type_minus_one{static_cast<typename TypeParam::first_type>(-1)};
    const typename TypeParam::second_type second_type_zero{0};
    EXPECT_TRUE(CmpLess(first_type_minus_one, second_type_zero)) << first_type_minus_one << " < " << second_type_zero;
}

TYPED_TEST_P(CmpTest, CmpLessReturnsFalseWithZeroAndMinusOne)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that zero is not less than negative one for signed operands.");

    if (!std::is_signed<typename TypeParam::second_type>::value)
    {
        GTEST_SKIP();
    }

    const typename TypeParam::first_type first_type_zero{0};
    const auto second_type_minus_one{static_cast<typename TypeParam::second_type>(-1)};
    EXPECT_FALSE(CmpLess(first_type_zero, second_type_minus_one)) << first_type_zero << " < " << second_type_minus_one;
}

TYPED_TEST_P(CmpTest, CmpLessReturnsTrueWithLowestAgainstMax)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that the lowest value of the first type is less than the maximum of the second type.");

    const auto first_type_lowest{std::numeric_limits<typename TypeParam::first_type>::lowest()};
    const auto second_type_max{std::numeric_limits<typename TypeParam::second_type>::max()};
    EXPECT_TRUE(CmpLess(first_type_lowest, second_type_max)) << first_type_lowest << " < " << second_type_max;
}

TYPED_TEST_P(CmpTest, CmpLessReturnsFalseWithMaxAgainstLowest)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description",
        "Check that the maximum value of the first type is not less than the lowest of the second type.");

    const auto first_type_max{std::numeric_limits<typename TypeParam::first_type>::max()};
    const auto second_type_lowest{std::numeric_limits<typename TypeParam::second_type>::lowest()};
    EXPECT_FALSE(CmpLess(first_type_max, second_type_lowest)) << first_type_max << " < " << second_type_lowest;
}

TYPED_TEST_P(CmpTest, CmpGreaterReturnsFalseWithZeroAgainstZero)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that zero is not greater than zero.");

    const typename TypeParam::first_type first_type_zero{0};
    const typename TypeParam::second_type second_type_zero{0};
    EXPECT_FALSE(CmpGreater(first_type_zero, second_type_zero)) << first_type_zero << " > " << second_type_zero;
}

TYPED_TEST_P(CmpTest, CmpGreaterReturnsFalseWithLowestAgainstMax)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description",
        "Check that the lowest value of the first type is not greater than the maximum of the second type.");

    const auto first_type_lowest{std::numeric_limits<typename TypeParam::first_type>::lowest()};
    const auto second_type_max{std::numeric_limits<typename TypeParam::second_type>::max()};
    EXPECT_FALSE(CmpGreater(first_type_lowest, second_type_max)) << first_type_lowest << " > " << second_type_max;
}

TYPED_TEST_P(CmpTest, CmpGreaterReturnsTrueWithMaxAgainstLowest)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description", "Check that the maximum value of the first type is greater than the lowest of the second type.");

    const auto first_type_max{std::numeric_limits<typename TypeParam::first_type>::max()};
    const auto second_type_lowest{std::numeric_limits<typename TypeParam::second_type>::lowest()};
    EXPECT_TRUE(CmpGreater(first_type_max, second_type_lowest)) << first_type_max << " > " << second_type_lowest;
}

TYPED_TEST_P(CmpTest, CmpLessEqualReturnsTrueWithZeroAgainstOne)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that zero is less than or equal to one.");

    const typename TypeParam::first_type first_type_zero{0};
    const typename TypeParam::second_type second_type_one{1};
    EXPECT_TRUE(CmpLessEqual(first_type_zero, second_type_one)) << first_type_zero << " <= " << second_type_one;
}

TYPED_TEST_P(CmpTest, CmpLessEqualReturnsTrueWithZeroAgainstZero)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that zero is less than or equal to zero.");

    const typename TypeParam::first_type first_type_zero{0};
    const typename TypeParam::second_type second_type_zero{0};
    EXPECT_TRUE(CmpLessEqual(first_type_zero, second_type_zero)) << first_type_zero << " <= " << second_type_zero;
}

TYPED_TEST_P(CmpTest, CmpLessEqualReturnsFalseWithOneAgainstZero)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that one is not less than or equal to zero.");

    const typename TypeParam::first_type first_type_one{1};
    const typename TypeParam::second_type second_type_zero{0};
    EXPECT_FALSE(CmpLessEqual(first_type_one, second_type_zero)) << first_type_one << " <= " << second_type_zero;
}

TYPED_TEST_P(CmpTest, CmpLessEqualReturnsTrueWithLowestAgainstHighest)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description",
        "Check that the lowest value of the first type is less than or equal to the highest of the second type.");

    const auto first_type_lowest{std::numeric_limits<typename TypeParam::first_type>::lowest()};
    const auto second_type_max{std::numeric_limits<typename TypeParam::second_type>::max()};
    EXPECT_TRUE(CmpLessEqual(first_type_lowest, second_type_max)) << first_type_lowest << " <= " << second_type_max;
}

TYPED_TEST_P(CmpTest, CmpLessEqualReturnsFalseWithHighestAgainstLowest)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description",
        "Check that the highest value of the first type is not less than or equal to the lowest of the second type.");

    const auto first_type_max{std::numeric_limits<typename TypeParam::first_type>::max()};
    const auto second_type_lowest{std::numeric_limits<typename TypeParam::second_type>::lowest()};
    EXPECT_FALSE(CmpLessEqual(first_type_max, second_type_lowest)) << first_type_max << " <= " << second_type_lowest;
}

TYPED_TEST_P(CmpTest, CmpGreaterEqualReturnsFalseWithZeroAgainstOne)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that zero is not greater than or equal to one.");

    const typename TypeParam::first_type first_type_zero{0};
    const typename TypeParam::second_type second_type_one{1};
    EXPECT_FALSE(CmpGreaterEqual(first_type_zero, second_type_one)) << first_type_zero << " >= " << second_type_one;
}

TYPED_TEST_P(CmpTest, CmpGreaterEqualReturnsTrueWithZeroAgainstZero)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that zero is greater than or equal to zero.");

    const typename TypeParam::first_type first_type_zero{0};
    const typename TypeParam::second_type second_type_zero{0};
    EXPECT_TRUE(CmpGreaterEqual(first_type_zero, second_type_zero)) << first_type_zero << " >= " << second_type_zero;
}

TYPED_TEST_P(CmpTest, CmpGreaterEqualReturnsTrueWithOneAgainstZero)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that one is greater than or equal to zero.");

    const typename TypeParam::first_type first_type_one{1};
    const typename TypeParam::second_type second_type_zero{0};
    EXPECT_TRUE(CmpGreaterEqual(first_type_one, second_type_zero)) << first_type_one << " >= " << second_type_zero;
}

TYPED_TEST_P(CmpTest, CmpGreaterEqualReturnsFalseWithLowestAgainstHighest)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that the lowest value of the first type is not greater than or equal to the "
                         "highest of the second type.");

    const auto first_type_lowest{std::numeric_limits<typename TypeParam::first_type>::lowest()};
    const auto second_type_max{std::numeric_limits<typename TypeParam::second_type>::max()};
    EXPECT_FALSE(CmpGreaterEqual(first_type_lowest, second_type_max)) << first_type_lowest << " >= " << second_type_max;
}

TYPED_TEST_P(CmpTest, CmpGreaterEqualReturnsTrueWithHighestAgainstLowest)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description",
        "Check that the highest value of the first type is greater than or equal to the lowest of the second type.");

    const auto first_type_max{std::numeric_limits<typename TypeParam::first_type>::max()};
    const auto second_type_lowest{std::numeric_limits<typename TypeParam::second_type>::lowest()};
    EXPECT_TRUE(CmpGreaterEqual(first_type_max, second_type_lowest)) << first_type_max << " >= " << second_type_lowest;
}

REGISTER_TYPED_TEST_SUITE_P(CmpTest,
                            CmpEqualReturnsTrueWithBothZero,
                            CmpEqualReturnsFalseWithLowestAgainstOne,
                            CmpEqualReturnsFalseWithOneAgainstLowest,
                            CmpEqualReturnsFalseWithTwoAgainstThree,
                            CmpNotEqualReturnsTrueWithTwoAgainstThree,
                            CmpNotEqualReturnsFalseWithTwoAgainstTwo,
                            CmpNotEqualReturnsTrueWithLowestAgainstHighest,
                            CmpLessReturnsTrueWithZeroAndOne,
                            CmpLessReturnsFalseWithZeroAndZero,
                            CmpLessReturnsFalseWithOneAndZero,
                            CmpLessReturnsTrueWithMinusOneAndZero,
                            CmpLessReturnsFalseWithZeroAndMinusOne,
                            CmpLessReturnsTrueWithLowestAgainstMax,
                            CmpLessReturnsFalseWithMaxAgainstLowest,
                            CmpGreaterReturnsFalseWithZeroAgainstZero,
                            CmpGreaterReturnsFalseWithLowestAgainstMax,
                            CmpGreaterReturnsTrueWithMaxAgainstLowest,
                            CmpLessEqualReturnsTrueWithZeroAgainstOne,
                            CmpLessEqualReturnsTrueWithZeroAgainstZero,
                            CmpLessEqualReturnsFalseWithOneAgainstZero,
                            CmpLessEqualReturnsTrueWithLowestAgainstHighest,
                            CmpLessEqualReturnsFalseWithHighestAgainstLowest,
                            CmpGreaterEqualReturnsFalseWithZeroAgainstOne,
                            CmpGreaterEqualReturnsTrueWithZeroAgainstZero,
                            CmpGreaterEqualReturnsTrueWithOneAgainstZero,
                            CmpGreaterEqualReturnsFalseWithLowestAgainstHighest,
                            CmpGreaterEqualReturnsTrueWithHighestAgainstLowest);

INSTANTIATE_TYPED_TEST_SUITE_P(UnsignedTypes, CmpTest, UnsignedTypePairs, /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(SignedTypes, CmpTest, SignedTypePairs, /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(SignedUnsignedTypes, CmpTest, SignedUnsignedTypePairs, /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(UnsignedSignedTypes, CmpTest, UnsignedSignedTypePairs, /* unused */);

TEST(FloatingTypesSpecialTests, CmpEqualReturnsFalseIfLhsNan)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that NaN on the left does not compare equal to a finite floating-point value.");

    const double lhs{std::numeric_limits<double>::quiet_NaN()};
    const double rhs{0.0};
    const std::int32_t tolerance{0};
    EXPECT_FALSE(CmpEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpEqualReturnsFalseIfRhsNan)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that NaN on the right does not compare equal to a finite floating-point value.");

    const double lhs{0.0};
    const double rhs{std::numeric_limits<double>::quiet_NaN()};
    const std::int32_t tolerance{0};
    EXPECT_FALSE(CmpEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpEqualWithDefaultUlpsDoesRequiresPerfectEquality)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the default zero-ULP tolerance rejects adjacent floating-point values.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::max())};
    const std::int32_t tolerance{0};
    EXPECT_FALSE(CmpEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpEqualWithOneUlpToleranceReturnsTrueIfRhsIsOneUlpHigher)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that one ULP of tolerance accepts adjacent floating-point values.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::max())};
    const std::int32_t tolerance{1};
    EXPECT_TRUE(CmpEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpEqualWithOneUlpToleranceReturnsFalseIfRhsIsTwoUlpsHigher)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that one ULP of tolerance rejects values two ULPs apart.");

    const double lhs{1.0};
    double rhs{lhs};
    const std::int32_t tolerance{1};
    for (auto i{0}; i <= tolerance; ++i)
    {
        rhs = score::cpp::nextafter(rhs, std::numeric_limits<double>::max());
    }
    EXPECT_FALSE(CmpEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpEqualWithOneUlpToleranceReturnsTrueIfRhsIsOneUlpLower)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that one ULP of tolerance accepts adjacent lower floating-point values.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::lowest())};
    const std::int32_t tolerance{1};
    EXPECT_TRUE(CmpEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpEqualWithOneUlpToleranceReturnsFalseIfRhsIsTwoUlpsLower)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that one ULP of tolerance rejects values two ULPs apart below the operand.");

    const double lhs{1.0};
    double rhs{lhs};
    const std::int32_t tolerance{1};
    for (auto i{0}; i <= tolerance; ++i)
    {
        rhs = score::cpp::nextafter(rhs, std::numeric_limits<double>::lowest());
    }
    EXPECT_FALSE(CmpEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpNotEqualWillReturnFalseIfValueWithinUlpBounds)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that values within the configured ULP tolerance are not reported unequal.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::max())};
    const std::int32_t tolerance{1};
    EXPECT_FALSE(CmpNotEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpNotEqualWillReturnTrueIfValueOutsideUlpBounds)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that values outside the configured ULP tolerance are reported unequal.");

    const double lhs{1.0};
    double rhs{lhs};
    const std::int32_t tolerance{1};
    for (auto i{0}; i <= tolerance; ++i)
    {
        rhs = score::cpp::nextafter(rhs, std::numeric_limits<double>::lowest());
    }
    EXPECT_TRUE(CmpNotEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpLessWillReturnTrueIfValueIsOneUlpLower)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the lower of adjacent floating-point values compares less.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::max())};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingTypesSpecialTests, CmpLessWillReturnFalseIfEqual)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that equal floating-point values do not compare less.");

    const double lhs{1.0};
    const double rhs{lhs};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingTypesSpecialTests, CmpGreaterWillReturnTrueIfValueIsOneUlpHigher)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the higher of adjacent floating-point values compares greater.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::lowest())};
    EXPECT_TRUE(CmpGreater(lhs, rhs));
}

TEST(FloatingTypesSpecialTests, CmpGreaterWillReturnFalseIfEqual)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that equal floating-point values do not compare greater.");

    const double lhs{1.0};
    const double rhs{lhs};
    EXPECT_FALSE(CmpGreater(lhs, rhs));
}

TEST(FloatingTypesSpecialTests, CmpGreaterEqualWillReturnTrueIfValueIsOneUlpHigher)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that the greater of adjacent floating-point values compares greater than or equal.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::lowest())};
    const std::int32_t tolerance{0};
    EXPECT_TRUE(CmpGreaterEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpGreaterEqualWillReturnTrueIfEqual)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that equal floating-point values compare greater than or equal.");

    const double lhs{1.0};
    const double rhs{lhs};
    const std::int32_t tolerance{0};
    EXPECT_TRUE(CmpGreaterEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpGreaterEqualWillReturnTrueIfWithinTolerance)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty(
        "Description",
        "Check that configured ULP tolerance includes a nearby floating-point value in greater-or-equal comparison.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::max())};
    std::int32_t tolerance{1};
    EXPECT_TRUE(CmpGreaterEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpGreaterEqualWillReturnFalseIfOutsideTolerance)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that greater-or-equal comparison rejects a value outside the configured ULP tolerance.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::max())};
    const std::int32_t tolerance{0};
    EXPECT_FALSE(CmpGreaterEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpLessEqualWillReturnTrueIfValueIsOneUlpLower)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that the lower of adjacent floating-point values compares less than or equal.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::max())};
    const std::int32_t tolerance{0};
    EXPECT_TRUE(CmpLessEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpLessEqualWillReturnTrueIfEqual)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that equal floating-point values compare less than or equal.");

    const double lhs{1.0};
    const double rhs{lhs};
    const std::int32_t tolerance{0};
    EXPECT_TRUE(CmpLessEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpLessEqualWillReturnTrueIfWithinTolerance)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty(
        "Description",
        "Check that configured ULP tolerance includes a nearby floating-point value in less-or-equal comparison.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::lowest())};
    const std::int32_t tolerance{1};
    EXPECT_TRUE(CmpLessEqual(lhs, rhs, tolerance));
}

TEST(FloatingTypesSpecialTests, CmpLessEqualWillReturnFalseIfOutsideTolerance)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that less-or-equal comparison rejects a value outside the configured ULP tolerance.");

    const double lhs{1.0};
    const double rhs{score::cpp::nextafter(lhs, std::numeric_limits<double>::lowest())};
    const std::int32_t tolerance{0};
    EXPECT_FALSE(CmpLessEqual(lhs, rhs, tolerance));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsIntegralFloatInRangeRhs32WillReturnTrueIfConditionTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that an in-range floating-point value less than an integer compares less.");

    const double lhs{1.0};
    const std::int32_t rhs{2};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhs32RhsIntegralFloatInRangeWillReturnTrueIfConditionTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that an integer less than an in-range floating-point value compares less.");

    const std::int32_t lhs{1};
    const double rhs{2.0};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsIntegralFloatInRangeRhs32WillReturnFalseIfConditionFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that equal in-range floating-point and integer operands do not compare less.");

    const double lhs{1.0};
    const std::int32_t rhs{1};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhs32RhsIntegralFloatInRangeWillReturnFalseIfConditionFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that equal integer and floating-point operands do not compare less.");

    const std::int32_t lhs{1};
    const double rhs{1.0};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsPositiveFractionalFloatInRangeRhs32WillReturnTrueIfConditionTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that a positive fractional value below an integer compares less.");

    const double lhs{0.9};
    const std::int32_t rhs{1};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhs32RhsPositiveFractionalFloatInRangeWillReturnTrueIfConditionTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that an integer below a positive fractional value compares less.");

    const std::int32_t lhs{1};
    const double rhs{1.1};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsPositiveFractionalFloatInRangeRhs32WillReturnFalseIfConditionFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that a positive fractional value above an integer does not compare less.");

    const double lhs{1.1};
    const std::int32_t rhs{1};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhs32RhsPositiveFractionalFloatInRangeWillReturnFalseIfConditionFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that an integer above a positive fractional value does not compare less.");

    const std::int32_t lhs{1};
    const double rhs{0.9};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsNegativeFractionalFloatInRangeRhs32WillReturnTrueIfConditionTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that a negative fractional value below an integer compares less.");

    const double lhs{-1.1};
    const std::int32_t rhs{-1};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhs32RhsNegativeFractionalFloatInRangeWillReturnTrueIfConditionTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that a negative integer below a fractional value compares less.");

    const std::int32_t lhs{-1};
    const double rhs{-0.9};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsNegativeFractionalFloatInRangeRhs32WillReturnFalseIfConditionFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that a negative fractional value above an integer does not compare less.");

    const double lhs{-0.9};
    const std::int32_t rhs{-1};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhs32RhsNegativeFractionalFloatInRangeWillReturnFalseIfConditionFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that a negative integer above a fractional value does not compare less.");

    const std::int32_t lhs{-1};
    const double rhs{-1.1};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsU64RhsIntegralFloatInRangeWillReturnTrueIfConditionTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that an unsigned integer below an in-range floating-point value compares less.");

    const std::uint64_t lhs{1U};
    const double rhs{2.0};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsIntegralFloatInRangeRhsU64WillReturnTrueIfConditionTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that an in-range floating-point value below an unsigned integer compares less.");

    const double lhs{1.0};
    const std::uint64_t rhs{2U};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsU64RhsIntegralFloatInRangeWillReturnFalseIfConditionFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that equal unsigned integer and floating-point operands do not compare less.");

    const std::uint64_t lhs{1U};
    const double rhs{1.0};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsIntegralFloatInRangeRhsU64WillReturnFalseIfConditionFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that equal floating-point and unsigned integer operands do not compare less.");

    const double lhs{1.0};
    const std::uint64_t rhs{1U};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsU64RhsFloatBelowRangeWillReturnFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that unsigned zero is not less than a negative floating-point value.");

    const auto lhs{std::numeric_limits<std::uint64_t>::lowest()};
    const auto rhs{-std::numeric_limits<double>::min()};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsFloatBelowRangeRhsU64WillReturnTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that a negative floating-point value is less than unsigned zero.");

    const auto lhs{-std::numeric_limits<double>::min()};
    const auto rhs{std::numeric_limits<std::uint64_t>::lowest()};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsU64RhsFloatAboveRangeWillReturnTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that the maximum unsigned integer is less than the maximum floating-point value.");

    const auto lhs{std::numeric_limits<std::uint64_t>::max()};
    const auto rhs{std::numeric_limits<double>::max()};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsFloatAboveRangeRhsU64WillReturnFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that the maximum floating-point value is not less than the maximum unsigned integer.");

    const auto lhs{std::numeric_limits<double>::max()};
    const auto rhs{std::numeric_limits<std::uint64_t>::max()};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhs64RhsFloatInRangeWillReturnTrueIfConditionTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that an in-range signed integer below a floating-point value compares less.");

    const std::int64_t lhs{1};
    const double rhs{2.0};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsFloatInRangeRhs64WillReturnTrueIfConditionTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that a floating-point value below an in-range signed integer compares less.");

    const double lhs{1.0};
    const std::int64_t rhs{2};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhs64RhsFloatInRangeWillReturnFalseIfConditionFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that equal signed integer and floating-point operands do not compare less.");

    const std::int64_t lhs{1};
    const double rhs{1.0};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsFloatInRangeRhs64WillReturnFalseIfConditionFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that equal floating-point and signed integer operands do not compare less.");

    const double lhs{1.0};
    const std::int64_t rhs{1};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhs64RhsFloatBelowRangeWillReturnFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the signed minimum is not less than the floating-point minimum.");

    const auto lhs{std::numeric_limits<std::int64_t>::lowest()};
    const auto rhs{std::numeric_limits<double>::lowest()};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsFloatBelowRangeRhs64WillReturnTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the floating-point minimum is less than the signed minimum.");

    const auto lhs{std::numeric_limits<double>::lowest()};
    const auto rhs{std::numeric_limits<std::int64_t>::lowest()};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhs64RhsFloatAboveRangeWillReturnTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the signed maximum is less than the floating-point maximum.");

    const auto lhs{std::numeric_limits<std::int64_t>::max()};
    const auto rhs{std::numeric_limits<double>::max()};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessLhsFloatAboveRangeRhs64WillReturnFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the floating-point maximum is not less than the signed maximum.");

    const auto lhs{std::numeric_limits<double>::max()};
    const auto rhs{std::numeric_limits<std::int64_t>::max()};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessNegativeLhsFloatWithUnsignedRhsWillReturnTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that a negative floating-point value is less than unsigned zero.");

    const auto lhs{-std::numeric_limits<double>::min()};
    const auto rhs{0U};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessUnsignedLhsWithNegativeRhsFloatWillReturnFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that unsigned zero is not less than a negative floating-point value.");

    const auto lhs{0U};
    const auto rhs{-std::numeric_limits<double>::min()};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessNanLhsFloatWithUnsignedRhsWillReturnFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that NaN on the left does not compare less than an unsigned value.");

    const auto lhs{std::numeric_limits<double>::quiet_NaN()};
    const auto rhs{0U};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessUnsignedLhsWithNanRhsFloatWillReturnFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that an unsigned value does not compare less than NaN on the right.");

    const auto lhs{0U};
    const auto rhs{std::numeric_limits<double>::quiet_NaN()};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessNegativeInfinityLhsFloatWithUnsignedRhsWillReturnTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that negative infinity compares less than an unsigned value.");

    const auto lhs{-std::numeric_limits<double>::infinity()};
    const auto rhs{0U};
    EXPECT_TRUE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessInfinityLhsFloatWithUnsignedRhsWillReturnFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that positive infinity does not compare less than an unsigned value.");

    const auto lhs{std::numeric_limits<double>::infinity()};
    const auto rhs{0U};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessUnsignedLhsWithNegativeInfinityRhsFloatWillReturnFalse)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that an unsigned value does not compare less than negative infinity.");

    const auto lhs{0U};
    const auto rhs{-std::numeric_limits<double>::infinity()};
    EXPECT_FALSE(CmpLess(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpLessUnsignedLhsWithPositiveInfinityRhsFloatWillReturnTrue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that positive infinity compares greater than the maximum 8-bit unsigned value.");

    const auto lhs{std::numeric_limits<double>::infinity()};
    const std::uint8_t rhs{std::numeric_limits<std::uint8_t>::max()};
    EXPECT_TRUE(CmpGreater(lhs, rhs));
}

TEST(FloatingIntegralTypesTests, CmpEqualLhsFloatRhs64WillCheckPerfectEqualityByDefault)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that mixed floating/integer equality uses exact equality by default.");

    const std::int32_t tolerance{0};
    const double lhs_equal{1.0};
    const std::int64_t rhs{1};
    EXPECT_TRUE(CmpEqual(lhs_equal, rhs, tolerance));

    const auto lhs_unequal{score::cpp::nextafter(lhs_equal, 0.0)};
    EXPECT_FALSE(CmpEqual(lhs_unequal, rhs, tolerance));
}

TEST(FloatingIntegralTypesTests, CmpEqualLhsFloatRhs64WithOneUlpBelowWillSucceedWithValuesInBounds)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that one ULP of tolerance accepts a nearby floating value equal to an integer.");

    const std::int64_t rhs{1};
    const auto lhs_unequal{score::cpp::nextafter(static_cast<double>(rhs), 0.0)};
    const std::int32_t tolerance{1};
    EXPECT_TRUE(CmpEqual(lhs_unequal, rhs, tolerance));
}

TEST(FloatingIntegralTypesTests, CmpEqualLhsFloatRhs64WithOneUlpAboveWillSucceedWithValuesInBounds)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that one ULP of tolerance accepts a nearby floating value above an integer.");

    const std::int64_t rhs{1};
    const auto lhs_unequal{score::cpp::nextafter(static_cast<double>(rhs), 2.0)};
    const std::int32_t tolerance{1};
    EXPECT_TRUE(CmpEqual(lhs_unequal, rhs, tolerance));
}

TEST(FloatingIntegralTypesTests, CmpEqualLhs64RhsFloatForwardsCorrectlyToCmpEqualLhsFloatRhsInt)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that reversing mixed comparison operand types preserves equality results.");

    const std::int32_t tolerance{0};
    const std::int64_t lhs{1};
    const double rhs_equal{1.0};
    EXPECT_TRUE(CmpEqual(lhs, rhs_equal, tolerance));

    const auto rhs_unequal{score::cpp::nextafter(rhs_equal, 0.0)};
    EXPECT_FALSE(CmpEqual(lhs, rhs_unequal, tolerance));
}

TEST(FloatingIntegralTypesTests, CmpEqualReturnsFalseWhenComparedWithNan)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that a mixed floating/integer comparison with NaN is not equal.");

    const std::int32_t tolerance{0};
    const auto lhs{std::numeric_limits<double>::quiet_NaN()};
    const std::int64_t rhs{1};
    EXPECT_FALSE(CmpEqual(lhs, rhs, tolerance));
}

TEST(FloatingIntegralTypesTests, CmpNotEqualLhsFloatRhsIntForwardsCorrectlyToCmpEqual)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that mixed floating/integer inequality follows equality and ULP-tolerance results.");

    std::int32_t tolerance{0};
    const double lhs_equal{1.0};
    const std::int64_t rhs{1};
    EXPECT_FALSE(CmpNotEqual(lhs_equal, rhs, tolerance));

    const auto lhs_unequal{score::cpp::nextafter(lhs_equal, 0.0)};
    EXPECT_TRUE(CmpNotEqual(lhs_unequal, rhs, tolerance));

    tolerance = 1;
    EXPECT_FALSE(CmpNotEqual(lhs_unequal, rhs, tolerance));
}

TEST(FloatingIntegralTypesTests, CmpNotEqualLhsIntRhsFloatForwardsCorrectlyToCmpEqual)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that reversing mixed comparison operand types preserves inequality and tolerance results.");

    std::int32_t tolerance{0};
    const std::int64_t lhs{1};
    const double rhs_equal{1.0};
    EXPECT_FALSE(CmpNotEqual(lhs, rhs_equal, tolerance));

    const auto rhs_unequal{score::cpp::nextafter(rhs_equal, 0.0)};
    EXPECT_TRUE(CmpNotEqual(lhs, rhs_unequal, tolerance));

    tolerance = 1;
    EXPECT_FALSE(CmpNotEqual(lhs, rhs_unequal, tolerance));
}

TEST(FloatingIntegralTypesTests, CmpGreaterLhsFloatRhsIntForwardsCorrectlyToCmpLess)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty(
        "Description",
        "Check that greater-than comparison handles a floating-point left operand and integer right operand.");

    const double lhs_unequal{1.1};
    const std::int64_t rhs{1};
    EXPECT_TRUE(CmpGreater(lhs_unequal, rhs));

    const double lhs_equal{1.0};
    EXPECT_FALSE(CmpGreater(lhs_equal, rhs));
}

TEST(FloatingIntegralTypesTests, CmpGreaterLhsIntRhsFloatForwardsCorrectlyToCmpLess)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty(
        "Description",
        "Check that greater-than comparison handles an integer left operand and floating-point right operand.");

    const std::int64_t lhs{1};
    const double rhs_unequal{0.9};
    EXPECT_TRUE(CmpGreater(lhs, rhs_unequal));

    const double rhs_equal{1.0};
    EXPECT_FALSE(CmpGreater(lhs, rhs_equal));
}

TEST(FloatingIntegralTypesTests, CmpLessEqualLhsFloatRhs64RForwardsCorrectlyToCmpEqualAndCmpLess)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty(
        "Description",
        "Check that less-or-equal comparison handles a floating-point left operand and signed integer right operand.");

    std::int32_t tolerance{0};
    const double lhs_equal{1.0};
    const std::int64_t rhs{1};
    EXPECT_TRUE(CmpLessEqual(lhs_equal, rhs, tolerance));

    const double lhs_higher{score::cpp::nextafter(lhs_equal, 2.0)};
    EXPECT_FALSE(CmpLessEqual(lhs_higher, rhs, tolerance));

    const auto lhs_lower{score::cpp::nextafter(lhs_equal, 0.0)};
    EXPECT_TRUE(CmpLessEqual(lhs_lower, rhs, tolerance));

    tolerance = 1;
    EXPECT_TRUE(CmpLessEqual(lhs_higher, rhs, tolerance));
}

TEST(FloatingIntegralTypesTests, CmpLessEqualLhs64RhsFloatForwardsCorrectlyToCmpEqualAndCmpLess)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty(
        "Description",
        "Check that less-or-equal comparison handles a signed integer left operand and floating-point right operand.");

    std::int32_t tolerance{0};
    const std::int64_t lhs{1};
    const double rhs_equal{1.0};
    EXPECT_TRUE(CmpLessEqual(lhs, rhs_equal, tolerance));

    const double rhs_higher{score::cpp::nextafter(rhs_equal, 2.0)};
    EXPECT_TRUE(CmpLessEqual(lhs, rhs_higher, tolerance));

    const auto rhs_lower{score::cpp::nextafter(rhs_equal, 0.0)};
    EXPECT_FALSE(CmpLessEqual(lhs, rhs_lower, tolerance));

    tolerance = 1;
    EXPECT_TRUE(CmpLessEqual(lhs, rhs_lower, tolerance));
}

TEST(FloatingIntegralTypesTests, CmpGreaterEqualLhsFloatRhs64RForwardsCorrectlyToCmpEqualAndCmpGreater)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that greater-or-equal comparison handles a floating-point left operand and signed "
                   "integer right operand.");

    std::int32_t tolerance{0};
    const double lhs_equal{1.0};
    const std::int64_t rhs{1};
    EXPECT_TRUE(CmpGreaterEqual(lhs_equal, rhs, tolerance));

    const double lhs_higher{score::cpp::nextafter(lhs_equal, 2.0)};
    EXPECT_TRUE(CmpGreaterEqual(lhs_higher, rhs, tolerance));

    const auto lhs_lower{score::cpp::nextafter(lhs_equal, 0.0)};
    EXPECT_FALSE(CmpGreaterEqual(lhs_lower, rhs, tolerance));

    tolerance = 1;
    EXPECT_TRUE(CmpGreaterEqual(lhs_lower, rhs, tolerance));
}

TEST(FloatingIntegralTypesTests, CmpGreaterEqualLhs64RhsFloatForwardsCorrectlyToCmpEqualAndCmpGreater)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that greater-or-equal comparison handles a signed integer left operand and "
                   "floating-point right operand.");

    std::int32_t tolerance{0};
    const std::int64_t lhs{1};
    const double rhs_equal{1.0};
    EXPECT_TRUE(CmpGreaterEqual(lhs, rhs_equal, tolerance));

    const double rhs_higher{score::cpp::nextafter(rhs_equal, 2.0)};
    EXPECT_FALSE(CmpGreaterEqual(lhs, rhs_higher, tolerance));

    const auto rhs_lower{score::cpp::nextafter(rhs_equal, 0.0)};
    EXPECT_TRUE(CmpGreaterEqual(lhs, rhs_lower, tolerance));

    tolerance = 1;
    EXPECT_TRUE(CmpGreaterEqual(lhs, rhs_higher, tolerance));
}

}  // namespace
}  // namespace score::safe_math
