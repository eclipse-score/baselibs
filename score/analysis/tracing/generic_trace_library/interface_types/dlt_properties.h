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
#ifndef SCORE_ANALYSIS_TRACING_GENERIC_TRACE_LIBRARY_INTERFACE_TYPES_DLT_PROPERTIES_H
#define SCORE_ANALYSIS_TRACING_GENERIC_TRACE_LIBRARY_INTERFACE_TYPES_DLT_PROPERTIES_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace score::analysis::tracing
{

/// Maximum number of characters of an application or context ID (DLTv2 allows 255).
inline constexpr std::size_t kMaxDltIdLength = 32U;

/// Privacy level of a message that is not private (project definition, the PRS defines no values).
inline constexpr std::uint8_t kDefaultPrivacyLevel = 0U;

/// @brief DltProperties struct
///
/// Protocol-neutral metadata of one DLT message, usable for DLTv1 and DLTv2.
/// Fields are ordered by alignment, so the struct has no padding.
struct DltProperties
{
    std::uint64_t timestamp{0U};
    std::uint32_t session_id{0U};
    std::uint16_t local_type_id{0U};
    std::uint16_t type_name_length{0U};
    std::uint8_t log_level{4U};
    std::uint8_t message_type{1U};
    std::uint8_t number_of_arguments{0U};
    std::uint8_t message_counter{0U};
    std::uint8_t privacy_level{kDefaultPrivacyLevel};
    bool is_type_registration{false};
    std::uint8_t app_id_length{0U};
    std::uint8_t ctx_id_length{0U};
    /// ASCII, no terminating '\0'; the first app_id_length characters are used.
    std::array<char, kMaxDltIdLength> app_id{};
    /// ASCII, no terminating '\0'; the first ctx_id_length characters are used.
    std::array<char, kMaxDltIdLength> ctx_id{};

    friend bool operator==(const DltProperties& lhs, const DltProperties& rhs) noexcept
    {
        return (lhs.timestamp == rhs.timestamp) && (lhs.session_id == rhs.session_id) &&
               (lhs.local_type_id == rhs.local_type_id) && (lhs.type_name_length == rhs.type_name_length) &&
               (lhs.log_level == rhs.log_level) && (lhs.message_type == rhs.message_type) &&
               (lhs.number_of_arguments == rhs.number_of_arguments) && (lhs.message_counter == rhs.message_counter) &&
               (lhs.privacy_level == rhs.privacy_level) && (lhs.is_type_registration == rhs.is_type_registration) &&
               (lhs.app_id_length == rhs.app_id_length) && (lhs.ctx_id_length == rhs.ctx_id_length) &&
               (lhs.app_id == rhs.app_id) && (lhs.ctx_id == rhs.ctx_id);
    }
};

static_assert(std::is_trivially_copyable_v<DltProperties>, "DltProperties is copied through shared memory");

}  // namespace score::analysis::tracing

#endif  // SCORE_ANALYSIS_TRACING_GENERIC_TRACE_LIBRARY_INTERFACE_TYPES_DLT_PROPERTIES_H
