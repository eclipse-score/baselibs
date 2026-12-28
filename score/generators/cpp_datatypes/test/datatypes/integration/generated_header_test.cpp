/*******************************************************************************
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
 *******************************************************************************/

#include "datatype_headers/example/Types/ArrayChoice.h"
#include "datatype_headers/example/Types/Bool.h"
#include "datatype_headers/example/Types/Count.h"
#include "datatype_headers/example/Types/CurrentState.h"
#include "datatype_headers/example/Types/Double.h"
#include "datatype_headers/example/Types/Float.h"
#include "datatype_headers/example/Types/Grid.h"
#include "datatype_headers/example/Types/Int16.h"
#include "datatype_headers/example/Types/Int16Mode.h"
#include "datatype_headers/example/Types/Int32.h"
#include "datatype_headers/example/Types/Int32Mode.h"
#include "datatype_headers/example/Types/Int64.h"
#include "datatype_headers/example/Types/Int64Mode.h"
#include "datatype_headers/example/Types/Int8.h"
#include "datatype_headers/example/Types/Int8Mode.h"
#include "datatype_headers/example/Types/Packet.h"
#include "datatype_headers/example/Types/PublicChoice.h"
#include "datatype_headers/example/Types/PublicCount.h"
#include "datatype_headers/example/Types/PublicInheritedChoice.h"
#include "datatype_headers/example/Types/PublicMode.h"
#include "datatype_headers/example/Types/PublicRow.h"
#include "datatype_headers/example/Types/PublicState.h"
#include "datatype_headers/example/Types/Text.h"
#include "datatype_headers/example/Types/UInt16.h"
#include "datatype_headers/example/Types/UInt16Mode.h"
#include "datatype_headers/example/Types/UInt32.h"
#include "datatype_headers/example/Types/UInt32Mode.h"
#include "datatype_headers/example/Types/UInt64.h"
#include "datatype_headers/example/Types/UInt64Mode.h"
#include "datatype_headers/example/Types/UInt8.h"
#include "datatype_headers/example/Types/UInt8Mode.h"
#include "datatype_headers/example/Types/ZeroBounds.h"

#include <type_traits>

static_assert(std::is_same_v<example::Types::Bool, bool>);
static_assert(std::is_same_v<example::Types::Float, float>);
static_assert(std::is_same_v<example::Types::Double, double>);
static_assert(std::is_same_v<example::Types::Text, score::cpp::pmr::string>);
static_assert(std::is_same_v<example::Types::Int8, std::int8_t>);
static_assert(std::is_same_v<example::Types::Int16, std::int16_t>);
static_assert(std::is_same_v<example::Types::Int32, std::int32_t>);
static_assert(std::is_same_v<example::Types::Int64, std::int64_t>);
static_assert(std::is_same_v<example::Types::UInt8, std::uint8_t>);
static_assert(std::is_same_v<example::Types::UInt16, std::uint16_t>);
static_assert(std::is_same_v<example::Types::UInt32, std::uint32_t>);
static_assert(std::is_same_v<example::Types::UInt64, std::uint64_t>);
static_assert(std::is_same_v<example::Types::Count, example::Types::UInt16>);
static_assert(std::is_same_v<example::Types::PublicCount, example::Types::Count>);
static_assert(std::is_same_v<std::underlying_type_t<example::Types::Int8Mode>, std::int8_t>);
static_assert(std::is_same_v<std::underlying_type_t<example::Types::Int16Mode>, std::int16_t>);
static_assert(std::is_same_v<std::underlying_type_t<example::Types::Int32Mode>, std::int32_t>);
static_assert(std::is_same_v<std::underlying_type_t<example::Types::Int64Mode>, std::int64_t>);
static_assert(std::is_same_v<std::underlying_type_t<example::Types::UInt8Mode>, std::uint8_t>);
static_assert(std::is_same_v<std::underlying_type_t<example::Types::UInt16Mode>, std::uint16_t>);
static_assert(std::is_same_v<std::underlying_type_t<example::Types::UInt32Mode>, std::uint32_t>);
static_assert(std::is_same_v<std::underlying_type_t<example::Types::UInt64Mode>, std::uint64_t>);
static_assert(std::is_same_v<example::Types::PublicMode, example::Types::Int8Mode>);
static_assert(!std::is_convertible_v<example::Types::PublicMode, std::int8_t>);
static_assert(std::is_aggregate_v<example::Types::State>);
static_assert(std::is_same_v<example::Types::PublicState, example::Types::State>);
static_assert(std::is_same_v<decltype(example::Types::State::enabled), bool>);
static_assert(std::is_same_v<decltype(example::Types::State::text), score::cpp::pmr::string>);
static_assert(std::is_same_v<decltype(example::Types::State::count), example::Types::Count>);
static_assert(std::is_same_v<decltype(example::Types::State::mode), example::Types::Int8Mode>);
static_assert(std::is_same_v<decltype(example::Types::State::version), example::Shared::Version>);
static_assert(std::is_aggregate_v<example::Types::CurrentState>);
static_assert(!std::is_base_of_v<example::Types::State, example::Types::CurrentState>);
static_assert(std::is_same_v<decltype(example::Types::CurrentState::sequence), std::uint32_t>);
static_assert(std::is_same_v<decltype(example::Types::CurrentState::version), example::Shared::Version>);
static_assert(std::is_same_v<decltype(example::Types::CurrentState::count), example::Types::Count>);
static_assert(std::is_same_v<decltype(example::Types::CurrentState::mode), example::Types::Int8Mode>);
static_assert(std::is_same_v<example::Types::PublicChoice, example::Types::Choice>);
static_assert(std::variant_size_v<example::Types::Choice> == 5);
static_assert(std::is_same_v<std::variant_alternative_t<0, example::Types::Choice>, example::Types::Count>);
static_assert(std::is_same_v<std::variant_alternative_t<1, example::Types::Choice>, example::Types::Count>);
static_assert(std::is_same_v<std::variant_alternative_t<2, example::Types::Choice>, example::Types::Int8Mode>);
static_assert(std::is_same_v<std::variant_alternative_t<3, example::Types::Choice>, example::Types::State>);
static_assert(std::is_same_v<std::variant_alternative_t<4, example::Types::Choice>, score::cpp::pmr::string>);
static_assert(std::is_same_v<std::variant_alternative_t<0, example::Shared::Payload>, bool>);
static_assert(std::is_same_v<std::variant_alternative_t<1, example::Shared::Payload>, example::Types::Choice>);
static_assert(std::is_same_v<decltype(example::Types::Packet::payload), example::Shared::Payload>);
static_assert(std::is_same_v<example::Types::PublicInheritedChoice,
                             std::variant<bool,
                                          double,
                                          example::Types::Count,
                                          example::Types::Count,
                                          example::Types::Int8Mode,
                                          example::Types::State,
                                          score::cpp::pmr::string>>);
static_assert(std::is_same_v<decltype(example::Types::Packet::inherited), example::Types::PublicInheritedChoice>);
static_assert(std::is_same_v<example::Types::PublicRow, score::cpp::static_vector<std::uint16_t, 7>>);
static_assert(std::is_same_v<decltype(example::Types::Grid::rows), score::cpp::static_vector<example::Shared::Row, 5>>);
static_assert(std::is_same_v<decltype(example::Types::Grid::row), example::Shared::Row>);
static_assert(std::is_same_v<decltype(example::Types::Grid::fixed), score::cpp::static_vector<std::uint16_t, 3>>);
static_assert(std::is_same_v<example::Types::Samples, score::cpp::static_vector<std::uint16_t, 7>>);
static_assert(std::is_same_v<example::Types::ZeroBounds, score::cpp::static_vector<bool, 0>>);
static_assert(std::is_same_v<example::Types::States, score::cpp::static_vector<example::Types::State, 3>>);
static_assert(std::is_same_v<example::Types::ArrayChoice,
                             std::variant<example::Types::Samples,
                                          score::cpp::static_vector<std::uint16_t, 9>,
                                          score::cpp::static_vector<std::uint16_t, 3>,
                                          example::Types::States>>);

int main()
{
    example::Types::Grid grid{};
    if (!grid.rows.empty() || grid.rows.capacity() != 5 || !grid.row.empty() || grid.row.capacity() != 7 ||
        !grid.fixed.empty() || grid.fixed.capacity() != 3 || !grid.samples.empty())
    {
        return 1;
    }
    grid.rows.resize(5);
    if (!grid.rows[4].empty() || grid.rows[4].capacity() != 7)
    {
        return 1;
    }
    grid.rows[4].resize(7);
    grid.rows[4][6] = 42;
    grid.samples.resize(7, 7);
    const example::Types::Grid copied_grid = grid;
    if (copied_grid.rows[4][6] != 42 || copied_grid.samples.size() != 7 || copied_grid.samples.capacity() != 7 ||
        copied_grid.samples[6] != 7)
    {
        return 1;
    }
    example::Types::ZeroBounds zero_bounds;
    if (!zero_bounds.empty() || !zero_bounds.full() || zero_bounds.capacity() != 0)
    {
        return 1;
    }
    example::Types::ArrayChoice array_choice;
    if (array_choice.index() != 0 || !std::get<0>(array_choice).empty())
    {
        return 1;
    }
    array_choice.emplace<1>(9, 9);
    if (std::get<1>(array_choice).size() != 9 || std::get<1>(array_choice).capacity() != 9)
    {
        return 1;
    }
    array_choice.emplace<2>();
    if (!std::get<2>(array_choice).empty() || std::get<2>(array_choice).capacity() != 3)
    {
        return 1;
    }
    array_choice.emplace<3>();
    if (!std::get<3>(array_choice).empty() || std::get<3>(array_choice).capacity() != 3)
    {
        return 1;
    }
    example::Types::Bool enabled{true};
    example::Types::PublicCount count{7};
    example::Types::Text text{"ready"};
    const auto mode = example::Types::PublicMode::Maximum;
    const auto signed_mode = example::Types::Int8Mode::Minimum;
    const auto wide_mode = example::Types::UInt16Mode::Maximum;
    const example::Types::PublicState state{enabled, text, count, mode, example::Shared::Version{1, 2}};
    const example::Types::CurrentState current{9, enabled, text, count, mode, example::Shared::Version{3, 4}};
    example::Types::PublicChoice choice;
    if (choice.index() != 0 || std::get<0>(choice) != 0)
    {
        return 1;
    }
    choice.emplace<1>(count);
    if (choice.index() != 1 || std::get<1>(choice) != count)
    {
        return 1;
    }
    choice = mode;
    if (!std::holds_alternative<example::Types::Int8Mode>(choice) || std::get<example::Types::Int8Mode>(choice) != mode)
    {
        return 1;
    }
    choice = state;
    if (std::get<example::Types::State>(choice).version.minor != 2)
    {
        return 1;
    }
    choice = text;
    example::Types::PublicInheritedChoice inherited;
    if (inherited.index() != 0 || std::get<0>(inherited))
    {
        return 1;
    }
    inherited.emplace<3>(count);
    if (inherited.index() != 3 || std::get<3>(inherited) != count)
    {
        return 1;
    }
    inherited = state;
    const example::Types::Packet packet{example::Shared::Payload{choice}, inherited};
    return enabled && count == 7 && text == "ready" && static_cast<std::int8_t>(mode) == 1 &&
                   static_cast<std::int8_t>(signed_mode) == -1 && static_cast<std::uint16_t>(wide_mode) == 1 &&
                   state.enabled && state.text == "ready" && state.count == 7 && state.mode == mode &&
                   state.version.major == 1 && state.version.minor == 2 && current.sequence == 9 && current.enabled &&
                   current.text == "ready" && current.count == 7 && current.mode == mode &&
                   current.version.major == 3 && current.version.minor == 4 &&
                   std::get<score::cpp::pmr::string>(std::get<example::Types::Choice>(packet.payload)) == text &&
                   std::get<example::Types::State>(packet.inherited).version.minor == 2
               ? 0
               : 1;
}
