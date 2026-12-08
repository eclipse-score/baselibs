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
#include "score/os/string_impl.h"

#include <string.h>

#include "gtest/gtest.h"

namespace score
{
namespace os
{
namespace test
{

TEST(StringImplTest, StrMemcpy)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that StringImpl::memcpy copies the specified byte range into destination.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    StringImpl str;
    char str1[] = "mem1";
    char str2[] = "mem2";
    str.memcpy(str1, str2, sizeof(str2));
    EXPECT_STREQ(str1, "mem2");
}

TEST(StringImplTest, StrStderr)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that StringImpl::strerror returns the expected error description string for EINVAL.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    StringImpl str;
    EXPECT_STREQ(str.strerror(EINVAL), "Invalid argument");
}

TEST(StringImplTest, StrMemset)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that StringImpl::memset fills the requested number of bytes with the given character.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    StringImpl str;
    char str1[20] = "Sample";
    str.memset(str1, '1', 6);
    EXPECT_STREQ(str1, "111111");
}

}  // namespace test
}  // namespace os
}  // namespace score
