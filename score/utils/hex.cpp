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

#include "score/utils/hex.h"

#include <cstddef>

namespace score::utils
{
namespace
{

class HexDecodeErrorDomain final : public score::result::ErrorDomain
{
  public:
    [[nodiscard]] std::string_view MessageFor(const score::result::ErrorCode& code) const noexcept override
    {
        switch (static_cast<HexDecodeError>(code))
        {
            case HexDecodeError::kInvalidLength:
                return "Invalid hexadecimal input length";
            case HexDecodeError::kInvalidCharacter:
                return "Invalid hexadecimal digit";
            case HexDecodeError::kInvalidSeparator:
                return "Invalid hexadecimal byte separator";
            default:
                return "Unknown hexadecimal decoding error";
        }
    }
};

constexpr HexDecodeErrorDomain kHexDecodeErrorDomain{};
constexpr int kDecimalDigitCount{10};
constexpr unsigned int kBitsPerNibble{4U};
constexpr unsigned int kNibbleMask{0x0FU};

std::optional<std::uint8_t> DecodeDigit(char digit) noexcept
{
    if ((digit >= '0') && (digit <= '9'))
    {
        return static_cast<std::uint8_t>(digit - '0');
    }
    if ((digit >= 'a') && (digit <= 'f'))
    {
        return static_cast<std::uint8_t>(digit - 'a' + kDecimalDigitCount);
    }
    if ((digit >= 'A') && (digit <= 'F'))
    {
        return static_cast<std::uint8_t>(digit - 'A' + kDecimalDigitCount);
    }
    return std::nullopt;
}

}  // namespace

score::result::Error MakeError(HexDecodeError code, std::string_view user_message) noexcept
{
    return {static_cast<score::result::ErrorCode>(code), kHexDecodeErrorDomain, user_message};
}

std::string EncodeHex(const std::vector<std::uint8_t>& buffer, HexCase letter_case, std::optional<char> separator)
{
    const std::string_view digits{letter_case == HexCase::kUpper ? "0123456789ABCDEF" : "0123456789abcdef"};
    std::string encoded;
    for (const auto byte : buffer)
    {
        if (separator.has_value() && !encoded.empty())
        {
            encoded.push_back(*separator);
        }
        // Both indices are in the range [0, 15] because byte is eight bits wide.
        encoded.push_back(digits.at(static_cast<unsigned int>(byte) >> kBitsPerNibble));
        encoded.push_back(digits.at(static_cast<unsigned int>(byte) & kNibbleMask));
    }
    return encoded;
}

score::Result<std::vector<std::uint8_t>> DecodeHex(std::string_view encoded_string, std::optional<char> separator)
{
    std::vector<std::uint8_t> decoded;
    if (encoded_string.empty())
    {
        return decoded;
    }

    constexpr std::size_t kDigitsPerByte{2U};
    const std::size_t stride{separator.has_value() ? 3U : kDigitsPerByte};
    const std::size_t required_remainder{separator.has_value() ? kDigitsPerByte : 0U};
    if ((encoded_string.size() % stride) != required_remainder)
    {
        return score::MakeUnexpected(HexDecodeError::kInvalidLength);
    }

    // The validated input consists of complete digit pairs and optional separators.
    // Removing the final pair before dividing also avoids overflowing the size calculation.
    decoded.reserve(((encoded_string.size() - kDigitsPerByte) / stride) + 1U);
    while (!encoded_string.empty())
    {
        const auto high{DecodeDigit(encoded_string.at(0U))};
        const auto low{DecodeDigit(encoded_string.at(1U))};
        if (!high.has_value() || !low.has_value())
        {
            return score::MakeUnexpected(HexDecodeError::kInvalidCharacter);
        }

        decoded.push_back(static_cast<std::uint8_t>((static_cast<unsigned int>(*high) << kBitsPerNibble) |
                                                    static_cast<unsigned int>(*low)));
        encoded_string.remove_prefix(kDigitsPerByte);
        if (separator.has_value() && !encoded_string.empty())
        {
            if (encoded_string.front() != *separator)
            {
                return score::MakeUnexpected(HexDecodeError::kInvalidSeparator);
            }
            encoded_string.remove_prefix(1U);
        }
    }
    return decoded;
}

}  // namespace score::utils
