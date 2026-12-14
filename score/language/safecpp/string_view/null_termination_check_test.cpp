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
#include "score/language/safecpp/string_view/null_termination_check.h"
#include "score/language/safecpp/string_view/null_termination_violation_policies.h"

#include "score/language/safecpp/string_view/details/zspan.h"
#include "score/language/safecpp/string_view/zstring_view.h"

#include <score/span.hpp>
#include <score/string.hpp>
#include <score/string_view.hpp>
#include <score/utility.hpp>

#include <gtest/gtest.h>

#include <csignal>
#include <cstddef>
#include <cstdint>
#if defined(__has_include) && __has_include(<memory_resource>)
#include <memory_resource>
#endif
#if defined(__has_include) && __has_include(<span>)
#include <span>
#endif
#include <stdexcept>
#include <string>
#include <string_view>

namespace score
{
namespace
{

using safecpp::literals::operator""_zsv;

TEST(IsNullTerminatedViewType, CheckTypes)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    RecordProperty("Description",
                   "Check that supported strings and views are distinguished from non-null-terminated string views.");

    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<std::string>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const std::string>());

#if defined(__cpp_lib_polymorphic_allocator)
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<std::pmr::string>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const std::pmr::string>());
#endif

    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<score::cpp::pmr::string>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const score::cpp::pmr::string>());

    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<safecpp::zstring_view>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const safecpp::zstring_view>());

    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<safecpp::details::zspan<char>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<safecpp::details::zspan<unsigned char>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<safecpp::details::zspan<std::uint8_t>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<safecpp::details::zspan<std::byte>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<safecpp::details::zspan<const char>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<safecpp::details::zspan<const unsigned char>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<safecpp::details::zspan<const std::uint8_t>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<safecpp::details::zspan<const std::byte>>());

    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const safecpp::details::zspan<char>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const safecpp::details::zspan<unsigned char>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const safecpp::details::zspan<std::uint8_t>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const safecpp::details::zspan<std::byte>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const safecpp::details::zspan<const char>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const safecpp::details::zspan<const unsigned char>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const safecpp::details::zspan<const std::uint8_t>>());
    EXPECT_TRUE(safecpp::IsNullTerminatedViewType<const safecpp::details::zspan<const std::byte>>());

    EXPECT_FALSE(safecpp::IsNullTerminatedViewType<std::string_view>());
    EXPECT_FALSE(safecpp::IsNullTerminatedViewType<const std::string_view>());

    EXPECT_FALSE(safecpp::IsNullTerminatedViewType<score::cpp::string_view>());
    EXPECT_FALSE(safecpp::IsNullTerminatedViewType<const score::cpp::string_view>());
}

TEST(NullTerminationCheck, ForDefaultStdString)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    RecordProperty("Description", "Check that an empty standard string exposes its null-terminated underlying buffer.");

    std::string str{};
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(str), str.data());

    EXPECT_NE(nullptr, safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(std::string{}));
}

TEST(NullTerminationCheck, ForEmptyStdString)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    RecordProperty("Description", "Check that an empty standard string exposes its null-terminated underlying buffer.");

    std::string str{""};
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(str), str.data());

    EXPECT_NE(nullptr, safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(std::string{""}));
}

TEST(NullTerminationCheck, ForNonEmptyStdString)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    RecordProperty("Description", "Check that a non-empty standard string exposes its underlying buffer.");

    std::string str{"hello"};
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(str), str.data());

    const std::string const_str{"hello"};
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(const_str), const_str.data());
}

TEST(NullTerminationCheck, ForEmptyZStringView)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    RecordProperty("Description",
                   "Check that an empty zstring_view without a buffer violates the null-termination check.");

    EXPECT_EXIT(score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(safecpp::zstring_view{}),
                ::testing::KilledBySignal{SIGABRT},
                "");
}

TEST(NullTerminationCheck, ForNonEmptyZStringView)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    RecordProperty("Description", "Check that a non-empty zstring_view exposes its underlying buffer.");

    auto view = "hello"_zsv;
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(view), view.data());
}

TEST(NullTerminationCheck, ForEmptyZSpan)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    RecordProperty("Description", "Check that empty zspans without a buffer violate the null-termination check.");

    EXPECT_EXIT(score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(safecpp::details::zspan<char>{}),
                ::testing::KilledBySignal{SIGABRT},
                "");

    EXPECT_EXIT(
        score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(safecpp::details::zspan<const char>{}),
        ::testing::KilledBySignal{SIGABRT},
        "");
}

TEST(NullTerminationCheck, ForNonEmptyZSpan)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    RecordProperty("Description", "Check that mutable and const zspans expose their underlying buffer.");

    char buffer[] = "hello";
    safecpp::details::zspan<char> span{buffer, sizeof(buffer)};
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(span), span.data());

    safecpp::details::zspan<const char> span_const = span;
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(span_const), span_const.data());

    const safecpp::details::zspan<char> const_span = span;
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(const_span), const_span.data());

    const safecpp::details::zspan<const char> const_span_const = span;
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(span_const), const_span_const.data());
}

TEST(NullTerminationCheck, ViolationPolicies)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    RecordProperty("Description",
                   "Check that invalid, empty, and null views follow the selected null-termination violation policy.");

    auto perform_test = [](auto violating_view) {
        // When used in conjunction with `abort` policy, immediate termination is expected
        EXPECT_EXIT(score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(
                        violating_view, safecpp::null_termination_violation_policies::abort{}),
                    ::testing::KilledBySignal{SIGABRT},
                    "");

        // When used in conjunction with `set_empty` policy, nullptr is expected as result
        EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(
                      violating_view, safecpp::null_termination_violation_policies::set_empty{}),
                  nullptr);

        // When used in conjunction with `throw_exception` policy, the specified exception type must get thrown
        EXPECT_THROW(
            score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(
                violating_view, safecpp::null_termination_violation_policies::throw_exception<std::invalid_argument>{}),
            std::invalid_argument);

        // When used in conjunction with `throw_exception` policy, the specified exception type must get thrown
        EXPECT_THROW(
            score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(
                violating_view, safecpp::null_termination_violation_policies::throw_exception<std::out_of_range>{}),
            std::out_of_range);
    };

    auto test_with = [&perform_test](auto view_type_instance) {
        char buffer[] = {'h', 'e', 'l', 'l', 'o'};  // not null-terminated

        decltype(view_type_instance) violating_view{buffer, sizeof(buffer)};
        ASSERT_NE(nullptr, violating_view.data());
        ASSERT_FALSE(violating_view.empty());
        perform_test(violating_view);

        decltype(view_type_instance) empty_view{buffer, 0U};
        ASSERT_NE(nullptr, empty_view.data());
        ASSERT_TRUE(empty_view.empty());
        perform_test(empty_view);

        decltype(view_type_instance) null_view{};
        ASSERT_EQ(nullptr, null_view.data());
        perform_test(null_view);
    };

    test_with(score::cpp::span<char>{});
    test_with(score::cpp::span<const char>{});
    test_with(std::add_const_t<score::cpp::span<char>>{});
    test_with(std::add_const_t<score::cpp::span<const char>>{});

#if defined(__cpp_lib_span)
    test_with(std::span<char>{});
    test_with(std::span<const char>{});
    test_with(std::add_const_t<std::span<char>>{});
    test_with(std::add_const_t<std::span<const char>>{});
#endif
}

///
/// @brief typed tests for various span types
///
template <typename ViewType>
class NullTerminationCheckTest : public ::testing::Test
{
  protected:
    void SetUp() override {}
    void TearDown() override {}
};

using ViewTypes = ::testing::Types<score::cpp::span<char>,
                                   score::cpp::span<const char>,
                                   score::cpp::span<unsigned char>,
                                   score::cpp::span<std::int8_t>,
                                   score::cpp::span<std::uint8_t>,
                                   score::cpp::span<const std::int8_t>,
                                   score::cpp::span<const std::uint8_t>,
                                   score::cpp::span<const unsigned char>
#if defined(__cpp_lib_span)
                                   ,
                                   std::span<char>,
                                   std::span<const char>,
                                   std::span<unsigned char>,
                                   std::span<std::int8_t>,
                                   std::span<std::uint8_t>,
                                   std::span<const std::int8_t>,
                                   std::span<const std::uint8_t>,
                                   std::span<const unsigned char>
#endif
                                   >;

TYPED_TEST_SUITE(NullTerminationCheckTest, ViewTypes, /* unused */);

TYPED_TEST(NullTerminationCheckTest, NoUnderlyingBuffer)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    this->RecordProperty("Description",
                         "Check that a view with no underlying buffer violates the null-termination check.");

    TypeParam view{};
    EXPECT_EXIT(score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(view),
                ::testing::KilledBySignal{SIGABRT},
                "");
}

TYPED_TEST(NullTerminationCheckTest, NullptrUnderlyingBuffer)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    this->RecordProperty("Description", "Check that a view with a null buffer violates the null-termination check.");

    TypeParam view{nullptr, 3U};
    EXPECT_EXIT(score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(view),
                ::testing::KilledBySignal{SIGABRT},
                "");
}

TYPED_TEST(NullTerminationCheckTest, WithUnderlyingBufferButZeroSizedView)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    this->RecordProperty("Description",
                         "Check that a zero-sized view over a non-null buffer violates the null-termination check.");

    typename TypeParam::value_type buffer[] = {'x'};
    TypeParam view{buffer, 0U};
    EXPECT_EXIT(score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(view),
                ::testing::KilledBySignal{SIGABRT},
                "");
}

TYPED_TEST(NullTerminationCheckTest, NullTerminatedEmtpyUnderlyingCharBufferButZeroSizedView)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    this->RecordProperty(
        "Description",
        "Check that a zero-sized view of a null byte is rejected when it cannot supply a valid character sequence.");

    typename TypeParam::value_type buffer[] = {'\0'};
    TypeParam view{buffer, 0U};
    EXPECT_EXIT(score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(view),
                ::testing::KilledBySignal{SIGABRT},
                "");
}

TYPED_TEST(NullTerminationCheckTest, NullTerminatedEmtpyUnderlyingCharBuffer)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    this->RecordProperty("Description", "Check that a view over a null byte exposes its underlying buffer.");

    typename TypeParam::value_type buffer[] = {'\0'};
    TypeParam view{buffer, 1U};
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(view), view.data());
}

TYPED_TEST(NullTerminationCheckTest, NullTerminatedUnderlyingCharBuffer)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "requirements-analysis");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    this->RecordProperty("Description",
                         "Check that a view over a character sequence ending in null exposes its buffer.");

    typename TypeParam::value_type buffer[] = "hello";
    TypeParam view{buffer};
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(view), view.data());
}

TYPED_TEST(NullTerminationCheckTest, NullTerminatedUnderlyingBufferButStringViewSmallerThanBuffer)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "requirements-analysis");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    this->RecordProperty(
        "Description", "Check that a view exposes its buffer when the terminating null lies beyond its visible range.");

    typename TypeParam::value_type buffer[] = "hello world";
    TypeParam view{buffer, 5U};
    EXPECT_EXIT(score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(view),
                ::testing::KilledBySignal{SIGABRT},
                "");
}

TYPED_TEST(NullTerminationCheckTest, NullTerminationEmbeddedInUnderlyingBufferAtLastViewElement)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    this->RecordProperty("Description",
                         "Check that a null character at the view boundary satisfies the null-termination check.");

    typename TypeParam::value_type buffer[] = "hello\0world";
    TypeParam view{buffer, 6U};
    EXPECT_EQ(safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(view), view.data());
}

TYPED_TEST(NullTerminationCheckTest, NullTerminationEmbeddedInUnderlyingBufferButNotAtLastViewElement)
{
    this->RecordProperty("TestType", "requirements-based");
    this->RecordProperty("DerivationTechnique", "boundary-values");
    this->RecordProperty("PartiallyVerifies", "comp_req__safecpp__nullstring");
    this->RecordProperty(
        "Description",
        "Check that a null character before the view boundary does not satisfy the null-termination check.");

    typename TypeParam::value_type buffer[] = "hello\0world";
    TypeParam view{buffer, 7U};
    EXPECT_EXIT(score::cpp::ignore = safecpp::GetPtrToNullTerminatedUnderlyingBufferOf(view),
                ::testing::KilledBySignal{SIGABRT},
                "");
}

}  // namespace
}  // namespace score
