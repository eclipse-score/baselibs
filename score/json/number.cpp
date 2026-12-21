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

#include "number.h"

#include <cstdint>
#include <limits>

#include <score/assert.hpp>
#include <score/math.hpp>

namespace score::json
{
namespace
{

static_assert(std::numeric_limits<float>::is_iec559 && std::numeric_limits<double>::is_iec559, "IEEE-754 required");

// 2^digits of Integer, the smallest power of two above the maximum of Integer, exactly representable in Floating.
template <typename Integer, typename Floating>
constexpr Floating kIntegerUpperBound{
    static_cast<Floating>(std::uint64_t{1} << static_cast<std::uint32_t>(std::numeric_limits<Integer>::digits - 1)) *
    Floating{2}};

template <typename Floating>
constexpr bool IsInfinite(const Floating value) noexcept
{
    return (value > std::numeric_limits<Floating>::max()) || (value < std::numeric_limits<Floating>::lowest());
}

// Returns whether the integral part of value fits into Integer; false for NaN.
template <typename Integer, typename Floating>
constexpr bool IsWithinIntegerRange(const Floating value) noexcept
{
    return (value >= static_cast<Floating>(std::numeric_limits<Integer>::min())) &&
           (value < kIntegerUpperBound<Integer, Floating>);
}

// Returns whether value lies outside the range of Out, regardless of the precision of Out.
template <typename Out, typename In>
constexpr bool IsOutOfRange(const In value) noexcept
{
    if constexpr (std::is_floating_point_v<Out>)
    {
        // Every integer lies within the range of float, so only an overflow to infinity is out of range.
        if constexpr (std::is_floating_point_v<In>)
        {
            return (!IsInfinite(value)) && IsInfinite(static_cast<Out>(value));
        }
        else
        {
            return false;
        }
    }
    else if constexpr (std::is_integral_v<In>)
    {
        if constexpr (std::is_signed_v<In>)
        {
            if (value < In{0})
            {
                return std::is_unsigned_v<Out> ||
                       (static_cast<std::int64_t>(value) < static_cast<std::int64_t>(std::numeric_limits<Out>::min()));
            }
        }
        return static_cast<std::uint64_t>(value) > static_cast<std::uint64_t>(std::numeric_limits<Out>::max());
    }
    else
    {
        // NaN fails every comparison and is therefore not out of range.
        const bool below_range{value < static_cast<In>(std::numeric_limits<Out>::lowest())};
        if constexpr (std::numeric_limits<Out>::digits <= std::numeric_limits<In>::digits)
        {
            // The maximum of Out is exactly representable in In.
            return below_range || (value > static_cast<In>(std::numeric_limits<Out>::max()));
        }
        else
        {
            // The maximum of Out is not representable in In, but 2^digits is.
            // The values of In below 2^digits are integers not above the maximum of Out.
            return below_range || (value >= kIntegerUpperBound<Out, In>);
        }
    }
}

// Returns whether value converts to Out without changing it.
template <typename Out, typename In>
constexpr bool IsLosslessCast(const In value) noexcept
{
    if constexpr (std::is_same_v<Out, In>)
    {
        // Same type: always lossless.
        return true;
    }
    else if constexpr (std::is_same_v<Out, bool>)
    {
        // To bool: only 0 and 1.
        return score::cpp::equals_bitexact(value, In{0}) || score::cpp::equals_bitexact(value, In{1});
    }
    else if constexpr (std::is_integral_v<In> && std::is_integral_v<Out>)
    {
        // Integer to integer: the value must lie within the range of Out.
        return !IsOutOfRange<Out>(value);
    }
    else if constexpr (std::is_integral_v<In>)
    {
        // Integer to floating point: the value must be exactly representable in Out.
        // The range check makes the cast back defined, because rounding can reach 2^64.
        const Out converted{static_cast<Out>(value)};
        return IsWithinIntegerRange<In>(converted) && (static_cast<In>(converted) == value);
    }
    else if constexpr (std::is_integral_v<Out>)
    {
        // Floating point to integer: the value must be integral and within the range of Out.
        // The range check makes the cast below defined and also rejects NaN.
        return IsWithinIntegerRange<Out>(value) &&
               score::cpp::equals_bitexact(static_cast<In>(static_cast<Out>(value)), value);
    }
    else
    {
        // Floating point to floating point: precision loss and underflow are accepted, overflow to infinity is not.
        return IsInfinite(value) || !IsInfinite(static_cast<Out>(value));
    }
}

template <typename Out, typename In>
score::Result<Out> TryLosslessCast(const In value)
{
    if (IsLosslessCast<Out>(value))
    {
        if constexpr (std::is_same_v<Out, bool> && std::is_floating_point_v<In>)
        {
            // static_cast<bool> would compare implicitly with 0, which triggers -Wfloat-equal.
            return !score::cpp::equals_bitexact(value, In{0});
        }
        else
        {
            return static_cast<Out>(value);
        }
    }
    if (IsOutOfRange<Out>(value))
    {
        return score::MakeUnexpected(Error::kOutOfRange);
    }
    return score::MakeUnexpected(Error::kWrongType);
}

// Returns whether integer and floating have the same mathematical value.
template <typename Integer>
bool IsEqualValue(const Integer integer, const double floating) noexcept
{
    return IsLosslessCast<Integer>(floating) && (static_cast<Integer>(floating) == integer);
}

}  // namespace

// std::visit throws std::bad_variant_access if as-variant(value_i).valueless_by_exception() is true
// this case cannot occur, because every alternative is trivially copyable
// coverity[autosar_cpp14_a15_5_3_violation]
Number::Number(const detail::LegacyArithmeticType& value)
    : value_{std::visit(
          [](const auto legacy_value) noexcept {
              return ToStorage(legacy_value);
          },
          value)}
{
}

// std::visit throws std::bad_variant_access if as-variant(value_i).valueless_by_exception() is true
// this case is already handled inside an assertion
// coverity[autosar_cpp14_a15_5_3_violation]
bool operator==(const Number& lhs, const Number& rhs) noexcept
{
    SCORE_LANGUAGE_FUTURECPP_ASSERT_PRD(!lhs.value_.valueless_by_exception());
    SCORE_LANGUAGE_FUTURECPP_ASSERT_PRD(!rhs.value_.valueless_by_exception());
    return std::visit(
        [](const auto left, const auto right) noexcept {
            using Left = std::decay_t<decltype(left)>;
            using Right = std::decay_t<decltype(right)>;
            if constexpr (std::is_same_v<Left, Right>)
            {
                return score::cpp::equals_bitexact(left, right);
            }
            else if constexpr (std::is_floating_point_v<Left>)
            {
                return IsEqualValue(right, left);
            }
            else if constexpr (std::is_floating_point_v<Right>)
            {
                return IsEqualValue(left, right);
            }
            else
            {
                // Only negative integers are stored as signed, so a signed and an unsigned integer always differ.
                return false;
            }
        },
        lhs.value_,
        rhs.value_);
}

template <typename T, class>
// std::visit throws std::bad_variant_access if as-variant(value_i).valueless_by_exception() is true
// this case is already handled inside an assertion
// coverity[autosar_cpp14_a15_5_3_violation]
score::Result<T> Number::As() const noexcept
{
    SCORE_LANGUAGE_FUTURECPP_ASSERT_PRD(!value_.valueless_by_exception());
    return std::visit(
        [](const auto v) {
            return TryLosslessCast<T>(v);
        },
        value_);
}

template score::Result<std::uint64_t> Number::As() const noexcept;
template score::Result<std::uint32_t> Number::As() const noexcept;
template score::Result<std::uint16_t> Number::As() const noexcept;
template score::Result<std::uint8_t> Number::As() const noexcept;

template score::Result<std::int64_t> Number::As() const noexcept;
template score::Result<std::int32_t> Number::As() const noexcept;
template score::Result<std::int16_t> Number::As() const noexcept;
template score::Result<std::int8_t> Number::As() const noexcept;

template score::Result<float> Number::As() const noexcept;
template score::Result<double> Number::As() const noexcept;

template score::Result<bool> Number::As() const noexcept;

}  // namespace score::json
