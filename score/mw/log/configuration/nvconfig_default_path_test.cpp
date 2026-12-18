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
#include "nvconfigfactory.h"

#include "gtest/gtest.h"

namespace
{

TEST(NvConfigDefaultPathTest, UsesBuildSettingUnlessExplicitPathIsProvided)
{
    const auto default_config = score::mw::log::NvConfigFactory::CreateAndInit();
    ASSERT_TRUE(default_config.has_value());
    const auto* default_descriptor = default_config.value().GetDltMsgDesc("score::logging::PersistentLogFileEvent");
    ASSERT_NE(default_descriptor, nullptr);
    EXPECT_EQ(default_descriptor->GetIdMsgDescriptor(), 301);

    const auto explicit_config = score::mw::log::NvConfigFactory::CreateAndInit(
        "score/mw/log/configuration/test/data/second-test-class-id.json");
    ASSERT_TRUE(explicit_config.has_value());
    const auto* explicit_descriptor = explicit_config.value().GetDltMsgDesc("score::plg::awa::DebugData");
    ASSERT_NE(explicit_descriptor, nullptr);
    EXPECT_EQ(explicit_descriptor->GetIdMsgDescriptor(), 8650816);
}

}  // namespace
