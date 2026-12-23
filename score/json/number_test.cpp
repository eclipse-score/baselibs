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
#include "score/json/number.h"

#include "score/quality/compiler_warnings/warnings.h"

#include "gtest/gtest.h"

#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace score::json
{
namespace
{

template <typename T>
void ExpectValue(const score::Result<T>& result, const T expected)
{
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), expected);
}

template <typename Result>
void ExpectWrongType(const Result& result)
{
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::kWrongType);
}

template <typename Result>
void ExpectOutOfRange(const Result& result)
{
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::kOutOfRange);
}

// Returns 2^digits of Integer, the smallest power of two above its maximum.
template <typename Integer>
double GetUpperBound()
{
    return std::ldexp(1.0, std::numeric_limits<Integer>::digits);
}

template <typename Integer>
void ExpectIntegralLimitsConvert()
{
    constexpr Integer kMin{std::numeric_limits<Integer>::min()};
    constexpr Integer kMax{std::numeric_limits<Integer>::max()};
    // The largest double below 2^digits that is integral: the maximum itself for up to 53 digits.
    const double largest_integral_double{std::floor(std::nextafter(GetUpperBound<Integer>(), 0.0))};

    ExpectValue(Number{kMin}.As<Integer>(), kMin);
    ExpectValue(Number{kMax}.As<Integer>(), kMax);
    ExpectValue(Number{static_cast<std::int64_t>(kMin)}.As<Integer>(), kMin);
    ExpectValue(Number{static_cast<std::uint64_t>(kMax)}.As<Integer>(), kMax);
    ExpectValue(Number{static_cast<double>(kMin)}.As<Integer>(), kMin);
    ExpectValue(Number{largest_integral_double}.As<Integer>(), static_cast<Integer>(largest_integral_double));
}

template <typename Integer>
void ExpectBeyondLimitsOutOfRange()
{
    constexpr Integer kMin{std::numeric_limits<Integer>::min()};
    constexpr Integer kMax{std::numeric_limits<Integer>::max()};
    constexpr double kNegativeInfinity{-std::numeric_limits<double>::infinity()};

    if constexpr (static_cast<std::uint64_t>(kMax) < std::numeric_limits<std::uint64_t>::max())
    {
        ExpectOutOfRange(Number{static_cast<std::uint64_t>(kMax) + 1U}.As<Integer>());
    }
    if constexpr (std::is_unsigned_v<Integer>)
    {
        ExpectOutOfRange(Number{std::int64_t{-1}}.As<Integer>());
    }
    else if constexpr (static_cast<std::int64_t>(kMin) > std::numeric_limits<std::int64_t>::min())
    {
        ExpectOutOfRange(Number{static_cast<std::int64_t>(kMin) - 1}.As<Integer>());
    }
    ExpectOutOfRange(Number{GetUpperBound<Integer>()}.As<Integer>());
    ExpectOutOfRange(Number{std::nextafter(static_cast<double>(kMin), kNegativeInfinity)}.As<Integer>());
}

TEST(NumberTest, ConvertsIntegralNumbersAtIntegerTypeLimits)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__integral_number_conversion");
    RecordProperty("Description",
                   "Check that the minimum and maximum of every integer type convert to that type, as integers and as "
                   "floating-point numbers, including the largest integral double below the upper bound of the type.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    ExpectIntegralLimitsConvert<std::uint8_t>();
    ExpectIntegralLimitsConvert<std::uint16_t>();
    ExpectIntegralLimitsConvert<std::uint32_t>();
    ExpectIntegralLimitsConvert<std::uint64_t>();
    ExpectIntegralLimitsConvert<std::int8_t>();
    ExpectIntegralLimitsConvert<std::int16_t>();
    ExpectIntegralLimitsConvert<std::int32_t>();
    ExpectIntegralLimitsConvert<std::int64_t>();
}

TEST(NumberTest, ConvertsIntegralNumbersRegardlessOfConstructionType)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__integral_number_conversion");
    RecordProperty("Description",
                   "Check that the integral value 5 converts to every integer type, whatever type the number was "
                   "constructed from.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ExpectValue(Number{std::int32_t{5}}.As<std::uint32_t>(), std::uint32_t{5});
    ExpectValue(Number{std::int64_t{5}}.As<std::uint8_t>(), std::uint8_t{5});
    ExpectValue(Number{std::uint64_t{5}}.As<std::int8_t>(), std::int8_t{5});
    ExpectValue(Number{std::uint8_t{5}}.As<std::int64_t>(), std::int64_t{5});
    ExpectValue(Number{5.0F}.As<std::uint16_t>(), std::uint16_t{5});
    ExpectValue(Number{-5.0}.As<std::int16_t>(), std::int16_t{-5});
    ExpectValue(Number{-0.0}.As<std::uint8_t>(), std::uint8_t{0});
}

TEST(NumberTest, ReturnsOutOfRangeJustBeyondIntegerTypeLimits)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__out_of_range_error");
    RecordProperty("Description",
                   "Check that integers and floating-point numbers one step beyond the limits of every integer type "
                   "return an out-of-range error.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    ExpectBeyondLimitsOutOfRange<std::uint8_t>();
    ExpectBeyondLimitsOutOfRange<std::uint16_t>();
    ExpectBeyondLimitsOutOfRange<std::uint32_t>();
    ExpectBeyondLimitsOutOfRange<std::uint64_t>();
    ExpectBeyondLimitsOutOfRange<std::int8_t>();
    ExpectBeyondLimitsOutOfRange<std::int16_t>();
    ExpectBeyondLimitsOutOfRange<std::int32_t>();
    ExpectBeyondLimitsOutOfRange<std::int64_t>();
}

TEST(NumberTest, ReturnsOutOfRangeForValueOutsideRequestedType)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__out_of_range_error");
    RecordProperty("Description",
                   "Check that requesting a number as a type whose range does not include it returns an out-of-range "
                   "error, also for fractional values beyond the limits and infinity.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    ExpectOutOfRange(Number{255.5}.As<std::uint8_t>());
    ExpectOutOfRange(Number{-128.5}.As<std::int8_t>());
    ExpectOutOfRange(Number{std::numeric_limits<double>::infinity()}.As<std::int64_t>());
    ExpectOutOfRange(Number{-std::numeric_limits<double>::infinity()}.As<std::uint64_t>());
    ExpectOutOfRange(Number{std::numeric_limits<double>::max()}.As<float>());
    ExpectOutOfRange(Number{std::numeric_limits<double>::lowest()}.As<float>());
    ExpectOutOfRange(Number{std::uint8_t{2}}.As<bool>());
    ExpectOutOfRange(Number{std::int8_t{-1}}.As<bool>());
    ExpectOutOfRange(Number{2.0}.As<bool>());
}

TEST(NumberTest, ReturnsWrongTypeForFractionalNumberAsInteger)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__fractional_number_error");
    RecordProperty("Description",
                   "Check that numbers with a fractional part within the range of an integer type return a wrong-type "
                   "error when requested as that type.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    ExpectWrongType(Number{0.5}.As<std::uint8_t>());
    ExpectWrongType(Number{254.5}.As<std::uint8_t>());
    ExpectWrongType(Number{-0.5}.As<std::int8_t>());
    ExpectWrongType(Number{-127.5F}.As<std::int8_t>());
    ExpectWrongType(Number{std::numeric_limits<double>::denorm_min()}.As<std::uint64_t>());
    ExpectWrongType(Number{4503599627370495.5}.As<std::int64_t>());
    ExpectWrongType(Number{0.5}.As<bool>());
}

TEST(NumberTest, ReturnsWrongTypeForNanAsInteger)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__type_compatibility");
    RecordProperty("Description", "Check that NaN converts only to floating-point types.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "error-guessing");

    const Number nan{std::numeric_limits<double>::quiet_NaN()};
    ExpectWrongType(nan.As<std::uint8_t>());
    ExpectWrongType(nan.As<std::uint64_t>());
    ExpectWrongType(nan.As<std::int8_t>());
    ExpectWrongType(nan.As<std::int64_t>());
    ExpectWrongType(nan.As<bool>());
    ASSERT_TRUE(nan.As<float>().has_value());
    EXPECT_TRUE(std::isnan(nan.As<float>().value()));
    ASSERT_TRUE(nan.As<double>().has_value());
    EXPECT_TRUE(std::isnan(nan.As<double>().value()));
}

TEST(NumberTest, ConvertsOnlyZeroAndOneToBool)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__type_compatibility");
    RecordProperty("Description",
                   "Check that integers and floating-point numbers with the value 0 or 1 convert to bool.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    ExpectValue(Number{std::uint64_t{0}}.As<bool>(), false);
    ExpectValue(Number{std::int32_t{1}}.As<bool>(), true);
    ExpectValue(Number{-0.0}.As<bool>(), false);
    ExpectValue(Number{1.0F}.As<bool>(), true);
}

TEST(NumberTest, ConvertsIntegersToFloatingPointTypesOnlyIfExact)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__inexact_integer_error");
    RecordProperty("Description",
                   "Check that integers convert to float and double if exactly representable, also beyond 2^24 and "
                   "2^53, and otherwise return a wrong-type error.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    constexpr std::uint64_t kFloatExactLimit{std::uint64_t{1} << 24U};
    constexpr std::uint64_t kDoubleExactLimit{std::uint64_t{1} << 53U};
    constexpr std::uint64_t kUint64Max{std::numeric_limits<std::uint64_t>::max()};
    constexpr std::int64_t kInt64Min{std::numeric_limits<std::int64_t>::min()};
    constexpr std::int64_t kInt64Max{std::numeric_limits<std::int64_t>::max()};

    ExpectValue(Number{std::uint32_t{70000}}.As<float>(), 70000.0F);
    ExpectValue(Number{kFloatExactLimit}.As<float>(), 16777216.0F);
    ExpectWrongType(Number{kFloatExactLimit + 1U}.As<float>());
    ExpectValue(Number{kFloatExactLimit + 2U}.As<float>(), 16777218.0F);
    ExpectWrongType(Number{-static_cast<std::int64_t>(kFloatExactLimit) - 1}.As<float>());
    ExpectWrongType(Number{std::numeric_limits<std::uint32_t>::max()}.As<float>());
    ExpectValue(Number{kInt64Min}.As<float>(), -9223372036854775808.0F);
    ExpectWrongType(Number{kUint64Max}.As<float>());

    ExpectValue(Number{std::uint64_t{5000000000}}.As<double>(), 5000000000.0);
    ExpectValue(Number{kDoubleExactLimit}.As<double>(), 9007199254740992.0);
    ExpectWrongType(Number{kDoubleExactLimit + 1U}.As<double>());
    ExpectValue(Number{kDoubleExactLimit + 2U}.As<double>(), 9007199254740994.0);
    ExpectValue(Number{std::uint64_t{1} << 63U}.As<double>(), 9223372036854775808.0);
    ExpectWrongType(Number{kInt64Max}.As<double>());
    ExpectValue(Number{kInt64Min}.As<double>(), -9223372036854775808.0);
    ExpectWrongType(Number{kUint64Max}.As<double>());
}

TEST(NumberTest, RoundsFloatingPointNumbersToFloat)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__float_rounding");
    RecordProperty("Description",
                   "Check that floating-point numbers within the range of float are rounded to the nearest float, "
                   "including integral values beyond 2^24, tiny values, infinity and NaN.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    ExpectValue(Number{0.1}.As<float>(), 0.1F);
    ExpectValue(Number{16777217.0}.As<float>(), 16777216.0F);
    ExpectValue(Number{16777219.0}.As<float>(), 16777220.0F);
    ExpectValue(Number{1e-300}.As<float>(), 0.0F);
    ExpectValue(Number{static_cast<double>(std::numeric_limits<float>::max())}.As<float>(),
                std::numeric_limits<float>::max());
    ExpectValue(Number{std::numeric_limits<double>::infinity()}.As<float>(), std::numeric_limits<float>::infinity());
    ExpectValue(Number{0.1}.As<double>(), 0.1);
}

TEST(NumberTest, ComparesIntegersByValue)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__number_equality");
    RecordProperty("Description",
                   "Check that integers with the same value are equal regardless of signedness and construction type, "
                   "and integers with different values are not.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    EXPECT_TRUE(Number{std::uint8_t{5}} == Number{std::int64_t{5}});
    EXPECT_TRUE(Number{std::int32_t{5}} == Number{std::uint64_t{5}});
    EXPECT_TRUE(Number{std::int8_t{-5}} == Number{std::int64_t{-5}});
    EXPECT_TRUE(Number{std::int16_t{0}} == Number{std::uint32_t{0}});
    EXPECT_FALSE(Number{std::uint8_t{5}} == Number{std::uint8_t{6}});
    EXPECT_FALSE(Number{std::int8_t{-5}} == Number{std::uint8_t{5}});
    EXPECT_FALSE(Number{std::numeric_limits<std::int64_t>::min()} == Number{std::uint64_t{1} << 63U});
}

TEST(NumberTest, ComparesFloatingPointNumbersByValue)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__number_equality");
    RecordProperty("Description",
                   "Check that floating-point numbers are equal only with the same value, without tolerance, that NaN "
                   "is unequal to itself and that both zeros are equal.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    EXPECT_TRUE(Number{0.1} == Number{0.1});
    EXPECT_TRUE(Number{0.1F} == Number{static_cast<double>(0.1F)});
    EXPECT_FALSE(Number{0.1F} == Number{0.1});
    EXPECT_FALSE(Number{1e-20} == Number{2e-20});
    EXPECT_FALSE(Number{1.0} == Number{std::nextafter(1.0, 2.0)});
    EXPECT_TRUE(Number{0.0} == Number{-0.0});
    const Number nan{std::numeric_limits<double>::quiet_NaN()};
    EXPECT_FALSE(nan == nan);
}

TEST(NumberTest, ComparesIntegerAndFloatingPointNumberByValue)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__number_equality");
    RecordProperty("Description",
                   "Check that an integer and a floating-point number are equal exactly if they have the same value, "
                   "also beyond 2^53 and at the 64-bit limits.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    constexpr std::uint64_t kDoubleExactLimit{std::uint64_t{1} << 53U};

    EXPECT_TRUE(Number{std::uint8_t{5}} == Number{5.0});
    EXPECT_TRUE(Number{5.0F} == Number{std::int32_t{5}});
    EXPECT_TRUE(Number{std::int64_t{-5}} == Number{-5.0});
    EXPECT_TRUE(Number{std::uint64_t{0}} == Number{-0.0});
    EXPECT_FALSE(Number{std::uint8_t{5}} == Number{5.5});
    EXPECT_FALSE(Number{-5.5} == Number{std::int64_t{-5}});
    EXPECT_TRUE(Number{std::uint64_t{1} << 60U} == Number{1152921504606846976.0});
    EXPECT_FALSE(Number{kDoubleExactLimit + 1U} == Number{static_cast<double>(kDoubleExactLimit)});
    EXPECT_FALSE(Number{std::numeric_limits<std::uint64_t>::max()} == Number{18446744073709551616.0});
    EXPECT_TRUE(Number{std::numeric_limits<std::int64_t>::min()} == Number{-9223372036854775808.0});
    EXPECT_FALSE(Number{std::uint64_t{0}} == Number{std::numeric_limits<double>::quiet_NaN()});
}

enum class StoredType : std::uint8_t
{
    kUnsigned,
    kSigned,
    kDouble,
};

StoredType GetStoredType(const Number& number)
{
    return number.Visit([](const auto value) noexcept {
        using Stored = std::decay_t<decltype(value)>;
        static_assert(std::is_same_v<Stored, std::uint64_t> || std::is_same_v<Stored, std::int64_t> ||
                      std::is_same_v<Stored, double>);
        if constexpr (std::is_same_v<Stored, std::uint64_t>)
        {
            return StoredType::kUnsigned;
        }
        else if constexpr (std::is_same_v<Stored, std::int64_t>)
        {
            return StoredType::kSigned;
        }
        else
        {
            return StoredType::kDouble;
        }
    });
}

TEST(NumberTest, StoresNonNegativeIntegersUnsignedNegativeIntegersSignedAndOtherValuesAsDouble)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__number_storage");
    RecordProperty("Description",
                   "Check that Visit passes non-negative integers as std::uint64_t, negative integers as std::int64_t "
                   "and float and double values as double, regardless of the construction type.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    EXPECT_EQ(GetStoredType(Number{std::int8_t{0}}), StoredType::kUnsigned);
    EXPECT_EQ(GetStoredType(Number{std::int32_t{5}}), StoredType::kUnsigned);
    EXPECT_EQ(GetStoredType(Number{std::numeric_limits<std::uint64_t>::max()}), StoredType::kUnsigned);
    EXPECT_EQ(GetStoredType(Number{std::int16_t{-1}}), StoredType::kSigned);
    EXPECT_EQ(GetStoredType(Number{std::numeric_limits<std::int64_t>::min()}), StoredType::kSigned);
    EXPECT_EQ(GetStoredType(Number{5.0}), StoredType::kDouble);
    EXPECT_EQ(GetStoredType(Number{0.1F}), StoredType::kDouble);

    // A float value is stored as the equal double.
    ExpectValue(Number{0.1F}.As<double>(), static_cast<double>(0.1F));
}

TEST(NumberTest, DeprecatedArithmeticTypeConstructsEqualNumber)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__number_storage, comp_req__json__number_equality");
    RecordProperty("Description",
                   "Check that numbers constructed through the deprecated ArithmeticType constructor are stored and "
                   "compare like numbers constructed from the arithmetic value.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    DISABLE_WARNING_PUSH
    DISABLE_WARNING_DEPRECATED
    const Number negative{ArithmeticType{std::int16_t{-5}}};
    const Number non_negative{ArithmeticType{std::int8_t{5}}};
    const Number floating{ArithmeticType{0.1F}};
    DISABLE_WARNING_POP

    EXPECT_EQ(GetStoredType(negative), StoredType::kSigned);
    EXPECT_TRUE(negative == Number{-5});
    EXPECT_EQ(GetStoredType(non_negative), StoredType::kUnsigned);
    EXPECT_TRUE(non_negative == Number{5});
    EXPECT_TRUE(floating == Number{0.1F});
}

}  // namespace
}  // namespace score::json
