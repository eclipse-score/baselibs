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
#ifndef SCORE_FLATBUFFERS_DETAILS_HEADER_TEST_FIXTURE_HPP
#define SCORE_FLATBUFFERS_DETAILS_HEADER_TEST_FIXTURE_HPP

#include "score/flatbuffers/details/header_test_fixture_generated.h"

#include <flatbuffers/base.h>
#include <flatbuffers/buffer.h>
#include <flatbuffers/flatbuffer_builder.h>
#include <flatbuffers/table.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <vector>

// Test data shared by the unit tests of the vendored FlatBuffers headers.
// The schema behind it is header_test_fixture.fbs.
namespace score::flatbuffers::test
{

// The tests compare buffer contents against native values, which matches FlatBuffers' wire format only on a
// little-endian host.
static_assert(FLATBUFFERS_LITTLEENDIAN, "the FlatBuffers header tests assume a little-endian host");

/// @brief Initial capacity hint for a test's builder; the builder grows as needed.
constexpr std::size_t kInitialBufferCapacity{256U};

/// @brief Vtable slot of a table's first field, used by the single-field tables built below.
constexpr ::flatbuffers::voffset_t kSingleFieldSlot{4U};

/// @brief A slot that no table in the tests writes; it lies beyond every vtable, so lookups take the absent path.
constexpr ::flatbuffers::voffset_t kAbsentFieldSlot{100U};

/// @brief The first slot past the vtable of a table built by BuildFullTable.
///
/// BuildFullTable leaves the last field, `nested`, unset, so the builder ends the vtable right before its slot.
/// This slot is therefore the boundary of the vtable size check.
constexpr ::flatbuffers::voffset_t kFirstSlotPastVtable{fixture::FullTable::VT_NESTED};
static_assert(kFirstSlotPastVtable == fixture::FullTable::VT_CHILD + sizeof(::flatbuffers::voffset_t),
              "`nested` must be the last field of FullTable");

/// @brief Value written by the mutation tests; it differs from every value BuildFullTable stores.
constexpr std::int32_t kMutatedValue{99};

/// @brief Default passed to Table::GetField and Table::SetField.
///
/// It differs from every value BuildFullTable stores, so a test can tell a returned default from a stored value.
constexpr std::int32_t kFieldDefault{-1};

// Values BuildFullTable stores.
// Each scalar differs from its field's default, so the builder does not omit it.
constexpr std::int32_t kScalarFieldValue{42};
constexpr std::int32_t kOptionalScalarFieldValue{7};
constexpr bool kOptionalFlagFieldValue{true};
constexpr std::string_view kTextFieldValue{"hello"};
constexpr std::string_view kSecondTextFieldValue{"world"};
constexpr std::array<std::int32_t, 3U> kNumbersFieldValues{1, 2, 3};
constexpr std::int32_t kPointFieldX{11};
constexpr std::int32_t kPointFieldY{22};
constexpr std::array<std::int32_t, 3U> kWideNumbersFieldValues{100, 200, 300};
constexpr std::array<std::string_view, 2U> kLabelsFieldValues{"alpha", "beta"};
constexpr std::int32_t kChildIdValue{5};
constexpr std::string_view kChildLabelValue{"child"};

/// @brief Key and label of one element of the `items` field.
struct ItemValue
{
    std::int32_t id;
    std::string_view label;
};

/// @brief The `items` elements, in ascending key order, as Vector::LookupByKey requires.
constexpr std::array<ItemValue, 3U> kItemsFieldValues{{{10, "ten"}, {20, "twenty"}, {30, "thirty"}}};

/// @brief Builds and finishes a FullTable buffer with every field set except `nested`.
///
/// A vtable is an array of 2-byte voffset_t entries, each holding a byte count.
/// Entry 0 holds the vtable's own size, entry 1 the size of the table object's inline data.
/// Each further entry holds one field's byte offset from the table start, in declaration order.
/// A stored offset of 0 marks the field as absent.
/// Offset 0 never names a real field, because the table's soffset_t back-pointer to its vtable occupies it.
/// So field index i lives at byte position 4 + 2 * i within the vtable.
/// This is the same formula FlatBufferBuilder::FieldIndexToOffset() uses internally.
/// The generated FullTable::VT_* constants, called slots in the tests, are these byte positions within the vtable,
/// not the offsets stored there.
///
/// The in-table offset is the value the vtable stores at that slot; the value written is independent of both:
///
///     index  field            slot  in-table offset  value written
///       0    scalar              4                8  kScalarFieldValue (42)
///       1    optional_scalar     6               12  kOptionalScalarFieldValue (7)
///       2    optional_flag       8                7  kOptionalFlagFieldValue (true, stored as 1 byte)
///       3    text               10               16  kTextFieldValue ("hello")
///       4    second_text        12               20  kSecondTextFieldValue ("world")
///       5    numbers            14               24  kNumbersFieldValues ({1, 2, 3})
///       6    point              16               28  {kPointFieldX, kPointFieldY} (11, 22), stored inline
///       7    wide_numbers       18               48  kWideNumbersFieldValues ({100, 200, 300}), 64-bit offset
///       8    items              20               36  kItemsFieldValues (keys 10, 20, 30)
///       9    labels             22               40  kLabelsFieldValues ({"alpha", "beta"})
///      10    child              24               44  {kChildIdValue, kChildLabelValue} (5, "child")
///      11    nested             26                -  not written; the slot lies past the vtable
///
/// The vtable therefore holds 2 size entries and 11 field entries, 26 bytes in all.
/// The generated CreateFullTable adds the fields from the largest to the smallest, and the builder fills the
/// buffer back to front, so the first field added ends up last in the table object (56 bytes):
///
///     in-table offset  content                                     size
///          0-3         soffset_t back to the vtable                   4
///          4-6         padding (aligns the int32 fields below)        3
///            7         optional_flag                                  1
///          8-11        scalar                                         4
///         12-15        optional_scalar                                4
///         16-19        text (4-byte offset)                           4
///         20-23        second_text (4-byte offset)                    4
///         24-27        numbers (4-byte offset)                        4
///         28-35        point (Point2D inline: x, y)                   8
///         36-39        items (4-byte offset)                          4
///         40-43        labels (4-byte offset)                         4
///         44-47        child (4-byte offset)                          4
///         48-55        wide_numbers (8-byte offset)                   8
///
/// The objects the offsets point to are serialized before the table, so they follow it in the buffer.
/// The 64-bit content has to be serialized first of all, so it comes last:
///
///      bytes     content                                                    size
///       0-3      root offset (points forward to the root table)                4   <- GetBufferPointer()
///       4-7      file identifier "SCFX"                                        4
///       8-13     padding (aligns the root table)                               6
///      14-39     FullTable vtable                                             26
///      40-95     FullTable root table                                         56   <- table start
///      96-107    child: Item table                                            12
///     108-119    child's label "child"                                        12
///     120-131    labels: vector of 2 string offsets                           12
///     132-143    "beta"                                                       12
///     144-155    "alpha"                                                      12
///     156-171    items: vector of 3 table offsets                             16
///     172-183    item 30                                                      12
///     184-195    "thirty"                                                     12
///     196-207    item 20                                                      12
///     208-219    "twenty"                                                     12
///     220-227    Item vtable, shared by every item and the child               8
///     228-239    item 10                                                      12
///     240-247    "ten"                                                         8
///     248-263    numbers: length and {1, 2, 3}                                16
///     264-275    second_text "world"                                          12
///     276-287    text "hello"                                                 12
///     288-307    wide_numbers: 8-byte length and {100, 200, 300}              20
///     308-311    padding (aligns the 64-bit region)                            4
///
/// A string takes a 4-byte length, its characters, and a terminating zero, padded to a multiple of 4 bytes.
/// The layout is an implementation detail of the builder.
/// Tests look fields up by slot and derive any byte positions they need at runtime.
/// BuildFullTableTest in header_test_fixture_test.cpp checks that the layout above still holds, and that the same raw
/// builder calls produce the identical buffer.
///
/// @param builder The builder that receives the buffer; it owns the buffer and must outlive the returned pointer.
/// @param text The value of the `text` field.
/// @param second_text The value of the `second_text` field.
/// @return A mutable view of the root table.
inline ::flatbuffers::Table* BuildFullTable(::flatbuffers::FlatBufferBuilder64& builder,
                                            const std::string_view text = kTextFieldValue,
                                            const std::string_view second_text = kSecondTextFieldValue)
{
    // All 64-bit-offset content has to be serialized before any 32-bit-offset content.
    const auto wide_numbers = builder.CreateVector64(
        std::vector<std::int32_t>{kWideNumbersFieldValues.cbegin(), kWideNumbersFieldValues.cend()});
    const auto text_offset = builder.CreateString(text);
    const auto second_text_offset = builder.CreateString(second_text);
    const auto numbers = builder.CreateVector(kNumbersFieldValues.data(), kNumbersFieldValues.size());

    std::vector<::flatbuffers::Offset<fixture::Item>> items{};
    for (const auto& item : kItemsFieldValues)
    {
        const auto label = builder.CreateString(item.label);
        items.push_back(fixture::CreateItem(builder, item.id, label));
    }
    // kItemsFieldValues is already sorted, so a plain vector keeps the key order.
    // CreateVectorOfSortedTables cannot be used here: on a 64-bit builder that already holds 64-bit content,
    // its key comparator resolves the table offsets without the length of the 64-bit region and reads the wrong
    // memory.
    const auto sorted_items = builder.CreateVector(items);

    std::vector<::flatbuffers::Offset<::flatbuffers::String>> labels{};
    for (const auto label : kLabelsFieldValues)
    {
        labels.push_back(builder.CreateString(label));
    }
    const auto label_vector = builder.CreateVector(labels);

    const auto child_label = builder.CreateString(kChildLabelValue);
    const auto child = fixture::CreateItem(builder, kChildIdValue, child_label);

    const fixture::Point2D point{kPointFieldX, kPointFieldY};
    const auto root = fixture::CreateFullTable(builder,
                                               kScalarFieldValue,
                                               kOptionalScalarFieldValue,
                                               kOptionalFlagFieldValue,
                                               text_offset,
                                               second_text_offset,
                                               numbers,
                                               &point,
                                               wide_numbers,
                                               sorted_items,
                                               label_vector,
                                               child);
    fixture::FinishFullTableBuffer(builder, root);

    return ::flatbuffers::GetMutableRoot<::flatbuffers::Table>(builder.GetBufferPointer());
}

/// @brief Builds and finishes a table whose only field, at kSingleFieldSlot, holds an offset.
///
/// @param builder The builder that receives the buffer; it owns the buffer and must outlive the returned pointer.
/// @param value The offset to store, created in `builder` beforehand.
/// @return A mutable view of the root table.
template <bool is_64_aware, typename OffsetType>
::flatbuffers::Table* BuildSingleOffsetTable(::flatbuffers::FlatBufferBuilderImpl<is_64_aware>& builder,
                                             const OffsetType value)
{
    const auto start = builder.StartTable();
    builder.AddOffset(kSingleFieldSlot, value);
    builder.Finish(::flatbuffers::Offset<::flatbuffers::Table>{builder.EndTable(start)});
    return ::flatbuffers::GetMutableRoot<::flatbuffers::Table>(builder.GetBufferPointer());
}

/// @brief Builds and finishes a table whose only field, at kSingleFieldSlot, holds an inline struct.
///
/// @param builder The builder that receives the buffer; it owns the buffer and must outlive the returned pointer.
/// @param value The struct to copy into the table.
/// @return A mutable view of the root table.
template <bool is_64_aware, typename StructType>
::flatbuffers::Table* BuildSingleStructTable(::flatbuffers::FlatBufferBuilderImpl<is_64_aware>& builder,
                                             const StructType& value)
{
    const auto start = builder.StartTable();
    builder.AddStruct(kSingleFieldSlot, &value);
    builder.Finish(::flatbuffers::Offset<::flatbuffers::Table>{builder.EndTable(start)});
    return ::flatbuffers::GetMutableRoot<::flatbuffers::Table>(builder.GetBufferPointer());
}

/// @brief Returns the byte position of `address` within the buffer that starts at `buffer`.
inline std::size_t PositionInBuffer(const std::uint8_t* const buffer, const void* const address)
{
    return static_cast<std::size_t>(static_cast<const std::uint8_t*>(address) - buffer);
}

/// @brief Returns the byte position of a table's vtable within the buffer that starts at `buffer`.
///
/// A table starts with a signed offset that is subtracted from the table's own position to find its vtable.
/// The table is passed untyped, because generated table types inherit privately from Table.
inline std::size_t VtablePosition(const std::uint8_t* const buffer, const void* const table)
{
    const auto table_position = PositionInBuffer(buffer, table);
    const auto vtable_distance = ::flatbuffers::ReadScalar<::flatbuffers::soffset_t>(buffer + table_position);
    return static_cast<std::size_t>(static_cast<std::ptrdiff_t>(table_position) - vtable_distance);
}

/// @brief Overwrites the stored relative offset of a present offset field with a raw value.
///
/// Writing the raw bytes avoids forming an out-of-bounds pointer, which Table::SetPointer would require.
///
/// @param table The table that holds the field.
/// @param field The vtable slot of the field.
/// @param value The raw offset to store; its type selects the offset width.
/// @return false if the field is absent, true otherwise.
template <typename OffsetType>
bool WriteRawOffset(::flatbuffers::Table& table, const ::flatbuffers::voffset_t field, const OffsetType value)
{
    auto* const field_address = table.GetAddressOf(field);
    if (field_address == nullptr)
    {
        return false;
    }
    std::memcpy(field_address, &value, sizeof(value));
    return true;
}

}  // namespace score::flatbuffers::test

#endif  // SCORE_FLATBUFFERS_DETAILS_HEADER_TEST_FIXTURE_HPP
