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
#include "score/os/grp.h"

#include <gtest/gtest.h>

namespace score
{
namespace os
{
namespace
{

TEST(GetGrNam, ReturnsCorrectBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that getgrnam returns the group ID and name for the root group.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto group_name{"root"};
    const auto result = Grp::instance().getgrnam(group_name);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value().gid, GroupId{0});
    EXPECT_STREQ(result.value().name, group_name);
}

TEST(GetGrNam, SecondCallDoesNotOverwriteBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that a second getgrnam call returns independent results without overwriting the first.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto group_name_root{"root"};
    const auto result_root = Grp::instance().getgrnam(group_name_root);

    // Our QNX does not have any groups matching with default linux groups. Hence we need to pick a different one for
    // this test.
#if defined(__linux__)
    const auto group_name_2{"daemon"};
    const auto group_number_2{1};
#elif defined(__QNX__)
    const auto group_name_2{"autosar"};
    const auto group_number_2{1054};
#else
#error "Unsupported OS"
#endif
    const auto result_daemon = Grp::instance().getgrnam(group_name_2);

    ASSERT_TRUE(result_root.has_value());
    EXPECT_EQ(result_root.value().gid, GroupId{0});
    EXPECT_STREQ(result_root.value().name, group_name_root);

    ASSERT_TRUE(result_daemon.has_value());
    EXPECT_EQ(result_daemon.value().gid, GroupId{group_number_2});
    EXPECT_STREQ(result_daemon.value().name, group_name_2);
}

TEST(GetGrNam, ReturnsErrorWhenGroupUnknown)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that getgrnam returns ENOENT for an unknown group name.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto group_name{"invalid"};
    const auto result = Grp::instance().getgrnam(group_name);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::createFromErrno(ENOENT));
}

TEST(GetGrNam, ReturnsErrorWhenGroupNameSizeBiggerThanSupported)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that getgrnam returns ENOMEM when the group name exceeds the supported length.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const auto group_name{"VeryVeryVeryVeryGroup"};
    const auto result = Grp::instance().getgrnam(group_name);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::createFromErrno(ENOMEM));
}

}  // namespace
}  // namespace os
}  // namespace score
