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
#include "score/flatbuffers/details/header_test_fixture.hpp"

#include <cstdint>
#include <cstring>
#include <iterator>
#include <utility>
#include <vector>

#include "gtest/gtest.h"
#include <flatbuffers/flatbuffer_builder.h>
#include <flatbuffers/table.h>

// Tests of the fixture shared by the FlatBuffers header tests.
// They show that the code flatc generates from header_test_fixture.fbs writes the same bytes as raw builder calls,
// and that the resulting buffer has the layout documented at BuildFullTable.
namespace score::flatbuffers::test
{

using namespace ::flatbuffers;
using fixture::FullTable;

namespace
{

// Returns the vtable slot of the field with the given declaration index: its byte position within the vtable.
constexpr voffset_t SlotOfFieldIndex(const voffset_t index)
{
    return static_cast<voffset_t>(2U * sizeof(voffset_t) + index * sizeof(voffset_t));
}

// The generated slots follow the declaration order of header_test_fixture.fbs.
static_assert(FullTable::VT_SCALAR == SlotOfFieldIndex(0U), "scalar is field 0");
static_assert(FullTable::VT_OPTIONAL_SCALAR == SlotOfFieldIndex(1U), "optional_scalar is field 1");
static_assert(FullTable::VT_OPTIONAL_FLAG == SlotOfFieldIndex(2U), "optional_flag is field 2");
static_assert(FullTable::VT_TEXT == SlotOfFieldIndex(3U), "text is field 3");
static_assert(FullTable::VT_SECOND_TEXT == SlotOfFieldIndex(4U), "second_text is field 4");
static_assert(FullTable::VT_NUMBERS == SlotOfFieldIndex(5U), "numbers is field 5");
static_assert(FullTable::VT_POINT == SlotOfFieldIndex(6U), "point is field 6");
static_assert(FullTable::VT_WIDE_NUMBERS == SlotOfFieldIndex(7U), "wide_numbers is field 7");
static_assert(FullTable::VT_ITEMS == SlotOfFieldIndex(8U), "items is field 8");
static_assert(FullTable::VT_LABELS == SlotOfFieldIndex(9U), "labels is field 9");
static_assert(FullTable::VT_CHILD == SlotOfFieldIndex(10U), "child is field 10");
static_assert(FullTable::VT_NESTED == SlotOfFieldIndex(11U), "nested is field 11");

// Builds the buffer BuildFullTable builds, with raw builder calls and slots computed from the field index alone.
// It mirrors BuildFullTable and the generated CreateItem and CreateFullTable step by step, so it shows what the
// fixture writes without any generated code.
void BuildFullTableByHand(FlatBufferBuilder64& fbb)
{
    const auto create_item = [&fbb](const int32_t id, const Offset<String> label) {
        // Like the generated CreateItem: the label (field 1) first, then the id (field 0).
        const auto start = fbb.StartTable();
        fbb.AddOffset(SlotOfFieldIndex(1U), label);
        fbb.AddElement<int32_t>(SlotOfFieldIndex(0U), id, 0);
        return Offset<Table>{fbb.EndTable(start)};
    };

    // The 64-bit content has to be serialized before any 32-bit content.
    const auto wide_numbers =
        fbb.CreateVector64(std::vector<int32_t>{kWideNumbersFieldValues.cbegin(), kWideNumbersFieldValues.cend()});
    const auto text = fbb.CreateString(kTextFieldValue);
    const auto second_text = fbb.CreateString(kSecondTextFieldValue);
    const auto numbers = fbb.CreateVector(kNumbersFieldValues.data(), kNumbersFieldValues.size());

    std::vector<Offset<Table>> items{};
    for (const auto& item : kItemsFieldValues)
    {
        const auto label = fbb.CreateString(item.label);
        items.push_back(create_item(item.id, label));
    }
    const auto item_vector = fbb.CreateVector(items);

    std::vector<Offset<String>> labels{};
    for (const auto label : kLabelsFieldValues)
    {
        labels.push_back(fbb.CreateString(label));
    }
    const auto label_vector = fbb.CreateVector(labels);

    const auto child_label = fbb.CreateString(kChildLabelValue);
    const auto child = create_item(kChildIdValue, child_label);

    // Like the generated CreateFullTable: the fields from the largest to the smallest.
    // AddStruct copies the whole struct into the table, like AddElement, since a struct needs no tail storage.
    // The optional scalars use the AddElement overload without a default, which always writes the value.
    // `nested` (field 11) is not written at all.
    const fixture::Point2D point{kPointFieldX, kPointFieldY};
    const auto start = fbb.StartTable();
    fbb.AddOffset(SlotOfFieldIndex(7U), wide_numbers);
    fbb.AddOffset(SlotOfFieldIndex(10U), child);
    fbb.AddOffset(SlotOfFieldIndex(9U), label_vector);
    fbb.AddOffset(SlotOfFieldIndex(8U), item_vector);
    fbb.AddStruct(SlotOfFieldIndex(6U), &point);
    fbb.AddOffset(SlotOfFieldIndex(5U), numbers);
    fbb.AddOffset(SlotOfFieldIndex(4U), second_text);
    fbb.AddOffset(SlotOfFieldIndex(3U), text);
    fbb.AddElement<int32_t>(SlotOfFieldIndex(1U), kOptionalScalarFieldValue);
    fbb.AddElement<int32_t>(SlotOfFieldIndex(0U), kScalarFieldValue, 0);
    fbb.AddElement<uint8_t>(SlotOfFieldIndex(2U), static_cast<uint8_t>(kOptionalFlagFieldValue));
    // "SCFX" is the schema's file_identifier.
    fbb.Finish(Offset<Table>{fbb.EndTable(start)}, "SCFX");
}

}  // namespace

// BuildFullTableTest
// BuildFullTable is the fixture shared by the FlatBuffers header tests, so these tests guard it against regressions.
// They also check the layout documented at BuildFullTable in header_test_fixture.hpp.
// As self-tests of test infrastructure, they are not linked to requirements.

TEST(BuildFullTableTest, WritesEveryFieldWithItsExpectedValue)
{
    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);

    EXPECT_EQ(table->GetField<int32_t>(FullTable::VT_SCALAR, kFieldDefault), kScalarFieldValue);

    const auto optional_value = table->GetOptional<int32_t, int32_t>(FullTable::VT_OPTIONAL_SCALAR);
    ASSERT_TRUE(optional_value.has_value());
    EXPECT_EQ(*optional_value, kOptionalScalarFieldValue);

    const auto bool_value = table->GetOptional<uint8_t, bool>(FullTable::VT_OPTIONAL_FLAG);
    ASSERT_TRUE(bool_value.has_value());
    EXPECT_EQ(*bool_value, kOptionalFlagFieldValue);

    const auto* string_value = table->GetPointer<const String*>(FullTable::VT_TEXT);
    ASSERT_NE(string_value, nullptr);
    EXPECT_EQ(string_value->string_view(), kTextFieldValue);

    const auto* second_string_value = table->GetPointer<const String*>(FullTable::VT_SECOND_TEXT);
    ASSERT_NE(second_string_value, nullptr);
    EXPECT_EQ(second_string_value->string_view(), kSecondTextFieldValue);

    const auto* vec = table->GetVectorPointerOrEmpty<int32_t>(FullTable::VT_NUMBERS);
    ASSERT_NE(vec, nullptr);
    ASSERT_EQ(vec->size(), std::size(kNumbersFieldValues));
    for (size_t i{0U}; i < std::size(kNumbersFieldValues); ++i)
    {
        EXPECT_EQ(vec->Get(static_cast<uoffset_t>(i)), kNumbersFieldValues.at(i)) << "mismatch at vector index " << i;
    }

    const auto* point = table->GetStruct<const fixture::Point2D*>(FullTable::VT_POINT);
    ASSERT_NE(point, nullptr);
    EXPECT_EQ(point->x(), kPointFieldX);
    EXPECT_EQ(point->y(), kPointFieldY);

    const auto* vec64 = table->GetPointer64<const Vector64<int32_t>*>(FullTable::VT_WIDE_NUMBERS);
    ASSERT_NE(vec64, nullptr);
    ASSERT_EQ(vec64->size(), std::size(kWideNumbersFieldValues));
    for (size_t i{0U}; i < std::size(kWideNumbersFieldValues); ++i)
    {
        EXPECT_EQ(vec64->Get(static_cast<uoffset64_t>(i)), kWideNumbersFieldValues.at(i))
            << "mismatch at vector64 index " << i;
    }

    // The remaining fields hold tables and vectors of tables, so they are read through the generated accessors.
    const auto* full_table = fixture::GetFullTable(fbb.GetBufferPointer());
    ASSERT_NE(full_table->items(), nullptr);
    ASSERT_EQ(full_table->items()->size(), std::size(kItemsFieldValues));
    for (size_t i{0U}; i < std::size(kItemsFieldValues); ++i)
    {
        const auto* item = full_table->items()->Get(static_cast<uoffset_t>(i));
        EXPECT_EQ(item->id(), kItemsFieldValues.at(i).id) << "mismatch at item index " << i;
        EXPECT_EQ(item->label()->string_view(), kItemsFieldValues.at(i).label) << "mismatch at item index " << i;
    }

    ASSERT_NE(full_table->labels(), nullptr);
    ASSERT_EQ(full_table->labels()->size(), std::size(kLabelsFieldValues));
    for (size_t i{0U}; i < std::size(kLabelsFieldValues); ++i)
    {
        EXPECT_EQ(full_table->labels()->Get(static_cast<uoffset_t>(i))->string_view(), kLabelsFieldValues.at(i))
            << "mismatch at label index " << i;
    }

    ASSERT_NE(full_table->child(), nullptr);
    EXPECT_EQ(full_table->child()->id(), kChildIdValue);
    EXPECT_EQ(full_table->child()->label()->string_view(), kChildLabelValue);

    EXPECT_EQ(full_table->nested(), nullptr);
    EXPECT_TRUE(fixture::FullTableBufferHasIdentifier(fbb.GetBufferPointer()));
}

TEST(BuildFullTableTest, EqualsTheTableBuiltByHand)
{
    FlatBufferBuilder64 fixture_fbb{kInitialBufferCapacity};
    BuildFullTable(fixture_fbb);
    FlatBufferBuilder64 hand_built_fbb{kInitialBufferCapacity};
    BuildFullTableByHand(hand_built_fbb);

    ASSERT_EQ(hand_built_fbb.GetSize(), fixture_fbb.GetSize());
    EXPECT_EQ(std::memcmp(hand_built_fbb.GetBufferPointer(), fixture_fbb.GetBufferPointer(), fixture_fbb.GetSize()), 0);
}

TEST(BuildFullTableTest, MatchesTheDocumentedLayout)
{
    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* buffer = fbb.GetBufferPointer();
    const auto* full_table = fixture::GetFullTable(buffer);

    // The vtable and the table object.
    EXPECT_EQ(fbb.GetSize(), 312U);
    EXPECT_EQ(PositionInBuffer(buffer, table->GetVTable()), 14U);
    EXPECT_EQ(PositionInBuffer(buffer, table), 40U);
    EXPECT_EQ(ReadScalar<voffset_t>(table->GetVTable()), 26U);
    EXPECT_EQ(ReadScalar<voffset_t>(table->GetVTable() + sizeof(voffset_t)), 56U);

    // The in-table offset of each field, in field index order.
    const std::vector<std::pair<voffset_t, voffset_t>> in_table_offsets{
        {FullTable::VT_SCALAR, 8U},
        {FullTable::VT_OPTIONAL_SCALAR, 12U},
        {FullTable::VT_OPTIONAL_FLAG, 7U},
        {FullTable::VT_TEXT, 16U},
        {FullTable::VT_SECOND_TEXT, 20U},
        {FullTable::VT_NUMBERS, 24U},
        {FullTable::VT_POINT, 28U},
        {FullTable::VT_WIDE_NUMBERS, 48U},
        {FullTable::VT_ITEMS, 36U},
        {FullTable::VT_LABELS, 40U},
        {FullTable::VT_CHILD, 44U},
        {FullTable::VT_NESTED, 0U},
    };
    for (const auto& [slot, in_table_offset] : in_table_offsets)
    {
        EXPECT_EQ(table->GetOptionalFieldOffset(slot), in_table_offset) << "mismatch at slot " << slot;
    }

    // The objects the offsets point to.
    EXPECT_EQ(PositionInBuffer(buffer, full_table->child()), 96U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->child()->label()), 108U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->labels()), 120U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->labels()->Get(1U)), 132U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->labels()->Get(0U)), 144U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->items()), 156U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->items()->Get(2U)), 172U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->items()->Get(2U)->label()), 184U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->items()->Get(1U)), 196U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->items()->Get(1U)->label()), 208U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->items()->Get(0U)), 228U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->items()->Get(0U)->label()), 240U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->numbers()), 248U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->second_text()), 264U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->text()), 276U);
    EXPECT_EQ(PositionInBuffer(buffer, full_table->wide_numbers()), 288U);

    // Every item and the child share one vtable.
    EXPECT_EQ(VtablePosition(buffer, full_table->child()), 220U);
    for (const auto* item : *full_table->items())
    {
        EXPECT_EQ(VtablePosition(buffer, item), 220U) << "mismatch for item " << item->id();
    }
}

}  // namespace score::flatbuffers::test
