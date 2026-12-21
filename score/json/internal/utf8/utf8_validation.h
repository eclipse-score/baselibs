/********************************************************************************
 * Copyright (c) 2026 Contributors to the Eclipse Foundation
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

#ifndef SCORE_JSON_INTERNAL_UTF8_UTF8_VALIDATION_H
#define SCORE_JSON_INTERNAL_UTF8_UTF8_VALIDATION_H

#include <string_view>

namespace score::json::internal
{

/// @brief Checks whether a byte sequence is well-formed UTF-8
/// @details Well-formed UTF-8 is defined by RFC 3629, section 4. It excludes overlong encodings, encoded UTF-16
///     surrogates, code points above U+10FFFF and truncated sequences.
/// @param[in] text The bytes to check.
/// @return True if the whole sequence is well-formed UTF-8, which includes the empty sequence.
auto IsValidUtf8(const std::string_view text) noexcept -> bool;

}  // namespace score::json::internal

#endif  // SCORE_JSON_INTERNAL_UTF8_UTF8_VALIDATION_H
