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

#include "score/json/internal/utf8/utf8_validation.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace score::json::internal
{
namespace
{

/// @brief Highest value of a single byte sequence
constexpr std::uint32_t kLastSingleByte{0x7FU};
/// @brief Lowest value of a continuation byte
constexpr std::uint32_t kContinuationFirst{0x80U};
/// @brief Highest value of a continuation byte
constexpr std::uint32_t kContinuationLast{0xBFU};
/// @brief Lowest lead byte of a two byte sequence, 0xC0 and 0xC1 only start overlong encodings
constexpr std::uint32_t kTwoByteLeadFirst{0xC2U};
/// @brief Highest lead byte of a two byte sequence
constexpr std::uint32_t kTwoByteLeadLast{0xDFU};
/// @brief Lowest lead byte of a three byte sequence
constexpr std::uint32_t kThreeByteLeadFirst{0xE0U};
/// @brief Lead byte of the three byte sequences that include the encoded surrogates
constexpr std::uint32_t kSurrogateLead{0xEDU};
/// @brief Highest lead byte of a three byte sequence
constexpr std::uint32_t kThreeByteLeadLast{0xEFU};
/// @brief Lowest lead byte of a four byte sequence
constexpr std::uint32_t kFourByteLeadFirst{0xF0U};
/// @brief Highest lead byte of a four byte sequence, higher ones only start code points above U+10FFFF
constexpr std::uint32_t kFourByteLeadLast{0xF4U};
/// @brief Lowest second byte after kThreeByteLeadFirst, lower ones form overlong encodings
constexpr std::uint32_t kNonOverlongThreeByteSecondFirst{0xA0U};
/// @brief Highest second byte after kSurrogateLead, higher ones form encoded surrogates
constexpr std::uint32_t kNonSurrogateSecondLast{0x9FU};
/// @brief Lowest second byte after kFourByteLeadFirst, lower ones form overlong encodings
constexpr std::uint32_t kNonOverlongFourByteSecondFirst{0x90U};
/// @brief Highest second byte after kFourByteLeadLast, higher ones form code points above U+10FFFF
constexpr std::uint32_t kLastCodePointSecondLast{0x8FU};

/// @brief Well-formed byte sequence that a lead byte starts, cf. Unicode Standard, table 3-7
struct SequenceShape
{
    /// @brief Number of bytes of the sequence including the lead byte, zero if the byte cannot lead a sequence
    std::size_t length;
    /// @brief Lowest value allowed for the second byte
    std::uint32_t second_first;
    /// @brief Highest value allowed for the second byte
    std::uint32_t second_last;
};

/// @brief Determines the well-formed byte sequence that a lead byte starts
/// @param[in] lead The byte that starts the sequence.
/// @return The shape of the sequence.
auto ShapeOf(const std::uint32_t lead) noexcept -> SequenceShape
{
    SequenceShape shape{0U, kContinuationFirst, kContinuationLast};
    if (lead <= kLastSingleByte)
    {
        shape.length = 1U;
    }
    else if ((lead >= kTwoByteLeadFirst) && (lead <= kTwoByteLeadLast))
    {
        shape.length = 2U;
    }
    else if ((lead >= kThreeByteLeadFirst) && (lead <= kThreeByteLeadLast))
    {
        shape.length = 3U;
        if (lead == kThreeByteLeadFirst)
        {
            shape.second_first = kNonOverlongThreeByteSecondFirst;
        }
        else if (lead == kSurrogateLead)
        {
            shape.second_last = kNonSurrogateSecondLast;
        }
        else
        {
            // Every continuation byte is allowed as second byte.
        }
    }
    else if ((lead >= kFourByteLeadFirst) && (lead <= kFourByteLeadLast))
    {
        shape.length = 4U;
        if (lead == kFourByteLeadFirst)
        {
            shape.second_first = kNonOverlongFourByteSecondFirst;
        }
        else if (lead == kFourByteLeadLast)
        {
            shape.second_last = kLastCodePointSecondLast;
        }
        else
        {
            // Every continuation byte is allowed as second byte.
        }
    }
    else
    {
        // A continuation byte or a byte that never occurs in UTF-8 cannot lead a sequence, shape.length stays zero.
    }
    return shape;
}

/// @brief Removes the first byte of a byte sequence and returns it as an unsigned value
/// @param[in,out] text The bytes to take the first one from, must not be empty.
/// @return The value of the removed byte in the range 0x00 to 0xFF.
auto TakeByte(std::string_view& text) noexcept -> std::uint32_t
{
    const auto byte{static_cast<std::uint32_t>(std::char_traits<char>::to_int_type(text.front()))};
    text.remove_prefix(1U);
    return byte;
}

}  // namespace

auto IsValidUtf8(const std::string_view text) noexcept -> bool
{
    bool valid{true};
    std::string_view rest{text};
    while (valid && (!rest.empty()))
    {
        const SequenceShape shape{ShapeOf(TakeByte(rest))};
        valid = (shape.length != 0U) && ((shape.length - 1U) <= rest.size());
        for (std::size_t position{1U}; valid && (position < shape.length); ++position)
        {
            const std::uint32_t byte{TakeByte(rest)};
            const bool is_second{position == 1U};
            const std::uint32_t first{is_second ? shape.second_first : kContinuationFirst};
            const std::uint32_t last{is_second ? shape.second_last : kContinuationLast};
            valid = (byte >= first) && (byte <= last);
        }
    }
    return valid;
}

}  // namespace score::json::internal
