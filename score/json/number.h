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

#ifndef SCORE_JSON_NUMBER_H
#define SCORE_JSON_NUMBER_H

#include "score/json/error.h"
#include "score/result/result.h"

#include <cstdint>
#include <type_traits>
#include <utility>
#include <variant>

namespace score::json
{

namespace detail
{

/// @brief Variant accepted by the deprecated Number constructor
using LegacyArithmeticType = std::variant<std::uint8_t,
                                          std::uint16_t,
                                          std::uint32_t,
                                          std::uint64_t,
                                          std::int8_t,
                                          std::int16_t,
                                          std::int32_t,
                                          std::int64_t,
                                          float,
                                          double>;

}  // namespace detail

using ArithmeticType [[deprecated("Construct score::json::Number from the arithmetic value instead")]] =
    detail::LegacyArithmeticType;

/// @brief Represents a JSON number
///
/// @details A number stores a non-negative integer as std::uint64_t, a negative integer as std::int64_t and a
/// floating-point value as double, regardless of the type it is constructed from.
/// As() converts the stored value to one of these arithmetic types:
/// - Unsigned integers: uint64_t, uint32_t, uint16_t, uint8_t
/// - Signed integers: int64_t, int32_t, int16_t, int8_t
/// - Floating point: float, double
/// - Bool
/// The result depends on the stored value, on whether it is stored as an integer and on the requested type, not on the
/// type the number was constructed from.
// Rationale: False positive. Number is declared only once.
// coverity[autosar_cpp14_m3_2_3_violation]
class Number
{
  public:
    /// @brief Constructs a number from an integer, float or double value without changing the value
    template <typename T,
              typename = std::enable_if_t<((std::is_integral_v<T> && !std::is_same_v<T, bool>) &&
                                           (sizeof(T) <= sizeof(std::uint64_t))) ||
                                          std::is_same_v<T, float> || std::is_same_v<T, double>>>
    explicit Number(const T value) noexcept : value_{ToStorage(value)}
    {
    }

    /// @brief Constructs a number from the value held by the variant
    [[deprecated("Construct score::json::Number from the arithmetic value instead")]] explicit Number(
        const detail::LegacyArithmeticType& value);

    template <typename T, typename = std::enable_if_t<std::is_arithmetic_v<T>, bool>>
    score::Result<T> As() const noexcept;

    /// @brief Invokes the visitor with the stored value
    /// @tparam Visitor Callable accepting std::uint64_t, std::int64_t and double.
    /// @param visitor The callable to invoke.
    /// @return Whatever the visitor returns.
    template <typename Visitor>
    decltype(auto) Visit(Visitor&& visitor) const noexcept
    {
        static_assert(std::is_trivially_copyable_v<Storage>, "alternatives must not be able to throw");
        return std::visit(std::forward<Visitor>(visitor), value_);
    }

    /// @brief Returns whether both numbers have the same mathematical value, regardless of whether they are stored as
    /// an integer or as double.
    /// @details Equal numbers can still convert differently: As() converts an integer to a floating-point type only
    /// exactly, but rounds a floating-point value to float. For example, 16777217 and 16777217.0 are equal, but only
    /// 16777217.0 can be read as float.
    friend bool operator==(const Number& lhs, const Number& rhs) noexcept;

  private:
    using Storage = std::variant<std::uint64_t, std::int64_t, double>;

    template <typename T>
    static Storage ToStorage(const T value) noexcept
    {
        if constexpr (std::is_floating_point_v<T>)
        {
            // Every float value is exactly representable as double.
            return Storage{std::in_place_type<double>, static_cast<double>(value)};
        }
        else
        {
            if constexpr (std::is_signed_v<T>)
            {
                if (value < T{0})
                {
                    return Storage{std::in_place_type<std::int64_t>, static_cast<std::int64_t>(value)};
                }
            }
            return Storage{std::in_place_type<std::uint64_t>, static_cast<std::uint64_t>(value)};
        }
    }

    /// @brief The stored value; std::int64_t holds only negative values.
    Storage value_;
};

// Explicit instantiation declaration for Number::As() to meet MISRA requirements.
extern template score::Result<std::uint64_t> score::json::Number::As() const noexcept;
extern template score::Result<std::uint32_t> score::json::Number::As() const noexcept;
extern template score::Result<std::uint16_t> score::json::Number::As() const noexcept;
extern template score::Result<std::uint8_t> score::json::Number::As() const noexcept;
extern template score::Result<std::int64_t> score::json::Number::As() const noexcept;
extern template score::Result<std::int32_t> score::json::Number::As() const noexcept;
extern template score::Result<std::int16_t> score::json::Number::As() const noexcept;
extern template score::Result<std::int8_t> score::json::Number::As() const noexcept;
extern template score::Result<float> score::json::Number::As() const noexcept;
extern template score::Result<double> score::json::Number::As() const noexcept;
extern template score::Result<bool> score::json::Number::As() const noexcept;

}  // namespace score::json

#endif  // SCORE_JSON_NUMBER_H
