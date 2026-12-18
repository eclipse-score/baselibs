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
#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "score/os/mocklib/mock_android_log.h"

#include <android/log.h>

namespace score
{
namespace os
{
namespace
{

using ::testing::Return;
using ::testing::StrEq;

TEST(AndroidLogMockTest, WriteForwardsArgumentsAndReturnsConfiguredValue)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that the Android log mock records the write call and returns its configured value.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    MockAndroidLog mock;
    EXPECT_CALL(mock, write(ANDROID_LOG_INFO, StrEq("score_test"), StrEq("hello"))).WillOnce(Return(5));

    EXPECT_EQ(mock.write(ANDROID_LOG_INFO, "score_test", "hello"), 5);
}

}  // namespace
}  // namespace os
}  // namespace score
