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
#include "score/language/safecpp/safe_math/details/division/division.h"
#include "score/language/safecpp/safe_math/details/return_mode_test_helper.h"
#include "score/language/safecpp/safe_math/details/test_type_collection.h"
#include "score/language/safecpp/safe_math/return_mode.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <type_traits>

namespace score::safe_math
{
namespace
{
template <typename TypePairAndMode>
class DivisionMultipleTypesTest : public ::testing::Test
{
};

TYPED_TEST_SUITE_P(DivisionMultipleTypesTest);

TYPED_TEST_P(DivisionMultipleTypesTest, DivisionWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "requirements-analysis");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that exact integral division returns the quotient.");

    using TPair = typename TypeParam::TypePair;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto max{std::numeric_limits<typename TPair::first_type>::max()};
    const typename TPair::first_type val1{max - static_cast<typename TPair::first_type>(1)};
    const typename TPair::second_type val2{2};
    using ExpectedType = typename TPair::first_type;
    Helper::ExpectSuccess(Divide<kMode>(val1, val2), static_cast<ExpectedType>((max - 1) / 2));
}

TYPED_TEST_P(DivisionMultipleTypesTest, DivisionWithRoundingReturnsError)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that an integral division with a remainder reports implicit rounding.");

    using TPair = typename TypeParam::TypePair;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename TPair::first_type val1{3};
    const typename TPair::second_type val2{2};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Divide<kMode>(val1, val2);
        },
        ErrorCode::kImplicitRounding);
}

TYPED_TEST_P(DivisionMultipleTypesTest, DivisionByZeroReturnsError)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that division by an integral zero divisor reports an error.");

    using TPair = typename TypeParam::TypePair;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename TPair::first_type val1{3};
    const typename TPair::second_type val2{0};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Divide<kMode>(val1, val2);
        },
        ErrorCode::kDivideByZero);
}

REGISTER_TYPED_TEST_SUITE_P(DivisionMultipleTypesTest,
                            DivisionWorks,
                            DivisionWithRoundingReturnsError,
                            DivisionByZeroReturnsError);

INSTANTIATE_TYPED_TEST_SUITE_P(UnsignedTypes,
                               DivisionMultipleTypesTest,
                               typename WithBothModesPairs<UnsignedTypePairs>::type,
                               /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(SignedTypes,
                               DivisionMultipleTypesTest,
                               typename WithBothModesPairs<SignedTypePairs>::type,
                               /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(SignedUnsignedTypes,
                               DivisionMultipleTypesTest,
                               typename WithBothModesPairs<SignedUnsignedTypePairs>::type,
                               /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(UnsignedSignedTypes,
                               DivisionMultipleTypesTest,
                               typename WithBothModesPairs<UnsignedSignedTypePairs>::type,
                               /* unused */);

template <typename TypePairAndMode>
class DivisionUnsignedSignedTest : public ::testing::Test
{
};

TYPED_TEST_SUITE_P(DivisionUnsignedSignedTest);

TYPED_TEST_P(DivisionUnsignedSignedTest, DivisionWithPositiveSignWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that dividing an unsigned value by a positive signed value returns the quotient.");

    using TPair = typename TypeParam::TypePair;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename TPair::first_type val1{6};
    const typename TPair::second_type val2{2};
    using ExpectedType = typename TPair::first_type;
    Helper::ExpectSuccess(Divide<kMode>(val1, val2), ExpectedType{3});
}

TYPED_TEST_P(DivisionUnsignedSignedTest, DivisionWithNegativeSignWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description", "Check that dividing an unsigned value by a negative signed value returns the signed quotient.");

    using TPair = typename TypeParam::TypePair;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename TPair::first_type val1{6};
    const typename TPair::second_type val2{-2};
    const auto result = Divide<kMode, std::int8_t>(val1, val2);
    Helper::ExpectSuccess(result, std::int8_t{-3});
}

REGISTER_TYPED_TEST_SUITE_P(DivisionUnsignedSignedTest, DivisionWithPositiveSignWorks, DivisionWithNegativeSignWorks);

INSTANTIATE_TYPED_TEST_SUITE_P(UnsignedSignedTypes,
                               DivisionUnsignedSignedTest,
                               typename WithBothModesPairs<UnsignedSignedTypePairs>::type,
                               /* unused */);

template <typename TypePairAndMode>
class DivisionSignedUnsignedTest : public ::testing::Test
{
};

TYPED_TEST_SUITE_P(DivisionSignedUnsignedTest);

TYPED_TEST_P(DivisionSignedUnsignedTest, DivisionWithPositiveSignWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that dividing a signed value by an unsigned value returns the quotient.");

    using TPair = typename TypeParam::TypePair;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename TPair::first_type val1{6};
    const typename TPair::second_type val2{2};
    using ExpectedType = typename TPair::first_type;
    Helper::ExpectSuccess(Divide<kMode>(val1, val2), ExpectedType{3});
}

TYPED_TEST_P(DivisionSignedUnsignedTest, DivisionWithNegativeSignWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description",
        "Check that dividing a negative signed value by a positive unsigned value returns the signed quotient.");

    using TPair = typename TypeParam::TypePair;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename TPair::first_type val1{-6};
    const typename TPair::second_type val2{2};
    const auto result = Divide<kMode, std::int8_t>(val1, val2);
    Helper::ExpectSuccess(result, std::int8_t{-3});
}

REGISTER_TYPED_TEST_SUITE_P(DivisionSignedUnsignedTest, DivisionWithPositiveSignWorks, DivisionWithNegativeSignWorks);

INSTANTIATE_TYPED_TEST_SUITE_P(SignedUnsignedTypes,
                               DivisionSignedUnsignedTest,
                               typename WithBothModesPairs<SignedUnsignedTypePairs>::type,
                               /* unused */);

template <typename ModeConstant>
class DivisionFloatingPointsTest : public ::testing::Test
{
};

using ReturnModes = ::testing::Types<std::integral_constant<ReturnMode, ReturnMode::kReturnResultOnError>,
                                     std::integral_constant<ReturnMode, ReturnMode::kAbortOnError>>;

TYPED_TEST_SUITE(DivisionFloatingPointsTest, ReturnModes, /* unused */);

TYPED_TEST(DivisionFloatingPointsTest, CanDivideTwoFloats)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "requirements-analysis");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that dividing two floating-point values returns the quotient.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const double lhs{6.51};
    const double rhs{2.1};
    const auto result = Divide<kMode>(lhs, rhs);
    Helper::ExpectSuccess(result, lhs / rhs);
}

TYPED_TEST(DivisionFloatingPointsTest, DivisionByZeroReturnsError)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that a floating-point zero divisor reports an error.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const double lhs{1.0};
    const auto rhs{0.0};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Divide<kMode>(lhs, rhs);
        },
        ErrorCode::kDivideByZero);
}

TYPED_TEST(DivisionFloatingPointsTest, CanDivideFloatWithInteger)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that dividing a floating-point value by an integer returns the quotient.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const double lhs{3.1};
    const std::uint32_t rhs{2U};
    const auto result = Divide<kMode>(lhs, rhs);
    Helper::ExpectSuccess(result, 1.55);
}

TYPED_TEST(DivisionFloatingPointsTest, DivisionFailsIfRhsIntegerCanNotBeRepresentedInFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that division reports implicit rounding when the integer operand cannot be "
                         "represented in the floating-point type.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const double lhs{3.1};
    const auto rhs{std::numeric_limits<std::uint64_t>::max()};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Divide<kMode>(lhs, rhs);
        },
        ErrorCode::kImplicitRounding);
}

TYPED_TEST(DivisionFloatingPointsTest, CanDivideIntegerWithFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that dividing an integer by a floating-point value returns the quotient.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const std::uint32_t lhs{2U};
    const double rhs{0.5};
    const auto result = Divide<kMode>(lhs, rhs);
    Helper::ExpectSuccess(result, 4.0);
}

TYPED_TEST(DivisionFloatingPointsTest, CanDivideIntegerWithVerySmallFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description",
        "Check that division by a very small nonzero floating-point value returns the representable quotient.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const std::uint32_t lhs{2U};
    const double rhs{0.0000000001};
    const auto result = Divide<kMode>(lhs, rhs);
    Helper::ExpectSuccess(result, 2.0e10);
}

TYPED_TEST(DivisionFloatingPointsTest, DivisionFailsIfLhsIntegerCanNotBeRepresentedInFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that division reports implicit rounding when the integer left operand cannot be "
                         "represented in the floating-point type.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto lhs{std::numeric_limits<std::uint64_t>::max()};
    const double rhs{3.1};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Divide<kMode>(lhs, rhs);
        },
        ErrorCode::kImplicitRounding);
}

TEST(DivideTypefirstConvenienceOverloadTest, DivideWithExplicitReturnTypeUsesDefaultReturnMode)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "interface-test");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that the explicit-result-type division overload returns the requested result type.");

    using Helper = ReturnModeTestHelper<ReturnMode::kReturnResultOnError>;

    const std::int32_t lhs{6};
    const std::int32_t rhs{2};
    const auto result = Divide<std::int64_t>(lhs, rhs);
    Helper::ExpectSuccess(result, std::int64_t{3});
}

TEST(DivideTypefirstConvenienceOverloadTest, DivideWithRoundingWithExplicitReturnTypeReturnsError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty(
        "Description",
        "Check that the explicit-result-type division overload reports rounding when the quotient is non-integral.");

    using Helper = ReturnModeTestHelper<ReturnMode::kReturnResultOnError>;

    const std::int32_t lhs{7};
    const std::int32_t rhs{2};
    const auto result = Divide<std::int32_t>(lhs, rhs);
    Helper::ExpectError(result, ErrorCode::kImplicitRounding);
}

}  // namespace
}  // namespace score::safe_math
