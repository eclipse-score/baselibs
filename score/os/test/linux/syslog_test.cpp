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
#include "score/os/syslog.h"
#include "score/os/syslog_impl.h"

#include <gtest/gtest.h>

#include <syslog.h>

#include <tuple>

namespace
{
// ---------- score/os/syslog_impl.cpp --------
class SyslogImplFixture : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        unit_ = std::make_unique<score::os::SyslogImpl>();
    }

    std::unique_ptr<score::os::Syslog> unit_;
};

TEST_F(SyslogImplFixture, OpenSyslogAndCloseFlow)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that openlog, syslog with formatted and constant messages, and closelog delegate to "
                   "the OS syslog service without fatal failure.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // glibc openlog/syslog/closelog return void; the wrapper cannot surface an error, so the
    // interface guarantee under test is that the real passthroughs execute without throwing.
    EXPECT_NO_FATAL_FAILURE(unit_->openlog("syslog_test", LOG_PID | LOG_NDELAY, LOG_USER));
    EXPECT_NO_FATAL_FAILURE(unit_->syslog(LOG_INFO, "formatted: %s", "hello world"));
    EXPECT_NO_FATAL_FAILURE(unit_->syslog(LOG_DEBUG, "constant string"));
    EXPECT_NO_FATAL_FAILURE(unit_->closelog());
}

TEST_F(SyslogImplFixture, SyslogBeforeOpenlogStillDoesNotCrash)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that calling syslog without a prior openlog followed by closelog delegates to the OS "
                   "service without fatal failure.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // POSIX allows syslog() without a preceding openlog(); it uses default identity.
    EXPECT_NO_FATAL_FAILURE(unit_->syslog(LOG_WARNING, "no prior openlog"));
    EXPECT_NO_FATAL_FAILURE(unit_->closelog());
}

TEST(SyslogTest, PMRDefaultShallReturnImplInstance)
{
    score::cpp::pmr::memory_resource* memory_resource = score::cpp::pmr::get_default_resource();
    const auto instance = score::os::Syslog::Default(memory_resource);
    ASSERT_TRUE(instance != nullptr);
    const auto* implementation = dynamic_cast<score::os::SyslogImpl*>(instance.get());
    ASSERT_NE(implementation, nullptr);
}

}  // namespace
