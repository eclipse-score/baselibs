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
#include <flatbuffers/verifier.h>

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

#include "gtest/gtest.h"
#include "score/flatbuffers/details/header_test_fixture.hpp"
#include <flatbuffers/base.h>
#include <flatbuffers/flatbuffer_builder.h>
#include <flatbuffers/table.h>

namespace score::flatbuffers::test
{

using namespace ::flatbuffers;
using fixture::FullTable;

namespace
{

// Corrupted value far larger than any buffer built in this file.
// Written as a relative offset it resolves outside the buffer, and written as a length it exceeds the buffer.
constexpr uint64_t kOutOfBoundsValue{10'000'000ULL};

// A 32-bit offset with the sign bit set.
// With a 64-bit size_t, adding it to a position does not wrap, so the bounds check rejects it before the sign check.
constexpr uoffset_t kNegativeOffset{0x8000'0000U};

// A 64-bit offset that reads as -8 when signed.
// Added to a position of at least 8, it wraps back into the buffer, so only the sign check rejects it.
constexpr uoffset64_t kNegativeOffset64{~uoffset64_t{0U} - 7U};
constexpr std::size_t kNegativeOffset64Magnitude{8U};

// A length for a 64-bit vector of 4-byte elements whose byte size overflows a 64-bit size_t.
constexpr uoffset64_t kOverflowingVector64Length{uoffset64_t{1U} << 62U};
static_assert(sizeof(std::size_t) == sizeof(uoffset64_t), "kOverflowingVector64Length assumes a 64-bit size_t");

// An identifier that differs from the one the fixture schema declares.
constexpr const char* kOtherIdentifier{"XXXX"};

// Number of tables in a buffer built by BuildFullTable: the root, one per item, and the child.
constexpr uoffset_t kFullTableTableCount{1U + static_cast<uoffset_t>(std::size(kItemsFieldValues)) + 1U};

// Nesting depth of a buffer built by BuildFullTable: the root holds the items and the child one level down.
constexpr uoffset_t kFullTableDepth{2U};

// Overwrites the vtable offset at the start of a table, so that the table's vtable lies outside the buffer.
void MoveVtableOutOfBuffer(uint8_t* const buffer, const std::size_t buffer_size, const void* const table)
{
    WriteScalar(buffer + PositionInBuffer(buffer, table), -static_cast<soffset_t>(buffer_size));
}

// Returns a finished FullTable buffer that sets only `scalar`, copied out of its builder.
std::vector<uint8_t> BuildMinimalBuffer()
{
    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    fixture::FinishFullTableBuffer(fbb, fixture::CreateFullTable(fbb, kScalarFieldValue));
    return {fbb.GetBufferPointer(), fbb.GetBufferPointer() + fbb.GetSize()};
}

// Builds and finishes a FullTable buffer whose only field is `nested`, holding the given bytes.
void BuildTableWithNested(FlatBufferBuilder64& fbb, const std::vector<uint8_t>& nested_bytes)
{
    const auto nested = fbb.CreateVector(nested_bytes);
    fixture::FullTableBuilder table_builder{fbb};
    table_builder.add_nested(nested);
    fixture::FinishFullTableBuffer(fbb, table_builder.Finish());
}

}  // namespace

// TableVerifyTest
// The verification helpers of table.h, including the Required, 64-bit-offset and WithDefault variants.
// They delegate to the verifier, so they are tested together with it.

TEST(TableVerifyTest, VerifyTableStartSucceeds)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyTableStart succeeds for a well-formed table");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_TRUE(table->VerifyTableStart(verifier));
}

TEST(TableVerifyTest, VerifyTableStartFailsForATruncatedBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyTableStart fails when the verifier's buffer is truncated before the table");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);

    // The verifier's buffer ends exactly where the table's 4-byte vtable offset begins.
    // VerifyTableStart's first bounds check therefore fails before the vtable is inspected.
    const auto table_offset = PositionInBuffer(fbb.GetBufferPointer(), table);
    Verifier verifier{fbb.GetBufferPointer(), table_offset};
    EXPECT_FALSE(table->VerifyTableStart(verifier));
}

TEST(TableVerifyTest, VerifyFieldShortCircuitsWhenAbsentAndDelegatesWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyField returns true immediately for an absent field, else delegates to the verifier");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};

    // An absent field has no stored data to check, so verification succeeds.
    // VerifyFieldRequired is the counterpart that fails on absence.
    EXPECT_TRUE(table->VerifyField<int32_t>(verifier, kAbsentFieldSlot, sizeof(int32_t)));
    EXPECT_TRUE(table->VerifyField<int32_t>(verifier, FullTable::VT_SCALAR, sizeof(int32_t)));
}

TEST(TableVerifyTest, VerifyFieldRequiredFailsWhenAbsentAndSucceedsWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyFieldRequired fails for an absent field and succeeds for a present one");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};

    EXPECT_FALSE(table->VerifyFieldRequired<int32_t>(verifier, kAbsentFieldSlot, sizeof(int32_t)));
    EXPECT_TRUE(table->VerifyFieldRequired<int32_t>(verifier, FullTable::VT_SCALAR, sizeof(int32_t)));
}

TEST(TableVerifyTest, VerifyOffsetShortCircuitsWhenAbsentAndDelegatesWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyOffset returns true immediately for an absent field, else delegates to the verifier");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};

    // An absent field has no stored offset to follow, so verification succeeds.
    // VerifyOffsetRequired is the counterpart that fails on absence.
    EXPECT_TRUE(table->VerifyOffset(verifier, kAbsentFieldSlot));
    EXPECT_TRUE(table->VerifyOffset(verifier, FullTable::VT_TEXT));
}

TEST(TableVerifyTest, VerifyOffsetRequiredFailsWhenAbsentAndSucceedsWhenPresent)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyOffsetRequired fails for an absent field and succeeds for a present one");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};

    EXPECT_FALSE(table->VerifyOffsetRequired(verifier, kAbsentFieldSlot));
    EXPECT_TRUE(table->VerifyOffsetRequired(verifier, FullTable::VT_TEXT));
}

TEST(TableVerifyTest, VerifyOffset64AndRequiredSucceedForA64BitOffsetField)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyOffset64 and VerifyOffset64Required succeed for a present 64-bit-offset field");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};

    EXPECT_TRUE(table->VerifyOffset64(verifier, FullTable::VT_WIDE_NUMBERS));
    EXPECT_TRUE(table->VerifyOffset64Required(verifier, FullTable::VT_WIDE_NUMBERS));
}

TEST(TableVerifyTest, VerifyOffset64FamilyFailsWhenAbsentOrOutOfBounds)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyOffset64Required fails for an absent field, and both VerifyOffset64 and "
                   "VerifyOffset64Required fail when a present 64-bit-offset field resolves outside the buffer");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);

    {
        Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
        // VerifyOffset64 accepts an absent field, while VerifyOffset64Required treats absence as a failure.
        EXPECT_TRUE(table->VerifyOffset64(verifier, kAbsentFieldSlot));
        EXPECT_FALSE(table->VerifyOffset64Required(verifier, kAbsentFieldSlot));
    }

    // Setting bit 32 keeps the low 32 bits, i.e. the valid offset, intact.
    // Only a full 8-byte read therefore resolves outside the buffer, which a 32-bit read would miss.
    const auto* const field_address = table->GetAddressOf(FullTable::VT_WIDE_NUMBERS);
    ASSERT_NE(field_address, nullptr);
    const auto valid_offset = ReadScalar<uoffset64_t>(field_address);
    ASSERT_TRUE(WriteRawOffset(*table, FullTable::VT_WIDE_NUMBERS, valid_offset | (uoffset64_t{1U} << 32U)));

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(table->VerifyOffset64(verifier, FullTable::VT_WIDE_NUMBERS));
    EXPECT_FALSE(table->VerifyOffset64Required(verifier, FullTable::VT_WIDE_NUMBERS));
}

TEST(TableVerifyTest, VerifyStringWithDefaultHandlesAbsentAndPresentFields)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyStringWithDefault succeeds for both an absent field and a valid string field");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};

    // An absent string field falls back to its default, so there is no stored content to verify.
    EXPECT_TRUE(table->VerifyStringWithDefault(verifier, kAbsentFieldSlot));
    EXPECT_TRUE(table->VerifyStringWithDefault(verifier, FullTable::VT_TEXT));
}

TEST(TableVerifyTest, VerifyVectorWithDefaultHandlesAbsentAndPresentFields)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyVectorWithDefault succeeds for both an absent field and a valid vector field");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};

    // An absent vector field falls back to an empty vector, so there is no stored content to verify.
    EXPECT_TRUE(table->VerifyVectorWithDefault<int32_t>(verifier, kAbsentFieldSlot));
    EXPECT_TRUE(table->VerifyVectorWithDefault<int32_t>(verifier, FullTable::VT_NUMBERS));
}

TEST(TableVerifyTest, VerifyVector64WithDefaultSucceedsForA64BitVectorField)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyVector64WithDefault succeeds for a present 64-bit-offset vector field");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};

    const bool verified = table->VerifyVector64WithDefault<int32_t, uoffset64_t>(verifier, FullTable::VT_WIDE_NUMBERS);
    EXPECT_TRUE(verified);
}

TEST(TableVerifyTest, VerifyFieldAndVerifyFieldRequiredFailWhenAlignmentCannotBeSatisfied)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyField and VerifyFieldRequired fail when the verifier's alignment check fails");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};

    // The verifier checks alignment relative to the buffer start.
    // Twice the lowest set bit of the field's buffer offset is an alignment that offset does not satisfy.
    const auto* field_address = table->GetAddressOf(FullTable::VT_SCALAR);
    ASSERT_NE(field_address, nullptr);
    const auto field_offset = PositionInBuffer(fbb.GetBufferPointer(), field_address);
    ASSERT_NE(field_offset, 0U);
    const size_t unsatisfied_alignment{(field_offset & (~field_offset + 1U)) << 1U};
    EXPECT_FALSE(table->VerifyField<int32_t>(verifier, FullTable::VT_SCALAR, unsatisfied_alignment));
    EXPECT_FALSE(table->VerifyFieldRequired<int32_t>(verifier, FullTable::VT_SCALAR, unsatisfied_alignment));
}

TEST(TableVerifyTest, VerifyOffsetAndStringHelpersRejectCorruption)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "Offset helpers reject an out-of-buffer offset, and the string helper rejects an excessive length");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    auto* string_value = table->GetPointer<String*>(FullTable::VT_TEXT);
    ASSERT_NE(string_value, nullptr);
    ASSERT_TRUE(WriteRawOffset(*table, FullTable::VT_TEXT, static_cast<uoffset_t>(kOutOfBoundsValue)));

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(table->VerifyOffset(verifier, FullTable::VT_TEXT));
    EXPECT_FALSE(table->VerifyOffsetRequired(verifier, FullTable::VT_TEXT));
    ASSERT_TRUE(table->SetPointer(FullTable::VT_TEXT, reinterpret_cast<const uint8_t*>(string_value)));
    WriteScalar(reinterpret_cast<uint8_t*>(string_value), static_cast<uoffset_t>(kOutOfBoundsValue));
    EXPECT_FALSE(table->VerifyStringWithDefault(verifier, FullTable::VT_TEXT));
}

TEST(TableVerifyTest, VerifyVectorWithDefaultFamilyFailsWhenLengthExceedsBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty(
        "Description",
        "VerifyVectorWithDefault and VerifyVector64WithDefault reject lengths exceeding the remaining buffer");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    auto* vec = table->GetMutableVectorPointerOrEmpty<int32_t>(FullTable::VT_NUMBERS);
    auto* vec64 = table->GetMutableVectorPointer64OrEmpty<int32_t, uoffset64_t>(FullTable::VT_WIDE_NUMBERS);
    ASSERT_NE(vec, nullptr);
    ASSERT_NE(vec64, nullptr);
    WriteScalar(reinterpret_cast<uint8_t*>(vec), static_cast<uoffset_t>(kOutOfBoundsValue));
    WriteScalar(reinterpret_cast<uint8_t*>(vec64), static_cast<uoffset64_t>(kOutOfBoundsValue));

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(table->VerifyVectorWithDefault<int32_t>(verifier, FullTable::VT_NUMBERS));
    EXPECT_FALSE((table->VerifyVector64WithDefault<int32_t, uoffset64_t>(verifier, FullTable::VT_WIDE_NUMBERS)));
}

// VerifierBufferTest
// Whole-buffer verification: VerifyBuffer, VerifySizePrefixedBuffer, and the generated Verify of the root type.

TEST(VerifierBufferTest, AcceptsAWellFormedBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyBuffer accepts a well-formed buffer that sets every field kind, including vectors of tables "
                   "and strings and a sub-table");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_TRUE(fixture::VerifyFullTableBuffer(verifier));
}

TEST(VerifierBufferTest, AcceptsABufferWithoutOptionalFields)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyBuffer accepts a buffer whose strings, vectors, sub-table, and nested buffer are all absent");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const auto buffer = BuildMinimalBuffer();

    Verifier verifier{buffer.data(), buffer.size()};
    EXPECT_TRUE(fixture::VerifyFullTableBuffer(verifier));
}

TEST(VerifierBufferTest, RejectsAnotherIdentifier)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyBuffer rejects a buffer whose file identifier differs from the expected one");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(verifier.VerifyBuffer<FullTable>(kOtherIdentifier));
}

TEST(VerifierBufferTest, RejectsANegativeRootOffset)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyBuffer rejects a root offset with the sign bit set");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);
    // The root offset is the first field of the buffer.
    WriteScalar(fbb.GetBufferPointer(), kNegativeOffset);

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(fixture::VerifyFullTableBuffer(verifier));
}

TEST(VerifierBufferTest, RejectsARootTableThatFailsVerification)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyBuffer rejects a buffer whose root offset is valid but whose root table holds a string "
                   "longer than the buffer");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    auto* text = table->GetPointer<String*>(FullTable::VT_TEXT);
    ASSERT_NE(text, nullptr);
    WriteScalar(reinterpret_cast<uint8_t*>(text), static_cast<uoffset_t>(kOutOfBoundsValue));

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(fixture::VerifyFullTableBuffer(verifier));
}

TEST(VerifierBufferTest, VerifySizePrefixedBufferChecksThePrefixAgainstTheBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifySizePrefixedBuffer accepts a size-prefixed buffer, and rejects a buffer too short for the "
                   "prefix, a buffer with another identifier, and a buffer whose size prefix exceeds it");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    fixture::FinishSizePrefixedFullTableBuffer(fbb, fixture::CreateFullTable(fbb, kScalarFieldValue));

    {
        Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
        EXPECT_TRUE(fixture::VerifySizePrefixedFullTableBuffer(verifier));
        EXPECT_FALSE((verifier.VerifySizePrefixedBuffer<FullTable, uoffset64_t>(kOtherIdentifier)));
    }

    // The schema declares 64-bit offsets, so the generated code uses a 64-bit size prefix.
    // A range of exactly that size is too short, because the range check requires the read to end before the buffer.
    {
        Verifier verifier{fbb.GetBufferPointer(), sizeof(uoffset64_t)};
        EXPECT_FALSE(fixture::VerifySizePrefixedFullTableBuffer(verifier));
    }

    WriteScalar(fbb.GetBufferPointer(), static_cast<uoffset64_t>(fbb.GetSize()));
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(fixture::VerifySizePrefixedFullTableBuffer(verifier));
}

// VerifierTableStartTest
// VerifyTableStart: the vtable checks and the depth and table-count limits.

TEST(VerifierTableStartTest, RejectsAVtableOutsideTheBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyTableStart rejects a table whose vtable offset points outside the buffer");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    MoveVtableOutOfBuffer(fbb.GetBufferPointer(), fbb.GetSize(), table);

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(table->VerifyTableStart(verifier));
}

TEST(VerifierTableStartTest, RejectsAnOddVtableSize)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyTableStart rejects a vtable whose size is odd, both with and without the alignment check");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    auto* const vtable = fbb.GetBufferPointer() + VtablePosition(fbb.GetBufferPointer(), table);
    const auto vtable_size = ReadScalar<voffset_t>(vtable);
    WriteScalar(vtable, static_cast<voffset_t>(vtable_size + 1U));

    {
        Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
        EXPECT_FALSE(table->VerifyTableStart(verifier));
    }

    // Without the alignment check, the odd size passes the first check and is caught by the explicit parity check.
    Verifier::Options options{};
    options.check_alignment = false;
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize(), options};
    EXPECT_FALSE(table->VerifyTableStart(verifier));
}

TEST(VerifierTableStartTest, RejectsAVtableSizeBeyondTheBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyTableStart rejects a vtable whose size field reaches past the buffer");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    const auto vtable_position = VtablePosition(fbb.GetBufferPointer(), table);
    // The largest even size; the buffer is far smaller, so the vtable cannot fit.
    WriteScalar(fbb.GetBufferPointer() + vtable_position, voffset_t{0xFFFEU});

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(table->VerifyTableStart(verifier));
}

TEST(VerifierTableStartTest, EnforcesTheMaximumDepth)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "Verification fails when tables nest deeper than max_depth, and succeeds at exactly max_depth");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);

    Verifier::Options options{};
    options.max_depth = kFullTableDepth - 1U;
    {
        Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize(), options};
        EXPECT_FALSE(fixture::VerifyFullTableBuffer(verifier));
    }

    options.max_depth = kFullTableDepth;
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize(), options};
    EXPECT_TRUE(fixture::VerifyFullTableBuffer(verifier));
}

TEST(VerifierTableStartTest, EnforcesTheMaximumTableCount)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "Verification fails when a buffer holds more tables than max_tables, and succeeds at exactly "
                   "max_tables");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);

    Verifier::Options options{};
    options.max_tables = kFullTableTableCount - 1U;
    {
        Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize(), options};
        EXPECT_FALSE(fixture::VerifyFullTableBuffer(verifier));
    }

    options.max_tables = kFullTableTableCount;
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize(), options};
    EXPECT_TRUE(fixture::VerifyFullTableBuffer(verifier));
}

// VerifierOffsetTest
// VerifyOffset for 32-bit and 64-bit offsets.

TEST(VerifierOffsetTest, RejectsAnOffsetFieldOutsideTheBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyOffset rejects an offset field that itself lies outside the verified range");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* field_address = table->GetAddressOf(FullTable::VT_TEXT);
    ASSERT_NE(field_address, nullptr);

    // The verified range ends where the offset field begins, so the field cannot be read.
    Verifier verifier{fbb.GetBufferPointer(), PositionInBuffer(fbb.GetBufferPointer(), field_address)};
    EXPECT_FALSE(table->VerifyOffset(verifier, FullTable::VT_TEXT));
}

TEST(VerifierOffsetTest, RejectsZeroAndNegativeOffsets)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyOffset rejects an offset of zero, which would point at itself, a 32-bit offset with the "
                   "sign bit set, and a 64-bit offset that is negative when read as signed although it wraps back "
                   "into the buffer");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);

    ASSERT_TRUE(WriteRawOffset(*table, FullTable::VT_TEXT, uoffset_t{0U}));
    ASSERT_TRUE(WriteRawOffset(*table, FullTable::VT_SECOND_TEXT, kNegativeOffset));
    ASSERT_TRUE(WriteRawOffset(*table, FullTable::VT_WIDE_NUMBERS, kNegativeOffset64));
    // kNegativeOffset64 lands inside the buffer only if the field lies far enough from the buffer start.
    const std::size_t wide_numbers_position{
        static_cast<std::size_t>(table->GetAddressOf(FullTable::VT_WIDE_NUMBERS) - fbb.GetBufferPointer())};
    ASSERT_GE(wide_numbers_position, kNegativeOffset64Magnitude);

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(table->VerifyOffset(verifier, FullTable::VT_TEXT));
    EXPECT_FALSE(table->VerifyOffset(verifier, FullTable::VT_SECOND_TEXT));
    EXPECT_FALSE(table->VerifyOffset64(verifier, FullTable::VT_WIDE_NUMBERS));
}

// VerifierStringTest
// VerifyString and VerifyVectorOfStrings.

TEST(VerifierStringTest, RejectsAStringWithoutTerminator)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyString rejects a string whose terminating byte is not zero");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    auto* text = table->GetPointer<String*>(FullTable::VT_TEXT);
    ASSERT_NE(text, nullptr);

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_TRUE(verifier.VerifyString(text));

    // The terminator follows the length field and the characters.
    auto* const terminator = reinterpret_cast<uint8_t*>(text) + sizeof(uoffset_t) + text->size();
    WriteScalar(terminator, uint8_t{'x'});
    EXPECT_FALSE(verifier.VerifyString(text));
}

TEST(VerifierStringTest, RejectsAStringWhoseTerminatorLiesOutsideTheBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyString rejects a string whose characters fit in the verified range but whose terminator does "
                   "not");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* text = table->GetPointer<const String*>(FullTable::VT_TEXT);
    ASSERT_NE(text, nullptr);
    const auto terminator_position = PositionInBuffer(fbb.GetBufferPointer(), text) + sizeof(uoffset_t) + text->size();

    Verifier verifier{fbb.GetBufferPointer(), terminator_position};
    EXPECT_FALSE(verifier.VerifyString(text));
}

TEST(VerifierStringTest, RejectsAMisalignedString)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "VerifyString rejects a string whose length field is not aligned");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* text = table->GetPointer<const String*>(FullTable::VT_TEXT);
    ASSERT_NE(text, nullptr);
    // The verifier only computes the position of this pointer; it rejects it before reading through it.
    const auto* misaligned_text = reinterpret_cast<const String*>(reinterpret_cast<const uint8_t*>(text) + 1U);

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(verifier.VerifyString(misaligned_text));
}

TEST(VerifierStringTest, VerifyVectorOfStringsChecksEveryElement)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyVectorOfStrings accepts an absent vector and a valid one, and rejects a vector with one "
                   "corrupt string");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);
    const auto* labels = fixture::GetFullTable(fbb.GetBufferPointer())->labels();
    ASSERT_NE(labels, nullptr);
    ASSERT_GE(labels->size(), 2U);

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_TRUE(verifier.VerifyVectorOfStrings(nullptr));
    EXPECT_TRUE(verifier.VerifyVectorOfStrings(labels));

    // Corrupting the last element shows that the check does not stop after the first one.
    const auto* last_label = labels->Get(labels->size() - 1U);
    auto* const last_label_bytes = fbb.GetBufferPointer() + PositionInBuffer(fbb.GetBufferPointer(), last_label);
    WriteScalar(last_label_bytes, static_cast<uoffset_t>(kOutOfBoundsValue));
    EXPECT_FALSE(verifier.VerifyVectorOfStrings(labels));
}

// VerifierVectorTest
// VerifyVector and its overflow guard.

TEST(VerifierVectorTest, RejectsALengthWhoseByteSizeWouldOverflow)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyVector rejects a length whose byte size exceeds the maximum buffer size, before computing "
                   "that byte size");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    auto* wide_numbers = table->GetPointer64<Vector64<int32_t>*>(FullTable::VT_WIDE_NUMBERS);
    ASSERT_NE(wide_numbers, nullptr);

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_TRUE(verifier.VerifyVector(wide_numbers));

    // The byte size of this length, 8 + 4 * 2^62, wraps around to 8, which fits in the buffer.
    // Only the overflow guard can therefore reject it.
    WriteScalar(reinterpret_cast<uint8_t*>(wide_numbers), kOverflowingVector64Length);
    EXPECT_FALSE(verifier.VerifyVector(wide_numbers));
}

// VerifierTableTest
// VerifyTable and VerifyVectorOfTables.

TEST(VerifierTableTest, VerifyTableAcceptsAbsentAndValidTablesAndRejectsACorruptOne)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyTable accepts an absent sub-table and a valid one, and rejects a sub-table whose vtable lies "
                   "outside the buffer");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);
    const auto* child = fixture::GetFullTable(fbb.GetBufferPointer())->child();
    ASSERT_NE(child, nullptr);

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_TRUE(verifier.VerifyTable(static_cast<const fixture::Item*>(nullptr)));
    EXPECT_TRUE(verifier.VerifyTable(child));

    MoveVtableOutOfBuffer(fbb.GetBufferPointer(), fbb.GetSize(), child);
    EXPECT_FALSE(verifier.VerifyTable(child));
}

TEST(VerifierTableTest, VerifyVectorOfTablesChecksEveryElement)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyVectorOfTables accepts an absent vector and a valid one, and rejects a vector with one "
                   "corrupt table");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);
    const auto* items = fixture::GetFullTable(fbb.GetBufferPointer())->items();
    ASSERT_NE(items, nullptr);
    ASSERT_GE(items->size(), 2U);

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_TRUE(verifier.VerifyVectorOfTables(static_cast<const Vector<Offset<fixture::Item>>*>(nullptr)));
    EXPECT_TRUE(verifier.VerifyVectorOfTables(items));

    // Corrupting the last element shows that the check does not stop after the first one.
    // The items share one vtable, so the corruption goes into the table's own vtable offset instead.
    MoveVtableOutOfBuffer(fbb.GetBufferPointer(), fbb.GetSize(), items->Get(items->size() - 1U));
    EXPECT_FALSE(verifier.VerifyVectorOfTables(items));
}

// VerifierNestedBufferTest
// VerifyNestedFlatBuffer.

TEST(VerifierNestedBufferTest, AcceptsAValidNestedBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "Verification of the outer buffer also verifies a valid nested buffer");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildTableWithNested(fbb, BuildMinimalBuffer());

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_TRUE(fixture::VerifyFullTableBuffer(verifier));
}

TEST(VerifierNestedBufferTest, RejectsANestedBufferBelowTheMinimumSize)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "Verification fails when a nested buffer is shorter than the smallest valid FlatBuffer");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildTableWithNested(fbb, std::vector<uint8_t>(FLATBUFFERS_MIN_BUFFER_SIZE - 1U, uint8_t{0U}));

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(fixture::VerifyFullTableBuffer(verifier));
}

TEST(VerifierNestedBufferTest, RejectsACorruptNestedBufferUnlessTheCheckIsDisabled)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "Verification fails for a nested buffer whose root offset points outside it, unless the "
                   "check_nested_flatbuffers option is off");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    auto nested_bytes = BuildMinimalBuffer();
    WriteScalar(nested_bytes.data(), static_cast<uoffset_t>(kOutOfBoundsValue));
    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildTableWithNested(fbb, nested_bytes);

    {
        Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
        EXPECT_FALSE(fixture::VerifyFullTableBuffer(verifier));
    }

    Verifier::Options options{};
    options.check_nested_flatbuffers = false;
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize(), options};
    EXPECT_TRUE(fixture::VerifyFullTableBuffer(verifier));
}

// VerifierRangeTest
// The range checks that the typed checks build on, and the alignment option.

TEST(VerifierRangeTest, VerifyFieldRejectsAnAlignedFieldPastTheVerifiedRange)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyField rejects a correctly aligned scalar field that lies past the end of the verified range");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* field_address = table->GetAddressOf(FullTable::VT_SCALAR);
    ASSERT_NE(field_address, nullptr);

    // The verified range ends where the field begins, so only the range check, not the alignment check, fails.
    Verifier verifier{fbb.GetBufferPointer(), PositionInBuffer(fbb.GetBufferPointer(), field_address)};
    EXPECT_FALSE(table->VerifyField<int32_t>(verifier, FullTable::VT_SCALAR, sizeof(int32_t)));
}

TEST(VerifierRangeTest, VerifyFromPointerChecksTheRangeAgainstTheBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyFromPointer accepts a range that ends inside the buffer and rejects one that ends past it");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);
    const auto* const buffer = fbb.GetBufferPointer();
    const auto size = static_cast<std::size_t>(fbb.GetSize());

    Verifier verifier{buffer, size};
    // The check requires the range to be strictly shorter than the buffer.
    EXPECT_TRUE(verifier.VerifyFromPointer(buffer + 1U, size - 1U));
    EXPECT_FALSE(verifier.VerifyFromPointer(buffer + 1U, size));
}

TEST(VerifierRangeTest, VerifyFieldStructChecksAlignmentAndRange)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyFieldStruct accepts an inline struct within the buffer, and rejects it for an alignment it "
                   "does not satisfy and for a size that reaches past the buffer");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* table_start = reinterpret_cast<const uint8_t*>(table);
    const auto field_offset = table->GetOptionalFieldOffset(FullTable::VT_POINT);
    ASSERT_NE(field_offset, 0U);
    const auto field_position = PositionInBuffer(fbb.GetBufferPointer(), table_start + field_offset);
    // Twice the lowest set bit of the field's position is an alignment that position does not satisfy.
    const std::size_t unsatisfied_alignment{(field_position & (~field_position + 1U)) << 1U};

    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_TRUE(
        verifier.VerifyFieldStruct(table_start, field_offset, sizeof(fixture::Point2D), alignof(fixture::Point2D)));
    EXPECT_FALSE(
        verifier.VerifyFieldStruct(table_start, field_offset, sizeof(fixture::Point2D), unsatisfied_alignment));
    EXPECT_FALSE(verifier.VerifyFieldStruct(table_start, field_offset, fbb.GetSize(), alignof(fixture::Point2D)));
}

TEST(VerifierRangeTest, AlignmentIsNotCheckedWhenTheOptionIsOff)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "With check_alignment off, a field verified with an alignment its position does not satisfy is "
                   "accepted");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildFullTable(fbb);
    const auto* field_address = table->GetAddressOf(FullTable::VT_SCALAR);
    ASSERT_NE(field_address, nullptr);
    const auto field_position = PositionInBuffer(fbb.GetBufferPointer(), field_address);
    const std::size_t unsatisfied_alignment{(field_position & (~field_position + 1U)) << 1U};

    Verifier::Options options{};
    options.check_alignment = false;
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize(), options};
    EXPECT_TRUE(table->VerifyField<int32_t>(verifier, FullTable::VT_SCALAR, unsatisfied_alignment));
}

// SizeVerifierTest
// The verifier that tracks the extent of the verified data, and GetComputedSize.

TEST(SizeVerifierTest, ComputesTheSizeOfAVerifiedBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "After verifying a buffer followed by unrelated bytes, GetComputedSize returns the size of the "
                   "buffer alone");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    auto bytes = BuildMinimalBuffer();
    const auto buffer_size = bytes.size();
    constexpr std::size_t kTrailingBytes{16U};
    bytes.resize(buffer_size + kTrailingBytes, uint8_t{0U});

    SizeVerifier verifier{bytes.data(), bytes.size()};
    ASSERT_TRUE(fixture::VerifyFullTableBuffer(verifier));
    EXPECT_EQ(verifier.GetComputedSize(), buffer_size);
}

TEST(SizeVerifierTest, ComputedSizeExcludesTrailingPadding)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "For a buffer with 64-bit content, GetComputedSize covers the verified data but not the alignment "
                   "padding the builder appends after it");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);

    SizeVerifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    ASSERT_TRUE(fixture::VerifyFullTableBuffer(verifier));
    // The 64-bit content is padded to its own alignment, so less than one 64-bit unit can remain unverified.
    // The padding itself is not verified, so the computed size stops short of the buffer size.
    EXPECT_LT(verifier.GetComputedSize(), fbb.GetSize());
    EXPECT_GT(verifier.GetComputedSize(), fbb.GetSize() - sizeof(uoffset64_t));
}

TEST(SizeVerifierTest, ComputedSizeIsZeroAfterAFailedVerification)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "After a failed verification, GetComputedSize returns 0");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    auto* table = BuildFullTable(fbb);
    ASSERT_TRUE(WriteRawOffset(*table, FullTable::VT_TEXT, static_cast<uoffset_t>(kOutOfBoundsValue)));

    SizeVerifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    EXPECT_FALSE(fixture::VerifyFullTableBuffer(verifier));
    EXPECT_EQ(verifier.GetComputedSize(), 0U);
}

TEST(SizeVerifierTest, RejectsABufferWhoseAlignedSizeExceedsTheGivenLength)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description",
                   "VerifyBuffer with size tracking fails when the verified data, rounded up to the offset alignment, "
                   "reaches past the given length");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "boundary-values");

    // The string is serialized first, so it ends up last in the buffer, followed only by alignment padding.
    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto text_offset = fbb.CreateString(kTextFieldValue);
    fixture::FinishFullTableBuffer(fbb,
                                   fixture::CreateFullTable(fbb, kScalarFieldValue, nullopt, nullopt, text_offset));
    const auto* text = fixture::GetFullTable(fbb.GetBufferPointer())->text();
    ASSERT_NE(text, nullptr);

    // Cut the buffer right after the terminator, so every verified byte is still inside it.
    const auto length = PositionInBuffer(fbb.GetBufferPointer(), text) + sizeof(uoffset_t) + text->size() + 1U;
    ASSERT_NE(length % sizeof(uoffset_t), 0U) << "the test needs a length that is not a multiple of the alignment";

    {
        Verifier verifier{fbb.GetBufferPointer(), length};
        EXPECT_TRUE(fixture::VerifyFullTableBuffer(verifier));
    }

    SizeVerifier verifier{fbb.GetBufferPointer(), length};
    EXPECT_FALSE(fixture::VerifyFullTableBuffer(verifier));
}

// VerifierDeathTest
// Misuse that the verifier reports with an assertion instead of a return value.

TEST(VerifierDeathTest, ConstructionAssertsOnABufferNotSmallerThanMaxSize)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "Constructing a verifier for a buffer of at least max_size bytes asserts");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);
    Verifier::Options options{};
    options.max_size = fbb.GetSize();

    const auto construct_verifier = [&fbb, &options]() {
        const Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize(), options};
        static_cast<void>(verifier);
    };
    EXPECT_DEATH(construct_verifier(), "");
}

TEST(VerifierDeathTest, GetComputedSizeAssertsWithoutSizeTracking)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__verification");
    RecordProperty("Description", "GetComputedSize asserts on a verifier that does not track the verified size");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    BuildFullTable(fbb);
    Verifier verifier{fbb.GetBufferPointer(), fbb.GetSize()};
    ASSERT_TRUE(fixture::VerifyFullTableBuffer(verifier));

    EXPECT_DEATH(static_cast<void>(verifier.GetComputedSize()), "");
}

}  // namespace score::flatbuffers::test
