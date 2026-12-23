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
#include <flatbuffers/string.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "gtest/gtest.h"
#include "score/flatbuffers/details/header_test_fixture.hpp"
#include <flatbuffers/flatbuffer_builder.h>

// string.h declares the string_view accessors only when FlatBuffers detects a usable string_view type.
// This repository is C++17, so <string_view> is always available; fail loudly if that ever stops holding,
// rather than silently dropping those accessors from this test.
#ifndef FLATBUFFERS_HAS_STRING_VIEW
#error "flatbuffers string tests require FLATBUFFERS_HAS_STRING_VIEW"
#endif

namespace score::flatbuffers::test
{

using namespace ::flatbuffers;
using fixture::FullTable;

namespace
{

// The strings sit in the shared table's `text` and `second_text` fields, which have fields both before and after
// them: their in-table offsets are then ones the vtable has to supply, rather than ones a reader could assume.
constexpr voffset_t kLeadingStringFieldSlot{FullTable::VT_TEXT};
constexpr voffset_t kNextStringFieldSlot{FullTable::VT_SECOND_TEXT};

constexpr char kLeadingStringValue[]{"leading"};
constexpr char kNextStringValue[]{"next"};

// A strict prefix of kLeadingStringValue, used to test that operator< breaks ties on length
// once the common bytes compare equal.
constexpr char kShortPrefixValue[]{"lead"};

constexpr char kEmbeddedNulValue[]{"embedded\0value"};
constexpr std::size_t kEmbeddedNulLength{14U};

// Builds the shared fixture table with the two given strings.
// The FlatBufferBuilder must outlive the returned pointer.
Table* BuildTable(FlatBufferBuilder64& fbb,
                  std::string_view leading_str = kLeadingStringValue,
                  std::string_view next_str = kNextStringValue)
{
    return BuildFullTable(fbb, leading_str, next_str);
}

// Takes a string_view by value, so that passing a String to it exercises the implicit conversion in a
// function-argument context rather than in a copy-initialization.
::flatbuffers::string_view PassThroughStringView(::flatbuffers::string_view value) noexcept
{
    return value;
}

}  // namespace

// StringAccessorTest
// c_str / str / string_view / implicit string_view conversion.

TEST(StringAccessorTest, AccessorsReturnTheStoredText)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "c_str, str and string_view all return the text stored in a String field");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildTable(fbb);

    const auto* leading_string_value = table->GetPointer<const String*>(kLeadingStringFieldSlot);
    ASSERT_NE(leading_string_value, nullptr);
    EXPECT_STREQ(leading_string_value->c_str(), kLeadingStringValue);
    EXPECT_EQ(leading_string_value->str(), std::string{kLeadingStringValue});
    EXPECT_EQ(leading_string_value->string_view(), ::flatbuffers::string_view{kLeadingStringValue});

    const auto* next_string_value = table->GetPointer<const String*>(kNextStringFieldSlot);
    ASSERT_NE(next_string_value, nullptr);
    EXPECT_STREQ(next_string_value->c_str(), kNextStringValue);
    EXPECT_EQ(next_string_value->str(), std::string{kNextStringValue});
    EXPECT_EQ(next_string_value->string_view(), ::flatbuffers::string_view{kNextStringValue});
}

TEST(StringAccessorTest, ImplicitConversionYieldsAStringView)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "A String converts implicitly to a string_view over its stored text, both in a copy-initialization "
                   "and when passed to a function taking a string_view by value");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildTable(fbb);

    const String* leading_string_value = table->GetPointer<const String*>(kLeadingStringFieldSlot);
    ASSERT_NE(leading_string_value, nullptr);
    const ::flatbuffers::string_view converted_leading_string_value = *leading_string_value;
    EXPECT_EQ(converted_leading_string_value, ::flatbuffers::string_view{kLeadingStringValue});
    EXPECT_EQ(PassThroughStringView(*leading_string_value), ::flatbuffers::string_view{kLeadingStringValue});

    const String* next_string_value = table->GetPointer<const String*>(kNextStringFieldSlot);
    ASSERT_NE(next_string_value, nullptr);
    const ::flatbuffers::string_view converted_next_string_value = *next_string_value;
    EXPECT_EQ(converted_next_string_value, ::flatbuffers::string_view{kNextStringValue});
    EXPECT_EQ(PassThroughStringView(*next_string_value), ::flatbuffers::string_view{kNextStringValue});
}

TEST(StringAccessorTest, AccessorsReturningALengthKeepAnInteriorNul)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "For a string holding an interior NUL, str and string_view report the stored length while c_str "
                   "stops at that NUL");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const std::string embedded_nul{kEmbeddedNulValue, kEmbeddedNulLength};
    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildTable(fbb, embedded_nul);
    const auto* string_value = table->GetPointer<const String*>(kLeadingStringFieldSlot);
    ASSERT_NE(string_value, nullptr);

    EXPECT_EQ(string_value->str(), embedded_nul);
    EXPECT_EQ(string_value->string_view(), ::flatbuffers::string_view(embedded_nul));
    // c_str() hands out a raw pointer, so a C string function reading it stops at the interior NUL.
    EXPECT_STREQ(string_value->c_str(), "embedded");
}

// StringComparisonTest
// operator<.

TEST(StringComparisonTest, LessThanOrdersStringsLexicographically)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "operator< reports true only for the smaller of two strings that differ in their first "
                   "distinguishing byte");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildTable(fbb);
    const auto* leading_string_value = table->GetPointer<const String*>(kLeadingStringFieldSlot);
    const auto* next_string_value = table->GetPointer<const String*>(kNextStringFieldSlot);
    ASSERT_NE(leading_string_value, nullptr);
    ASSERT_NE(next_string_value, nullptr);

    EXPECT_TRUE(*leading_string_value < *next_string_value);
    EXPECT_FALSE(*next_string_value < *leading_string_value);
}

TEST(StringComparisonTest, LessThanBreaksTiesOnLength)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "For two strings equal over their common bytes, operator< orders the shorter one first, and reports "
                   "false for two strings of equal content");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildTable(fbb, kShortPrefixValue, kLeadingStringValue);
    const auto* short_string_value = table->GetPointer<const String*>(kLeadingStringFieldSlot);
    const auto* long_string_value = table->GetPointer<const String*>(kNextStringFieldSlot);
    ASSERT_NE(short_string_value, nullptr);
    ASSERT_NE(long_string_value, nullptr);

    EXPECT_TRUE(*short_string_value < *long_string_value);
    EXPECT_FALSE(*long_string_value < *short_string_value);
    EXPECT_FALSE(*short_string_value < *short_string_value);

    // Two separately serialized strings of equal content: CreateString does not deduplicate, so these are
    // distinct String objects that only compare equal by content.
    FlatBufferBuilder64 equal_content_fbb{kInitialBufferCapacity};
    const auto* equal_content_table = BuildTable(equal_content_fbb, kLeadingStringValue, kLeadingStringValue);
    const auto* first_string_value = equal_content_table->GetPointer<const String*>(kLeadingStringFieldSlot);
    const auto* second_string_value = equal_content_table->GetPointer<const String*>(kNextStringFieldSlot);
    ASSERT_NE(first_string_value, nullptr);
    ASSERT_NE(second_string_value, nullptr);
    ASSERT_NE(first_string_value, second_string_value);

    EXPECT_FALSE(*first_string_value < *second_string_value);
    EXPECT_FALSE(*second_string_value < *first_string_value);
}

// StringFreeFunctionTest
// GetString / GetCstring / GetStringView.

TEST(StringFreeFunctionTest, ConvenienceGettersReturnTheStoredText)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description", "GetString, GetCstring and GetStringView return the text of a non-null String");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    FlatBufferBuilder64 fbb{kInitialBufferCapacity};
    const auto* table = BuildTable(fbb);
    const auto* string_value = table->GetPointer<const String*>(kLeadingStringFieldSlot);
    ASSERT_NE(string_value, nullptr);

    EXPECT_EQ(GetString(string_value), std::string{kLeadingStringValue});
    EXPECT_STREQ(GetCstring(string_value), kLeadingStringValue);
    EXPECT_EQ(GetStringView(string_value), ::flatbuffers::string_view{kLeadingStringValue});
}

TEST(StringFreeFunctionTest, ConvenienceGettersReturnEmptyForANullString)
{
    RecordProperty("PartiallyVerifies", "comp_req__flatbuffers__access");
    RecordProperty("Description",
                   "GetString, GetCstring and GetStringView return an empty result for a null String pointer instead "
                   "of dereferencing it");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    EXPECT_EQ(GetString(nullptr), std::string{});
    EXPECT_STREQ(GetCstring(nullptr), "");
    EXPECT_TRUE(GetStringView(nullptr).empty());
}

}  // namespace score::flatbuffers::test
