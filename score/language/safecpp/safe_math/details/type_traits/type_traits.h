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
#ifndef SCORE_LIB_SAFE_MATH_DETAILS_TYPE_TRAITS_TYPE_TRAITS_H
#define SCORE_LIB_SAFE_MATH_DETAILS_TYPE_TRAITS_TYPE_TRAITS_H

#include <limits>
#include <type_traits>

namespace score::safe_math
{
template <class T, class EnableIf = void>
struct is_signed_integral : public std::false_type
{
};

template <class T>
struct is_signed_integral<T, typename std::enable_if_t<std::is_integral_v<T> && std::is_signed_v<T>>>
    : public std::true_type
{
};

template <class T, class EnableIf = void>
struct is_unsigned_integral : public std::false_type
{
};

template <class T>
struct is_unsigned_integral<T, typename std::enable_if_t<std::is_integral_v<T> && std::is_unsigned_v<T>>>
    : public std::true_type
{
};

template <class T1,
          class T2,
          typename std::enable_if_t<((std::is_integral_v<T1> && std::is_integral_v<T2>) ||
                                     (std::is_floating_point_v<T1> && std::is_floating_point_v<T2>)) &&
                                        std::is_signed_v<T1> == std::is_signed_v<T2>,
                                    bool> = true>
using bigger_type_t = std::conditional_t<(std::numeric_limits<T1>::digits >= std::numeric_limits<T2>::digits), T1, T2>;

template <class T1, class T2>
using prefer_first_type_t = std::conditional_t<!std::is_void_v<T1>, T1, T2>;

}  // namespace score::safe_math

#endif  // SCORE_LIB_SAFE_MATH_DETAILS_TYPE_TRAITS_TYPE_TRAITS_H
