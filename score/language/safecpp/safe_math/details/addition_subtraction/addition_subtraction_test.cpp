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
#include "score/language/safecpp/safe_math/details/addition_subtraction/addition_subtraction.h"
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
// Helper to extract value type from Result<T> or return T if it's a plain type
template <typename T>
struct ExtractValueType
{
    using type = T;
};

template <typename T>
struct ExtractValueType<Result<T>>
{
    using type = T;
};

template <typename T>
using ExtractValueType_t = typename ExtractValueType<T>::type;

template <typename TypeAndMode>
class AddTest : public ::testing::Test
{
};

TYPED_TEST_SUITE(AddTest, WithBothModes<UnsignedTypes>::type, /* unused */);

TYPED_TEST(AddTest, AddingTwoUnsignedWithoutOverflowWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "requirements-analysis");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that adding two unsigned values with a representable sum returns the sum.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const Type val1{1};
    const Type val2{2};
    Helper::ExpectSuccess(Add<kMode>(val1, val2), static_cast<Type>(val1 + val2));
}

TYPED_TEST(AddTest, AddingTwoUnsignedWithOverflowThrowsError)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that adding one to the maximum unsigned value reports overflow.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const Type val1{std::numeric_limits<Type>::max()};
    const Type val2{1};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Add<kMode>(val1, val2);
        },
        ErrorCode::kExceedsNumericLimits);
}

TYPED_TEST(AddTest, AddingTwoUnsignedWithTooSmallResultTypeThrowsError)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that an addition exceeding the explicitly selected result type reports overflow.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    if constexpr (std::is_same_v<Type, std::uint8_t>)
    {
        GTEST_SKIP() << "Skipping, because there is no smaller result type than the input type";
    }
    const Type val1{std::numeric_limits<Type>::max()};
    const Type val2{1};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Add<kMode, std::uint8_t>(val1, val2);
        },
        ErrorCode::kExceedsNumericLimits);
}

TYPED_TEST(AddTest, AddingUnsignedWithPositiveSignedWithoutOverflowWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description", "Check that adding a positive signed value to an unsigned value returns the representable sum.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const Type val1{1};
    const typename std::make_signed_t<Type> val2{2};
    Helper::ExpectSuccess(Add<kMode>(val1, val2), static_cast<Type>(val1 + val2));
}

TYPED_TEST(AddTest, AddingUnsignedWithPositiveSignedWithOverflowReturnsError)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that a mixed-sign addition beyond the unsigned maximum reports overflow.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const Type val1{std::numeric_limits<Type>::max()};
    const typename std::make_signed_t<Type> val2{1};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Add<kMode>(val1, val2);
        },
        ErrorCode::kExceedsNumericLimits);
}

TYPED_TEST(AddTest, AddingUnsignedWithNegativeSignedWithoutOverflowOrUnderflowWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description",
        "Check that adding a negative signed value to an unsigned value returns the representable signed result.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const Type val1{1};
    const typename std::make_signed_t<Type> val2{-2};
    Helper::ExpectSuccess(Add<kMode, typename std::make_signed_t<Type>>(val1, val2),
                          typename std::make_signed_t<Type>{-1});
}

TYPED_TEST(AddTest, AddingUnsignedWithNegativeSignedWithUnderflowReturnsError)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that adding a negative value below the unsigned range reports underflow.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const Type val1{std::numeric_limits<Type>::min()};
    const typename std::make_signed_t<Type> val2{-1};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Add<kMode, Type>(val1, val2);
        },
        ErrorCode::kExceedsNumericLimits);
}

TYPED_TEST(AddTest, AddingSignedWithUnsignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that adding a signed value to an unsigned value returns the representable sum.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename std::make_signed_t<Type> val1{1};
    const Type val2{2};
    using ExpectedType = ExtractValueType_t<decltype(Add<kMode>(val1, val2))>;
    Helper::ExpectSuccess(Add<kMode>(val1, val2), static_cast<ExpectedType>(3));
}

TYPED_TEST(AddTest, AddingPositiveSignedWithPositiveSignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that adding two positive signed values returns their sum.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename std::make_signed_t<Type> val1{1};
    const typename std::make_signed_t<Type> val2{2};
    Helper::ExpectSuccess(Add<kMode>(val1, val2), typename std::make_signed_t<Type>{3});
}

TYPED_TEST(AddTest, AddingSignedWithNegativeSignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that adding a negative signed value returns the expected signed sum.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename std::make_signed_t<Type> val1{1};
    const typename std::make_signed_t<Type> val2{-2};
    Helper::ExpectSuccess(Add<kMode>(val1, val2), typename std::make_signed_t<Type>{-1});
}

template <typename TypePairWithModeParam>
class AdditionMultipleTypesTest : public ::testing::Test
{
};

TYPED_TEST_SUITE_P(AdditionMultipleTypesTest);

TYPED_TEST_P(AdditionMultipleTypesTest, AdditionWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that addition returns the correct result for supported integral type pairs.");

    using TypePair = typename TypeParam::TypePair;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename TypePair::first_type val1{2};
    const typename TypePair::second_type val2{3};
    using ExpectedType = ExtractValueType_t<decltype(Add<kMode>(val1, val2))>;
    Helper::ExpectSuccess(Add<kMode>(val1, val2), static_cast<ExpectedType>(5));
}

REGISTER_TYPED_TEST_SUITE_P(AdditionMultipleTypesTest, AdditionWorks);

INSTANTIATE_TYPED_TEST_SUITE_P(UnsignedTypesReturnResult,
                               AdditionMultipleTypesTest,
                               WithBothModesPairs<UnsignedTypePairs>::type,
                               /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(SignedTypesReturnResult,
                               AdditionMultipleTypesTest,
                               WithBothModesPairs<SignedTypePairs>::type,
                               /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(SignedToUnsignedTypesReturnResult,
                               AdditionMultipleTypesTest,
                               WithBothModesPairs<SignedUnsignedTypePairs>::type,
                               /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(UnsignedToSignedTypesReturnResult,
                               AdditionMultipleTypesTest,
                               WithBothModesPairs<UnsignedSignedTypePairs>::type,
                               /* unused */);

// Floating-point tests (templated for both modes)
using ReturnModes = ::testing::Types<std::integral_constant<ReturnMode, ReturnMode::kReturnResultOnError>,
                                     std::integral_constant<ReturnMode, ReturnMode::kAbortOnError>>;

template <typename ModeConstant>
class AdditionFloatingPointsTest : public ::testing::Test
{
};

TYPED_TEST_SUITE(AdditionFloatingPointsTest, ReturnModes, /* unused */);

TYPED_TEST(AdditionFloatingPointsTest, CanAddTwoFloats)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "requirements-analysis");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that adding two floating-point values returns their sum.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const double lhs{2.0};
    const double rhs{3.1};
    const auto result = Add<kMode>(lhs, rhs);
    Helper::ExpectSuccess(result, lhs + rhs);
}

TYPED_TEST(AdditionFloatingPointsTest, CanAddFloatWithInteger)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that adding an integer to a floating-point value returns the representable sum.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const double lhs{3.1};
    const std::uint32_t rhs{2U};
    const auto result = Add<kMode>(lhs, rhs);
    Helper::ExpectSuccess(result, 5.1);
}

TYPED_TEST(AdditionFloatingPointsTest, AdditionFailsIfIntegerCanNotBeRepresentedInFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that addition reports implicit rounding when the integer operand cannot be "
                         "represented in the floating-point type.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const double lhs{3.1};
    const auto rhs{std::numeric_limits<std::uint64_t>::max()};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Add<kMode>(lhs, rhs);
        },
        ErrorCode::kImplicitRounding);
}

TYPED_TEST(AdditionFloatingPointsTest, CanAddIntegerWithFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that adding a floating-point value to an integer returns the representable sum.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const std::uint32_t lhs{2U};
    const double rhs{3.1};
    const auto result = Add<kMode>(lhs, rhs);
    Helper::ExpectSuccess(result, 5.1);
}

template <typename TypeWithModeParam>
class SubtractTest : public ::testing::Test
{
};

TYPED_TEST_SUITE(SubtractTest, WithBothModes<UnsignedTypes>::type, /* unused */);

TYPED_TEST(SubtractTest, SubtractBiggerUnsignedFromSmallerUnsignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that subtracting a larger unsigned value returns the representable negative result.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const Type val1{1U};
    const Type val2{2U};
    Helper::ExpectSuccess(Subtract<kMode, std::int8_t>(val1, val2), std::int8_t{-1});
}

TYPED_TEST(SubtractTest, SubtractEqualUnsignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that subtracting equal unsigned values returns zero.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const Type val1{2U};
    const Type val2{2U};
    Helper::ExpectSuccess(Subtract<kMode>(val1, val2), Type{0});
}

TYPED_TEST(SubtractTest, SubtractSmallerUnsignedFromBiggerUnsignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that subtracting a smaller unsigned value returns the positive difference.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const Type val1{2U};
    const Type val2{1U};
    Helper::ExpectSuccess(Subtract<kMode>(val1, val2), Type{1});
}

TYPED_TEST(SubtractTest, SubtractNegativeSignedFromUnsignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that subtracting a negative signed value from an unsigned value returns the sum.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const Type val1{2U};
    const typename std::make_signed_t<Type> val2{-1};
    Helper::ExpectSuccess(Subtract<kMode>(val1, val2), Type{3});
}

TYPED_TEST(SubtractTest, SubtractPositiveSignedFromUnsignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description", "Check that subtracting a positive signed value from an unsigned value returns the difference.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const Type val1{2U};
    const typename std::make_signed_t<Type> val2{1};
    Helper::ExpectSuccess(Subtract<kMode>(val1, val2), Type{1});
}

TYPED_TEST(SubtractTest, SubtractUnsignedFromPositiveSignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that subtracting an unsigned value can reach the minimum signed result exactly.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename std::make_signed_t<Type> val1{0};
    const Type val2{static_cast<Type>(std::numeric_limits<typename std::make_signed_t<Type>>::max()) + 1U};
    Helper::ExpectSuccess(Subtract<kMode>(val1, val2), std::numeric_limits<typename std::make_signed_t<Type>>::min());
}

TYPED_TEST(SubtractTest, SubtractUnsignedFromNegativeSignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that subtracting an unsigned value can reach the minimum signed result exactly.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto lowest{std::numeric_limits<typename std::make_signed_t<Type>>::lowest()};
    const Type val2{2U};
    const auto val1{lowest + static_cast<typename std::make_signed_t<Type>>(val2)};
    using ExpectedType = ExtractValueType_t<decltype(Subtract<kMode>(val1, val2))>;
    Helper::ExpectSuccess(Subtract<kMode>(val1, val2), static_cast<ExpectedType>(lowest));
}

TEST(SubtractTestAddition, SubtractUnsignedFromNegativeSignedReturnsErrorOnOverflow)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that subtracting the maximum unsigned value from a negative signed value reports overflow.");

    const std::int32_t val1{-1};
    const auto val2{std::numeric_limits<std::uint64_t>::max()};
    const auto result = Subtract(val1, val2);
    ASSERT_FALSE(result.has_value()) << "Value: " << result.value();
    EXPECT_EQ(result.error(), ErrorCode::kExceedsNumericLimits);
}

TYPED_TEST(SubtractTest, SubtractNegativeSignedFromSignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that subtracting a negative signed value returns the expected sum.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename std::make_signed_t<Type> val1{0};
    const typename std::make_signed_t<Type> val2{-2};
    using ExpectedType = ExtractValueType_t<decltype(Subtract<kMode>(val1, val2))>;
    Helper::ExpectSuccess(Subtract<kMode>(val1, val2), static_cast<ExpectedType>(Abs(val2)));
}

TYPED_TEST(SubtractTest, SubtractLowestNegativeSignedFromSignedWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that subtracting the lowest signed value returns its representable magnitude.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto lowest{std::numeric_limits<typename std::make_signed_t<Type>>::lowest()};
    const typename std::make_signed_t<Type> val1{0};
    const auto val2{lowest};
    Helper::ExpectSuccess(Subtract<kMode, Type>(val1, val2), Abs(val2));
}

TYPED_TEST(SubtractTest, SubtractPositiveSignedMaximumFromSignedZeroWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that subtracting the maximum signed value from zero returns its negative.");

    using Type = typename TypeParam::Type;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto max{std::numeric_limits<typename std::make_signed_t<Type>>::max()};
    const typename std::make_signed_t<Type> val1{0};
    const auto val2{max};
    auto expected_result = Negate<kMode>(max);
    Helper::ExpectSuccess(Subtract<kMode>(val1, val2), Helper::GetValue(expected_result));
}

template <typename TypePairWithModeParam>
class SubtractionMultipleTypesTest : public ::testing::Test
{
};

TYPED_TEST_SUITE_P(SubtractionMultipleTypesTest);

TYPED_TEST_P(SubtractionMultipleTypesTest, SubtractionWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that subtraction returns the correct result for supported integral type pairs.");

    using TypePair = typename TypeParam::TypePair;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const typename TypePair::first_type val1{3};
    const typename TypePair::second_type val2{2};
    Helper::ExpectSuccess(Subtract<kMode>(val1, val2), typename TypePair::first_type{1});
}

REGISTER_TYPED_TEST_SUITE_P(SubtractionMultipleTypesTest, SubtractionWorks);

INSTANTIATE_TYPED_TEST_SUITE_P(UnsignedTypesReturnResult,
                               SubtractionMultipleTypesTest,
                               WithBothModesPairs<UnsignedTypePairs>::type,
                               /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(SignedTypesReturnResult,
                               SubtractionMultipleTypesTest,
                               WithBothModesPairs<SignedTypePairs>::type,
                               /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(SignedToUnsignedTypesReturnResult,
                               SubtractionMultipleTypesTest,
                               WithBothModesPairs<SignedUnsignedTypePairs>::type,
                               /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(UnsignedToSignedTypesReturnResult,
                               SubtractionMultipleTypesTest,
                               WithBothModesPairs<UnsignedSignedTypePairs>::type,
                               /* unused */);

template <typename ModeConstant>
class SubtractionFloatingPointsTest : public ::testing::Test
{
};

TYPED_TEST_SUITE(SubtractionFloatingPointsTest, ReturnModes, /* unused */);

TYPED_TEST(SubtractionFloatingPointsTest, CanSubtractTwoFloats)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "requirements-analysis");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that subtracting two floating-point values returns their difference.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const double lhs{3.1};
    const double rhs{2.2};
    const auto result = Subtract<kMode>(lhs, rhs);
    Helper::ExpectSuccess(result, lhs - rhs);
}

TYPED_TEST(SubtractionFloatingPointsTest, CanSubtractIntegerFromFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description",
        "Check that subtracting an integer from a floating-point value returns the representable difference.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const double lhs{3.1};
    const std::uint32_t rhs{2U};
    const auto result = Subtract<kMode>(lhs, rhs);
    Helper::ExpectSuccess(result, 1.1);
}

TYPED_TEST(SubtractionFloatingPointsTest, SubtractionFailsIfRhsIntegerCanNotBeRepresentedInFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that subtraction reports implicit rounding when the integer operand cannot be "
                         "represented in the floating-point type.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const double lhs{3.1};
    const auto rhs{std::numeric_limits<std::uint64_t>::max()};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Subtract<kMode>(lhs, rhs);
        },
        ErrorCode::kImplicitRounding);
}

TYPED_TEST(SubtractionFloatingPointsTest, CanSubtractFloatFromInteger)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty(
        "Description",
        "Check that subtracting a floating-point value from an integer returns the expected difference.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const std::uint32_t lhs{2U};
    const double rhs{3.1};
    const auto result = Subtract<kMode>(lhs, rhs);
    Helper::ExpectSuccess(result, -1.1);
}

TYPED_TEST(SubtractionFloatingPointsTest, SubtractionFailsIfLhsIntegerCanNotBeRepresentedInFloat)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that subtraction reports implicit rounding when the integer left operand cannot "
                         "be represented in the floating-point type.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto lhs{std::numeric_limits<std::uint64_t>::max()};
    const double rhs{3.1};
    Helper::ExpectErrorFromOperation(
        [&]() {
            return Subtract<kMode>(lhs, rhs);
        },
        ErrorCode::kImplicitRounding);
}

TEST(AddTypefirstConvenienceOverloadTest, AddWithExplicitReturnTypeUsesDefaultReturnMode)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "interface-test");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that the explicit-result-type addition overload returns the requested result type.");

    using Helper = ReturnModeTestHelper<ReturnMode::kReturnResultOnError>;

    const std::int32_t val1{2};
    const std::int32_t val2{3};
    const auto result = Add<std::int64_t>(val1, val2);
    Helper::ExpectSuccess(result, std::int64_t{5});
}

TEST(AddTypefirstConvenienceOverloadTest, AddOverflowWithExplicitReturnTypeReturnsError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the explicit-result-type addition overload reports overflow.");

    using Helper = ReturnModeTestHelper<ReturnMode::kReturnResultOnError>;

    const std::int32_t val1{std::numeric_limits<std::int32_t>::max()};
    const std::int32_t val2{1};
    const auto result = Add<std::int32_t>(val1, val2);
    Helper::ExpectError(result, ErrorCode::kExceedsNumericLimits);
}

TEST(SubtractTypefirstConvenienceOverloadTest, SubtractWithExplicitReturnTypeUsesDefaultReturnMode)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "interface-test");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that the explicit-result-type subtraction overload returns the requested result type.");

    using Helper = ReturnModeTestHelper<ReturnMode::kReturnResultOnError>;

    const std::int32_t val1{5};
    const std::int32_t val2{3};
    const auto result = Subtract<std::int64_t>(val1, val2);
    Helper::ExpectSuccess(result, std::int64_t{2});
}

TEST(SubtractTypefirstConvenienceOverloadTest, SubtractUnderflowWithExplicitReturnTypeReturnsError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that the explicit-result-type subtraction overload reports underflow.");

    using Helper = ReturnModeTestHelper<ReturnMode::kReturnResultOnError>;

    const std::uint32_t val1{0U};
    const std::uint32_t val2{1U};
    const auto result = Subtract<std::uint32_t>(val1, val2);
    Helper::ExpectError(result, ErrorCode::kExceedsNumericLimits);
}

}  // namespace
}  // namespace score::safe_math
