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

#include <type_traits>
#include <utility>
#include <variant>

namespace score
{
namespace json
{

using ArithmeticType = std::variant<std::uint8_t,
                                    std::uint16_t,
                                    std::uint32_t,
                                    std::uint64_t,
                                    std::int8_t,
                                    std::int16_t,
                                    std::int32_t,
                                    std::int64_t,
                                    float,
                                    double>;

/// @brief Represents a JSON number
///
/// @details enables the conversion from a JSON number string to a C++ arithmetic type.
/// Supported arithmetic types:
/// - Unsigned integers: uint64_t, uint32_t, uint16_t, uint8_t
/// - Signed integers: int64_t, int32_t, int16_t, int8_t
/// - Floating point: float, double
/// Requesting bool returns a kWrongType error, because JSON numbers and booleans are distinct types.
/// Note: The number is parsed accordingly to the requested type on every call to As(). In the future, a fast path by
/// caching the result in the private state could be introduced if necessary.
// Rationale: False positive. Number is declared only once.
// coverity[autosar_cpp14_m3_2_3_violation]
class Number
{
  public:
    explicit Number(const ArithmeticType& value);

    template <typename T, typename = std::enable_if_t<std::is_arithmetic<T>::value, bool>>
    score::Result<T> As() const noexcept;

    /// @brief Invokes the visitor with the value in the arithmetic type it is stored as
    /// @tparam Visitor Callable accepting every alternative of ArithmeticType.
    /// @param visitor The callable to invoke.
    /// @return Whatever the visitor returns.
    template <typename Visitor>
    decltype(auto) Visit(Visitor&& visitor) const noexcept
    {
        static_assert(std::is_trivially_copyable_v<ArithmeticType>, "alternatives must not be able to throw");
        return std::visit(std::forward<Visitor>(visitor), value_);
    }

    friend bool operator==(const Number& lhs, const Number& rhs) noexcept;

  private:
    ArithmeticType value_;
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

}  // namespace json
}  // namespace score

#endif  // SCORE_JSON_NUMBER_H
