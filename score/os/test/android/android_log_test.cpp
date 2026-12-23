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
#include "gtest/gtest.h"

#include "score/os/android_log.h"

#include <android/log.h>

namespace score
{
namespace os
{
namespace
{

TEST(AndroidLogTest, DefaultCanWriteToLogcat)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that the default AndroidLog wrapper is created and can write to logcat.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    auto android_log = AndroidLog::Default(score::cpp::pmr::get_default_resource());
    EXPECT_NE(android_log, nullptr);
    EXPECT_GE(android_log->write(ANDROID_LOG_INFO, "score_test", "android log wrapper test"), 0);
}

}  // namespace
}  // namespace os
}  // namespace score
