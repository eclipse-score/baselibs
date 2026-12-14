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
#include "score/language/safecpp/safe_math/details/cast/cast.h"
#include "score/language/safecpp/safe_math/details/return_mode_test_helper.h"
#include "score/language/safecpp/safe_math/details/test_type_collection.h"
#include "score/language/safecpp/safe_math/return_mode.h"

#include <gtest/gtest.h>

#include <cmath>

namespace score::safe_math
{
namespace
{
template <typename TypeAndMode>
class CastTest : public ::testing::Test
{
};

TYPED_TEST_SUITE_P(CastTest);

TYPED_TEST_P(CastTest, CastMinimumWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that casting the minimum shared range value between supported types preserves it.");

    using TypePair = typename TypeParam::TypePair;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto min_1 = std::numeric_limits<typename TypePair::first_type>::lowest();
    const auto min_2 = std::numeric_limits<typename TypePair::second_type>::lowest();

    typename TypePair::first_type value_to_be_cast{};
    if (CmpGreaterEqual(min_1, min_2))
    {
        value_to_be_cast = min_1;
    }
    else
    {
        value_to_be_cast = static_cast<typename TypePair::first_type>(min_2);
    }

    Helper::ExpectSuccess(Cast<kMode, typename TypePair::second_type>(value_to_be_cast),
                          static_cast<typename TypePair::second_type>(value_to_be_cast));
}

TYPED_TEST_P(CastTest, CastMaximumWorks)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that casting the maximum shared range value between supported types preserves it.");

    using TypePair = typename TypeParam::TypePair;
    constexpr auto kMode = TypeParam::kMode;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto max_1 = std::numeric_limits<typename TypePair::first_type>::max();
    const auto max_2 = std::numeric_limits<typename TypePair::second_type>::max();

    typename TypePair::first_type value_to_be_cast{};
    if (CmpLessEqual(max_1, max_2))
    {
        value_to_be_cast = max_1;
    }
    else
    {
        value_to_be_cast = static_cast<typename TypePair::first_type>(max_2);
    }

    Helper::ExpectSuccess(Cast<kMode, typename TypePair::second_type>(value_to_be_cast),
                          static_cast<typename TypePair::second_type>(value_to_be_cast));
}

REGISTER_TYPED_TEST_SUITE_P(CastTest, CastMinimumWorks, CastMaximumWorks);

INSTANTIATE_TYPED_TEST_SUITE_P(UnsignedTypes, CastTest, WithBothModesPairs<UnsignedTypePairs>::type, /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(SignedTypes, CastTest, WithBothModesPairs<SignedTypePairs>::type, /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(SignedUnsignedTypes, CastTest, WithBothModesPairs<SignedUnsignedTypePairs>::type,
                               /* unused */);
INSTANTIATE_TYPED_TEST_SUITE_P(UnsignedSignedTypes, CastTest, WithBothModesPairs<UnsignedSignedTypePairs>::type,
                               /* unused */);

TEST(CastErrorMinimumExceededTest, CastMinimumLimitExceededReturnsError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that casting below the destination minimum reports an error.");

    const auto min = std::numeric_limits<std::int16_t>::lowest();
    const auto value_to_be_cast = static_cast<std::int32_t>(min) - 1;

    const auto result = Cast<std::int16_t>(value_to_be_cast);
    ASSERT_FALSE(result.has_value()) << "Value: " << result.value();
    EXPECT_EQ(result.error(), ErrorCode::kExceedsNumericLimits);
}

TEST(CastErrorMaximumExceededTest, CastMaximumLimitExceededReturnsError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that casting above the destination maximum reports an error.");

    const auto max = std::numeric_limits<std::int16_t>::max();
    const auto value_to_be_cast = static_cast<std::int32_t>(max) + 1;

    const auto result = Cast<std::int16_t>(value_to_be_cast);
    ASSERT_FALSE(result.has_value()) << "Value: " << result.value();
    EXPECT_EQ(result.error(), ErrorCode::kExceedsNumericLimits);
}

// Floating-to-Floating tests (templated for both modes)
using ReturnModes = ::testing::Types<std::integral_constant<ReturnMode, ReturnMode::kReturnResultOnError>,
                                     std::integral_constant<ReturnMode, ReturnMode::kAbortOnError>>;

template <typename ModeConstant>
class FloatingToFloatingTest : public ::testing::Test
{
};

TYPED_TEST_SUITE(FloatingToFloatingTest, ReturnModes, /* unused */);

TYPED_TEST(FloatingToFloatingTest, CanCastNan)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that casting NaN between floating-point types preserves NaN.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto result = Cast<kMode, double>(nan);
    Helper::ExpectHasValue(result);
    EXPECT_TRUE(std::isnan(Helper::GetValue(result)));
}

TYPED_TEST(FloatingToFloatingTest, CanCastInfinity)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that casting positive infinity between floating-point types preserves infinity.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto infinity = std::numeric_limits<double>::infinity();
    const auto result = Cast<kMode, double>(infinity);
    Helper::ExpectHasValue(result);
    EXPECT_TRUE(std::isinf(Helper::GetValue(result)));
}

TYPED_TEST(FloatingToFloatingTest, CanCastNegativeInfinity)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "equivalence-classes");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that casting negative infinity preserves its sign and infinite value.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto infinity = -std::numeric_limits<double>::infinity();
    const auto result = Cast<kMode, double>(infinity);
    Helper::ExpectHasValue(result);
    EXPECT_TRUE(std::signbit(Helper::GetValue(result)));
    EXPECT_TRUE(std::isinf(Helper::GetValue(result)));
}

TYPED_TEST(FloatingToFloatingTest, CanCastFromDoubleToFloatWhenNotLoosingPrecision)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that an exactly representable double value casts to float without error.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto min_float = std::numeric_limits<float>::min();
    const auto result = Cast<kMode, float>(static_cast<double>(min_float));
    Helper::ExpectSuccess(result, min_float);
}

TEST(FloatingToFloatingErrorTest, ExceedingMaximumOfResultTypeWillReturnError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that a floating-point value just above the destination maximum reports an error.");

    const auto max_float = static_cast<double>(std::numeric_limits<float>::max());
    const auto exceeding_float = std::nextafter(max_float, std::numeric_limits<double>::max());
    const auto result = Cast<float>(exceeding_float);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kExceedsNumericLimits);
}

TEST(FloatingToFloatingErrorTest, ExceedingMinimumOfResultTypeWillReturnError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that a floating-point value below the destination minimum reports an error.");

    const auto min_float = static_cast<double>(std::numeric_limits<float>::lowest());
    const auto exceeding_float = std::nextafter(min_float, std::numeric_limits<double>::lowest());
    const auto result = Cast<float>(exceeding_float);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kExceedsNumericLimits);
}

TEST(FloatingToFloatingErrorTest, CastFromDoubleToFloatWillReturnErrorWhenLoosingPrecision)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that casting a value requiring implicit rounding reports an error.");

    const auto min_float = std::numeric_limits<float>::min();
    const auto exceeding_float = std::nextafter(static_cast<double>(min_float), std::numeric_limits<double>::lowest());
    const auto result = Cast<float>(exceeding_float);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kImplicitRounding);
}

// FloatingToIntegral tests (templated for both modes)
template <typename ModeConstant>
class FloatingToIntegralTest : public ::testing::Test
{
};

TYPED_TEST_SUITE(FloatingToIntegralTest, ReturnModes, /* unused */);

TYPED_TEST(FloatingToIntegralTest, CanCastIntegralValue)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "requirements-analysis");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description", "Check that an exactly integral floating-point value casts to an integer.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const double to_be_casted{3.0};
    const auto result = Cast<kMode, std::uint8_t>(to_be_casted);
    Helper::ExpectSuccess(result, std::uint8_t{3U});
}

TEST(FloatingToIntegralErrorTest, CastExceedingMinimumWillReturnError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty(
        "Description",
        "Check that a negative floating-point value outside the unsigned destination range reports an error.");

    const double to_be_casted{-std::numeric_limits<double>::min()};
    const auto result = Cast<std::uint8_t>(to_be_casted);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kExceedsNumericLimits);
}

TEST(FloatingToIntegralErrorTest, CastExceedingMaximumWillReturnError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description",
                   "Check that a floating-point value above the integer destination maximum reports an error.");

    const double to_be_casted{static_cast<double>(std::numeric_limits<std::uint8_t>::max()) + 1.0};
    const auto result = Cast<std::uint8_t>(to_be_casted);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kExceedsNumericLimits);
}

TEST(FloatingToIntegralErrorTest, CastingNonIntegralValueReturnsError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that casting a non-integral floating-point value reports implicit rounding.");

    const double integral_float{3.0};
    const auto non_integral_float = std::nextafter(integral_float, std::numeric_limits<double>::lowest());
    const auto result = Cast<std::uint8_t>(non_integral_float);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kImplicitRounding);
}

TEST(FloatingToIntegralErrorTest, CastingNanReturnsError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that casting NaN to an integer reports an error.");

    const auto nan{std::numeric_limits<double>::quiet_NaN()};
    const auto result = Cast<std::uint8_t>(nan);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kExceedsNumericLimits);
}

TEST(FloatingToIntegralErrorTest, CastingPositiveInfinityReturnsError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that casting positive infinity to an integer reports an error.");

    const auto infinity{std::numeric_limits<double>::infinity()};
    const auto result = Cast<std::uint8_t>(infinity);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kExceedsNumericLimits);
}

TEST(FloatingToIntegralErrorTest, CastingNegativeInfinityReturnsError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty("Description", "Check that casting negative infinity to an integer reports an error.");

    const auto infinity{-std::numeric_limits<double>::infinity()};
    const auto result = Cast<std::uint8_t>(infinity);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kExceedsNumericLimits);
}

// IntegralToFloating tests (templated for both modes)
template <typename ModeConstant>
class IntegralToFloatingTest : public ::testing::Test
{
};

TYPED_TEST_SUITE(IntegralToFloatingTest, ReturnModes, /* unused */);

TYPED_TEST(IntegralToFloatingTest, CastingRepresentableValueReturnsCastedValue)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "requirements-analysis");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    this->RecordProperty("Description",
                         "Check that casting a representable integer to floating point preserves its value.");

    constexpr auto kMode = TypeParam::value;
    using Helper = ReturnModeTestHelper<kMode>;

    const auto representable_value{1U};
    const auto result = Cast<kMode, double>(representable_value);
    Helper::ExpectSuccess(result, 1.0);
}

TEST(IntegralToFloatingErrorTest, CastingUnrepresentableValueReturnsError)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__safe_math");
    RecordProperty(
        "Description",
        "Check that casting an integer not exactly representable in the floating-point type reports an error.");

    const auto unrepresentable_value{std::numeric_limits<std::uint64_t>::max()};
    const auto result = Cast<double>(unrepresentable_value);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kImplicitRounding);
}

}  // namespace
}  // namespace score::safe_math
