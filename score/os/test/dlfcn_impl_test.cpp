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

#include "score/os/dlfcn_impl.h"

#include <gtest/gtest.h>

#include <cstdint>

namespace score::os
{
namespace
{

using StrlenFn = std::size_t (*)(const char*);

TEST(DlfcnImpl, DlopenSucceedsWithNullFilename)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that dlopen with a null filename returns a valid handle to the global symbol table.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kLazy)};
    ASSERT_TRUE(result.has_value()) << "Failed to dlopen nullptr";
    EXPECT_NE(result.value(), nullptr);
    EXPECT_TRUE(dlfcn.dlclose(result.value()).has_value());
}

TEST(DlfcnImpl, DlopenReturnsErrorForNonexistentLibrary)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that dlopen with a nonexistent library path returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto result{dlfcn.dlopen("/no/such/library_xyz.so", Dlfcn::DlOpenFlag::kNow)};
    EXPECT_FALSE(result.has_value());
}

TEST(DlfcnImpl, DlopenSetsLastDlErrorOnFailure)
{
    RecordProperty("PartiallyVerifies",
                   "comp_req__osal__asil_b_operation_delegation, comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that a failed dlopen returns an error and causes dlerror to report a diagnostic string.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto result{dlfcn.dlopen("/no/such/library_xyz.so", Dlfcn::DlOpenFlag::kNow)};
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(dlfcn.dlerror().has_value());
}

TEST(DlfcnImpl, DlopenClearsDlErrorOnSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that a successful dlopen succeeds and leaves dlerror empty.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kLazy)};
    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(dlfcn.dlerror().has_value());
    EXPECT_TRUE(dlfcn.dlclose(result.value()).has_value());
}

TEST(DlfcnImpl, DlsymResolvesKnownSymbol)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that dlsym resolves a known libc symbol from the global symbol table.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto handle_result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kLazy)};
    ASSERT_TRUE(handle_result.has_value());

    const auto symbol_result{dlfcn.dlsym(handle_result.value(), "strlen")};  // strlen guaranteed by libc
    ASSERT_TRUE(symbol_result.has_value());
    EXPECT_NE(symbol_result.value(), nullptr);
    EXPECT_TRUE(dlfcn.dlclose(handle_result.value()).has_value());
}

TEST(DlfcnImpl, DlsymReturnsErrorForUnknownSymbol)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that dlsym returns an error when looking up an unknown symbol name.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto handle_result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kLazy)};
    ASSERT_TRUE(handle_result.has_value());

    const auto symbol_result{dlfcn.dlsym(handle_result.value(), "no_such_symbol_xyz_42")};
    EXPECT_FALSE(symbol_result.has_value());
    EXPECT_TRUE(dlfcn.dlclose(handle_result.value()).has_value());
}

TEST(DlfcnImpl, DlsymSetsLastDlErrorOnFailure)
{
    RecordProperty("PartiallyVerifies",
                   "comp_req__osal__asil_b_operation_delegation, comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that a failed dlsym returns an error and causes dlerror to report a diagnostic string.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto handle_result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kLazy)};
    ASSERT_TRUE(handle_result.has_value());

    const auto symbol_result{dlfcn.dlsym(handle_result.value(), "no_such_symbol_xyz_42")};
    ASSERT_FALSE(symbol_result.has_value());
    EXPECT_TRUE(dlfcn.dlerror().has_value());
    EXPECT_TRUE(dlfcn.dlclose(handle_result.value()).has_value());
}

TEST(DlfcnImpl, DlsymClearsDlErrorOnSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that a successful dlsym succeeds and leaves dlerror empty.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto handle_result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kLazy)};
    ASSERT_TRUE(handle_result.has_value());

    const auto symbol_result{dlfcn.dlsym(handle_result.value(), "strlen")};  // strlen guaranteed by libc
    ASSERT_TRUE(symbol_result.has_value());
    EXPECT_FALSE(dlfcn.dlerror().has_value());
    EXPECT_TRUE(dlfcn.dlclose(handle_result.value()).has_value());
}

TEST(DlfcnImpl, DlopenWithCombinedFlags)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that dlopen succeeds when given combined kNow and kLocal flags.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kNow | Dlfcn::DlOpenFlag::kLocal)};
    ASSERT_TRUE(result.has_value());
    EXPECT_NE(result.value(), nullptr);
    EXPECT_TRUE(dlfcn.dlclose(result.value()).has_value());
}

TEST(DlfcnImpl, DlopenWithGlobalFlag)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that dlopen succeeds when given combined kNow and kGlobal flags.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kNow | Dlfcn::DlOpenFlag::kGlobal)};
    ASSERT_TRUE(result.has_value());
    EXPECT_NE(result.value(), nullptr);
    EXPECT_TRUE(dlfcn.dlclose(result.value()).has_value());
}

TEST(DlfcnImpl, DlsymAsResolvesKnownFunctionSymbol)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that DlsymAs resolves a known symbol into a callable typed function pointer.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto handle_result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kLazy)};
    ASSERT_TRUE(handle_result.has_value());

    const auto fn_result{dlfcn.DlsymAs<StrlenFn>(handle_result.value(), "strlen")};  // strlen guaranteed by libc
    ASSERT_TRUE(fn_result.has_value());
    EXPECT_NE(fn_result.value(), nullptr);
    EXPECT_EQ(fn_result.value()("hello"), 5U);
    EXPECT_TRUE(dlfcn.dlclose(handle_result.value()).has_value());
}

TEST(DlfcnImpl, DlsymAsReturnsErrorForUnknownSymbol)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that DlsymAs returns an error when looking up an unknown symbol name.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto handle_result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kLazy)};
    ASSERT_TRUE(handle_result.has_value());

    const auto fn_result{dlfcn.DlsymAs<StrlenFn>(handle_result.value(), "no_such_symbol_xyz_42")};
    EXPECT_FALSE(fn_result.has_value());
    EXPECT_TRUE(dlfcn.dlclose(handle_result.value()).has_value());
}

TEST(DlfcnImpl, DlcloseSucceedsWithValidHandle)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that dlclose succeeds when given a valid handle returned by dlopen.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    const auto handle_result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kLazy)};
    ASSERT_TRUE(handle_result.has_value());

    const auto close_result{dlfcn.dlclose(handle_result.value())};
    EXPECT_TRUE(close_result.has_value());
}

TEST(DlfcnImpl, DlcloseClearsDlErrorOnSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that a successful dlclose clears a previously cached dlerror message.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const DlfcnImpl dlfcn{};
    static_cast<void>(dlfcn.dlopen("/no/such/library_xyz.so", Dlfcn::DlOpenFlag::kNow));
    ASSERT_TRUE(dlfcn.dlerror().has_value());

    const auto handle_result{dlfcn.dlopen(nullptr, Dlfcn::DlOpenFlag::kLazy)};
    ASSERT_TRUE(handle_result.has_value());
    const auto close_result{dlfcn.dlclose(handle_result.value())};
    ASSERT_TRUE(close_result.has_value());
    EXPECT_FALSE(dlfcn.dlerror().has_value());
}

}  // namespace
}  // namespace score::os
