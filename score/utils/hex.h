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
// AI Disclosure: This file was largely AI-generated. The AI-generated
// portions are made available under CC0-1.0 and not subject to the
// project's license. The human contributor has reviewed and verified
// that the content is correct.
// SPDX-License-Identifier: Apache-2.0 AND CC0-1.0
// Assisted-by: OpenAI ChatGPT (GPT-6.2)

#ifndef SCORE_UTILS_HEX_H
#define SCORE_UTILS_HEX_H

#include "score/result/result.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace score::utils
{

/// @brief Letter case used when encoding hexadecimal digits.
enum class HexCase
{
    kLower,
    kUpper,
};

/// @brief Errors returned by hexadecimal decoding.
enum class HexDecodeError : score::result::ErrorCode
{
    kInvalidLength,
    kInvalidCharacter,
    kInvalidSeparator,
};

/// @brief Creates a result error for a hexadecimal decoding failure.
/// @param code The decoding failure.
/// @param user_message Optional message whose storage must outlive the returned error.
score::result::Error MakeError(HexDecodeError code, std::string_view user_message = "") noexcept;

/// @brief Encodes each byte as two hexadecimal digits in the selected case.
/// @param buffer Bytes to encode, in input order.
/// @param letter_case Letter case for digits A-F.
/// @param separator Optional character inserted between bytes, never at the ends.
/// @return Hexadecimal text, empty for an empty buffer.
std::string EncodeHex(const std::vector<std::uint8_t>& buffer,
                      HexCase letter_case = HexCase::kLower,
                      std::optional<char> separator = std::nullopt);

/// @brief Decodes hexadecimal text, accepting upper- and lowercase digits.
/// @param encoded_string Two hexadecimal digits per byte, with no prefix or ignored whitespace.
/// @param separator Optional character required exactly between bytes.
/// @return Decoded bytes (empty for empty input), or a HexDecodeError on malformed input.
score::Result<std::vector<std::uint8_t>> DecodeHex(std::string_view encoded_string,
                                                   std::optional<char> separator = std::nullopt);

}  // namespace score::utils

#endif  // SCORE_UTILS_HEX_H
