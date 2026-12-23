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
#include <flatbuffers/table.h>

#include <cstdint>
#include <iterator>

#include "gtest/gtest.h"
#include "score/flatbuffers/details/header_test_fixture.hpp"
#include <flatbuffers/flatbuffer_builder.h>

namespace score::flatbuffers::test
{

using namespace ::flatbuffers;
using fixture::FullTable;

// ScalarFieldTest
// GetField / SetField (3-arg and 2-arg overloads).

TEST(ScalarFieldTest, GetFieldReturnsStoredValue)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetField returns the stored value when the field is present");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    EXPECT_EQ(table->GetField<int32_t>(FullTable::VT_SCALAR, kFieldDefault), kScalarFieldValue);
}

TEST(ScalarFieldTest, GetFieldReturnsDefaultWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetField returns the supplied default when the field is absent");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);

    EXPECT_EQ(table->GetField<int32_t>(kFirstSlotPastVtable, kFieldDefault), kFieldDefault);
    EXPECT_EQ(table->GetField<int32_t>(kAbsentFieldSlot, kFieldDefault), kFieldDefault);
}

TEST(ScalarFieldTest, SkippedSlotInsideVtableIsTreatedAsAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "GetField, CheckField, GetAddressOf and GetOptional all treat a vtable slot that stores "
                   "offset 0 as absent, without disturbing an adjacent written field");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto start = fbb.StartTable();
    fbb.AddElement<int32_t>(FullTable::VT_SCALAR, kScalarFieldValue, 0);
    fbb.AddElement<uint8_t>(FullTable::VT_OPTIONAL_FLAG, static_cast<uint8_t>(kOptionalFlagFieldValue), 0U);
    const auto root = fbb.EndTable(start);
    fbb.Finish(Offset<Table>(root));
    const auto* table = GetRoot<Table>(fbb.GetBufferPointer());

    EXPECT_EQ(table->GetField<int32_t>(FullTable::VT_OPTIONAL_SCALAR, kFieldDefault), kFieldDefault);
    EXPECT_FALSE(table->CheckField(FullTable::VT_OPTIONAL_SCALAR));
    EXPECT_EQ(table->GetAddressOf(FullTable::VT_OPTIONAL_SCALAR), nullptr);
    EXPECT_FALSE((table->GetOptional<int32_t, int32_t>(FullTable::VT_OPTIONAL_SCALAR).has_value()));
    EXPECT_EQ(table->GetField<int32_t>(FullTable::VT_SCALAR, kFieldDefault), kScalarFieldValue);
}

TEST(ScalarFieldTest, SetFieldWithDefaultWhenAbsentReturnsWhetherValEqualsDefault)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "SetField(field,val,def) on an absent field returns IsTheSameAs(val,def) without writing");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    // An absent field already reads back as the default, so setting it to that value needs no write and succeeds.
    EXPECT_TRUE(table->SetField<int32_t>(kAbsentFieldSlot, kMutatedValue, kMutatedValue));
    EXPECT_FALSE(table->SetField<int32_t>(kAbsentFieldSlot, kMutatedValue, kFieldDefault));
}

TEST(ScalarFieldTest, SetFieldWithDefaultWhenPresentWritesAndReturnsTrue)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "SetField(field,val,def) on a present field writes the value and returns true");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    EXPECT_TRUE(table->SetField<int32_t>(FullTable::VT_SCALAR, kMutatedValue, kFieldDefault));
    EXPECT_EQ(table->GetField<int32_t>(FullTable::VT_SCALAR, kFieldDefault), kMutatedValue);
}

TEST(ScalarFieldTest, SetFieldWithoutDefaultWhenAbsentReturnsFalse)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "SetField(field,val) on an absent field does not write and returns false");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    EXPECT_FALSE(table->SetField<int32_t>(kAbsentFieldSlot, kMutatedValue));
}

TEST(ScalarFieldTest, SetFieldWithoutDefaultWhenPresentWritesAndReturnsTrue)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "SetField(field,val) on a present field writes the value and returns true");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    EXPECT_TRUE(table->SetField<int32_t>(FullTable::VT_SCALAR, kMutatedValue));
    EXPECT_EQ(table->GetField<int32_t>(FullTable::VT_SCALAR, kFieldDefault), kMutatedValue);
}

// PointerFieldTest
// GetPointer / GetAddressOf / SetPointer (string-backed fields).

TEST(PointerFieldTest, GetPointerReturnsTargetWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetPointer resolves a present offset field, through both const and non-const");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    const Table* const_table{table};

    const auto* string_value = table->GetPointer<const String*>(FullTable::VT_TEXT);
    ASSERT_NE(string_value, nullptr);
    EXPECT_EQ(string_value->string_view(), kTextFieldValue);

    const auto* const_string_value = const_table->GetPointer<const String*>(FullTable::VT_TEXT);
    ASSERT_NE(const_string_value, nullptr);
    EXPECT_EQ(const_string_value->string_view(), kTextFieldValue);
}

TEST(PointerFieldTest, GetPointerReturnsNullWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetPointer returns nullptr for an absent offset field");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    const Table* const_table{table};

    EXPECT_EQ(table->GetPointer<const String*>(kAbsentFieldSlot), nullptr);
    EXPECT_EQ(const_table->GetPointer<const String*>(kAbsentFieldSlot), nullptr);
}

TEST(PointerFieldTest, GetAddressOfReturnsFieldAddressWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetAddressOf returns a non-null address for a present field, const and non-const");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    const Table* const_table{table};

    EXPECT_NE(table->GetAddressOf(FullTable::VT_SCALAR), nullptr);
    EXPECT_NE(const_table->GetAddressOf(FullTable::VT_SCALAR), nullptr);
}

TEST(PointerFieldTest, GetAddressOfReturnsNullWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetAddressOf returns nullptr for an absent field, const and non-const");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    const Table* const_table{table};

    EXPECT_EQ(table->GetAddressOf(kAbsentFieldSlot), nullptr);
    EXPECT_EQ(const_table->GetAddressOf(kAbsentFieldSlot), nullptr);
}

TEST(PointerFieldTest, SetPointerWhenAbsentReturnsFalse)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "SetPointer on an absent field does not write and returns false");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    const auto* target = table->GetPointer<const String*>(FullTable::VT_TEXT);
    ASSERT_NE(target, nullptr);
    EXPECT_FALSE(table->SetPointer(kAbsentFieldSlot, reinterpret_cast<const uint8_t*>(target)));
}

TEST(PointerFieldTest, SetPointerWhenPresentRetargetsField)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "SetPointer repoints a present offset field at a new target and returns true");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    const auto* new_target = table->GetPointer<const String*>(FullTable::VT_SECOND_TEXT);
    ASSERT_NE(new_target, nullptr);

    EXPECT_TRUE(table->SetPointer(FullTable::VT_TEXT, reinterpret_cast<const uint8_t*>(new_target)));
    const auto* read_back = table->GetPointer<const String*>(FullTable::VT_TEXT);
    ASSERT_NE(read_back, nullptr);
    EXPECT_EQ(read_back->string_view(), kSecondTextFieldValue);
}

// Pointer64Test
// GetPointer64 (64-bit-offset field access).

TEST(Pointer64Test, GetPointer64ReturnsTargetWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetPointer64 resolves a present 64-bit-offset field, const and non-const");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    const Table* const_table{table};

    const auto* vec = table->GetPointer64<const Vector64<int32_t>*>(FullTable::VT_WIDE_NUMBERS);
    ASSERT_NE(vec, nullptr);
    ASSERT_EQ(vec->size(), std::size(kWideNumbersFieldValues));
    EXPECT_EQ(vec->Get(0), kWideNumbersFieldValues[0]);

    const auto* vec_const = const_table->GetPointer64<const Vector64<int32_t>*>(FullTable::VT_WIDE_NUMBERS);
    ASSERT_NE(vec_const, nullptr);
    EXPECT_EQ(vec_const->Get(2), kWideNumbersFieldValues[2]);
}

TEST(Pointer64Test, GetPointer64ReturnsNullWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "GetPointer64 returns nullptr for an absent 64-bit-offset field, const and non-const");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    const Table* const_table{table};

    EXPECT_EQ(table->GetPointer64<const Vector64<int32_t>*>(kAbsentFieldSlot), nullptr);
    EXPECT_EQ(const_table->GetPointer64<const Vector64<int32_t>*>(kAbsentFieldSlot), nullptr);
}

// VectorFieldTest
// GetVectorPointerOrEmpty / GetMutableVectorPointerOrEmpty (32-bit-offset vectors).

TEST(VectorFieldTest, GetVectorPointerOrEmptyReturnsVectorWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetVectorPointerOrEmpty returns the stored vector when the field is present");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* vec = table->GetVectorPointerOrEmpty<int32_t>(FullTable::VT_NUMBERS);
    ASSERT_NE(vec, nullptr);
    ASSERT_EQ(vec->size(), std::size(kNumbersFieldValues));
    EXPECT_EQ(vec->Get(0), kNumbersFieldValues[0]);
    EXPECT_EQ(vec->Get(2), kNumbersFieldValues[2]);
}

TEST(VectorFieldTest, GetVectorPointerOrEmptyReturnsEmptyVectorWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetVectorPointerOrEmpty returns a zero-length vector when the field is absent");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* vec = table->GetVectorPointerOrEmpty<int32_t>(kAbsentFieldSlot);
    ASSERT_NE(vec, nullptr);
    EXPECT_EQ(vec->size(), 0U);
}

TEST(VectorFieldTest, GetMutableVectorPointerOrEmptyAllowsMutationWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetMutableVectorPointerOrEmpty returns a mutable view of a present vector field");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    auto* vec = table->GetMutableVectorPointerOrEmpty<int32_t>(FullTable::VT_NUMBERS);
    ASSERT_NE(vec, nullptr);
    vec->Mutate(0, kMutatedValue);
    const auto* read_back = table->GetVectorPointerOrEmpty<int32_t>(FullTable::VT_NUMBERS);
    ASSERT_NE(read_back, nullptr);
    EXPECT_EQ(read_back->Get(0), kMutatedValue);
}

TEST(VectorFieldTest, GetMutableVectorPointerOrEmptyReturnsEmptyVectorWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "GetMutableVectorPointerOrEmpty returns a zero-length vector when the field is absent");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    auto* vec = table->GetMutableVectorPointerOrEmpty<int32_t>(kAbsentFieldSlot);
    ASSERT_NE(vec, nullptr);
    EXPECT_EQ(vec->size(), 0U);
}

// VectorField64Test
// GetVectorPointer64OrEmpty / GetMutableVectorPointer64OrEmpty (64-bit-offset vectors).

TEST(VectorField64Test, GetVectorPointer64OrEmptyReturnsVectorWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetVectorPointer64OrEmpty returns the stored vector when the field is present");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* vec = table->GetVectorPointer64OrEmpty<int32_t, uoffset64_t>(FullTable::VT_WIDE_NUMBERS);
    ASSERT_NE(vec, nullptr);
    ASSERT_EQ(vec->size(), std::size(kWideNumbersFieldValues));
    EXPECT_EQ(vec->Get(1), kWideNumbersFieldValues[1]);
}

TEST(VectorField64Test, GetVectorPointer64OrEmptyReturnsEmptyVectorWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetVectorPointer64OrEmpty returns a zero-length vector when the field is absent");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* vec = table->GetVectorPointer64OrEmpty<int32_t, uoffset64_t>(kAbsentFieldSlot);
    ASSERT_NE(vec, nullptr);
    EXPECT_EQ(vec->size(), 0U);
}

TEST(VectorField64Test, GetMutableVectorPointer64OrEmptyAllowsMutationWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "GetMutableVectorPointer64OrEmpty returns a mutable view of a present 64-bit-offset vector field");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    auto* vec = table->GetMutableVectorPointer64OrEmpty<int32_t, uoffset64_t>(FullTable::VT_WIDE_NUMBERS);
    ASSERT_NE(vec, nullptr);
    vec->Mutate(0, kMutatedValue);
    const auto* read_back = table->GetVectorPointer64OrEmpty<int32_t, uoffset64_t>(FullTable::VT_WIDE_NUMBERS);
    ASSERT_NE(read_back, nullptr);
    EXPECT_EQ(read_back->Get(0), kMutatedValue);
}

TEST(VectorField64Test, GetMutableVectorPointer64OrEmptyReturnsEmptyVectorWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "GetMutableVectorPointer64OrEmpty returns a zero-length vector when the field is absent");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    auto* vec = table->GetMutableVectorPointer64OrEmpty<int32_t, uoffset64_t>(kAbsentFieldSlot);
    ASSERT_NE(vec, nullptr);
    EXPECT_EQ(vec->size(), 0U);
}

// StructFieldTest
// GetStruct.

TEST(StructFieldTest, GetStructReturnsInlineStructWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetStruct returns a pointer to the inline struct when the field is present");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* point = table->GetStruct<const fixture::Point2D*>(FullTable::VT_POINT);
    ASSERT_NE(point, nullptr);
    EXPECT_EQ(point->x(), kPointFieldX);
    EXPECT_EQ(point->y(), kPointFieldY);
}

TEST(StructFieldTest, GetStructReturnsNullWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetStruct returns nullptr when the field is absent");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    EXPECT_EQ(table->GetStruct<const fixture::Point2D*>(kAbsentFieldSlot), nullptr);
}

// OptionalFieldTest
// GetOptional, generic template and the <uint8_t, bool> specialization.

TEST(OptionalFieldTest, GetOptionalGenericReturnsValueWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetOptional<Raw,Face> (generic template) returns an engaged Optional when present");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto value = table->GetOptional<int32_t, int32_t>(FullTable::VT_OPTIONAL_SCALAR);
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, kOptionalScalarFieldValue);
}

TEST(OptionalFieldTest, GetOptionalGenericReturnsEmptyWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetOptional<Raw,Face> (generic template) returns a disengaged Optional when absent");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto value = table->GetOptional<int32_t, int32_t>(kAbsentFieldSlot);
    EXPECT_FALSE(value.has_value());
}

TEST(OptionalFieldTest, GetOptionalBoolSpecializationReturnsValueWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetOptional<uint8_t,bool> specialization returns an engaged Optional when present");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto value = table->GetOptional<uint8_t, bool>(FullTable::VT_OPTIONAL_FLAG);
    ASSERT_TRUE(value.has_value());
    EXPECT_TRUE(*value);
}

TEST(OptionalFieldTest, GetOptionalBoolSpecializationReturnsFalseWhenPresentAndZero)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "GetOptional<uint8_t,bool> specialization returns an engaged Optional(false) when the field is "
                   "present but its stored byte is 0, distinguishing field presence from the stored value");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    // ForceDefaults makes the builder serialize this field even though its value equals the default.
    // Without it, AddElement would omit the field and GetOptional would report it as absent.
    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    fbb.ForceDefaults(true);
    const auto start = fbb.StartTable();
    fbb.AddElement<uint8_t>(FullTable::VT_OPTIONAL_FLAG, 0U, 0U);
    const auto root = fbb.EndTable(start);
    fbb.Finish(Offset<Table>(root));
    const auto* table = GetRoot<Table>(fbb.GetBufferPointer());

    const auto value = table->GetOptional<uint8_t, bool>(FullTable::VT_OPTIONAL_FLAG);
    ASSERT_TRUE(value.has_value());
    EXPECT_FALSE(*value);
}

TEST(OptionalFieldTest, GetOptionalBoolSpecializationReturnsEmptyWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetOptional<uint8_t,bool> specialization returns a disengaged Optional when absent");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto value = table->GetOptional<uint8_t, bool>(kAbsentFieldSlot);
    EXPECT_FALSE(value.has_value());
}

// CheckFieldTest

TEST(CheckFieldTest, ReturnsTrueWhenPresentAndFalseWhenAbsent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "CheckField reports whether the field's offset is set in the vtable");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    EXPECT_TRUE(table->CheckField(FullTable::VT_SCALAR));
    EXPECT_FALSE(table->CheckField(kAbsentFieldSlot));
}

}  // namespace score::flatbuffers::test
