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
#include "score/os/sched_impl.h"

#include <gtest/gtest.h>
#include <climits>

namespace score
{
namespace os
{

namespace
{

constexpr pid_t kInvalidPid{INT_MAX};
constexpr std::int32_t kPolicy{SCHED_FIFO};
constexpr std::int32_t kInvalidPolicy{INT_MAX};
constexpr pid_t kCurrentPid{0};

struct SchedImplTest : ::testing::Test
{
    score::os::SchedImpl sched_;
};

TEST_F(SchedImplTest, sched_setparam_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that sched_setparam updates the scheduling priority observable via POSIX sched_getparam.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    struct sched_param set_params;
    set_params.sched_priority = 2;
    ASSERT_TRUE(sched_.sched_setparam(kCurrentPid, &set_params).has_value());

    struct sched_param get_params;
    ASSERT_EQ(::sched_getparam(kCurrentPid, &get_params), 0);
    EXPECT_EQ(get_params.sched_priority, set_params.sched_priority);
}

TEST_F(SchedImplTest, sched_getparam_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that sched_getparam retrieves the scheduling priority set via POSIX sched_setparam.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    struct sched_param set_params;
    set_params.sched_priority = 2;
    ASSERT_EQ(::sched_setparam(kCurrentPid, &set_params), 0);

    struct sched_param get_params;
    ASSERT_TRUE(sched_.sched_getparam(kCurrentPid, &get_params).has_value());
    EXPECT_EQ(get_params.sched_priority, set_params.sched_priority);
}

TEST_F(SchedImplTest, sched_getparam_fails)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that sched_getparam returns an error for an invalid PID and null parameter pointer.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ASSERT_FALSE(sched_.sched_getparam(kInvalidPid, nullptr).has_value());
}

TEST_F(SchedImplTest, sched_setscheduler_failure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that sched_setscheduler returns an error for an invalid PID.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    struct sched_param param;
    param.sched_priority = 50;

    EXPECT_FALSE(sched_.sched_setscheduler(kInvalidPid, kPolicy, &param).has_value());
}

TEST_F(SchedImplTest, sched_setscheduler_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that sched_setscheduler sets the scheduling policy observable via POSIX sched_getscheduler.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    struct sched_param params;
    params.sched_priority = 4;
    ASSERT_TRUE(sched_.sched_setscheduler(kCurrentPid, kPolicy, &params).has_value());

    const auto sched_policy = ::sched_getscheduler(kCurrentPid);
    ASSERT_NE(sched_policy, -1);
    EXPECT_EQ(sched_policy, kPolicy);
}

TEST_F(SchedImplTest, sched_getscheduler_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that sched_getscheduler retrieves the scheduling policy set via POSIX sched_setscheduler.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    struct sched_param params;
    params.sched_priority = 4;
    ASSERT_EQ(::sched_setscheduler(kCurrentPid, kPolicy, &params), 0);

    const auto sched_policy = sched_.sched_getscheduler(kCurrentPid);
    ASSERT_TRUE(sched_policy.has_value());
    EXPECT_EQ(sched_policy.value(), kPolicy);
}

TEST_F(SchedImplTest, sched_getscheduler_fails)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that sched_getscheduler returns an error for an invalid PID.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ASSERT_FALSE(sched_.sched_getscheduler(kInvalidPid).has_value());
}

TEST_F(SchedImplTest, sched_setparam_fails)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that sched_setparam returns an error for an invalid PID and null parameter pointer.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ASSERT_FALSE(sched_.sched_setparam(kInvalidPid, nullptr).has_value());
}

TEST_F(SchedImplTest, sched_yield_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that sched_yield delegates to the OS scheduler and succeeds.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ASSERT_TRUE(sched_.sched_yield().has_value());
}

TEST_F(SchedImplTest, sched_rr_get_interval_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that sched_rr_get_interval succeeds and populates a positive round-robin time quantum.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    struct timespec ts;
    const auto result = sched_.sched_rr_get_interval(kCurrentPid, &ts);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 0);
    EXPECT_GT(ts.tv_nsec, 0);
}

TEST_F(SchedImplTest, sched_rr_get_interval_fails)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that sched_rr_get_interval returns an error for an invalid PID and null timespec pointer.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ASSERT_FALSE(sched_.sched_rr_get_interval(kInvalidPid, nullptr).has_value());
}

TEST_F(SchedImplTest, sched_get_priority_max_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that sched_get_priority_max returns the same maximum priority as POSIX.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto prio_max = sched_.sched_get_priority_max(kPolicy);
    ASSERT_TRUE(prio_max.has_value());
    EXPECT_LT(prio_max.value(), std::numeric_limits<std::int32_t>::max());

    const auto sched_max_prio = ::sched_get_priority_max(kPolicy);
    ASSERT_NE(sched_max_prio, -1);
    ASSERT_EQ(prio_max.value(), sched_max_prio);
}

TEST_F(SchedImplTest, sched_get_priority_min_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that sched_get_priority_min returns the same minimum priority as POSIX.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto prio_min = sched_.sched_get_priority_min(kPolicy);
    ASSERT_TRUE(prio_min.has_value());
    EXPECT_GE(prio_min.value(), 0);

    const auto sched_min_prio = ::sched_get_priority_min(kPolicy);
    ASSERT_NE(sched_min_prio, -1);
    EXPECT_EQ(prio_min.value(), sched_min_prio);
}

TEST_F(SchedImplTest, sched_get_priority_min_fails)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that sched_get_priority_min returns an error for an invalid policy.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ASSERT_FALSE(sched_.sched_get_priority_min(kInvalidPolicy).has_value());
}

TEST_F(SchedImplTest, sched_get_priority_max_fails)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that sched_get_priority_max returns an error for an invalid policy.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ASSERT_FALSE(sched_.sched_get_priority_max(kInvalidPolicy).has_value());
}

TEST(SchedTest, CanGetInstance)
{
    EXPECT_NO_FATAL_FAILURE(Sched::instance());
}

#if defined(__QNX__)
TEST_F(SchedImplTest, sched_get_priority_adjust_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that sched_get_priority_adjust adjusts the scheduling priority by the given offset.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr std::int32_t priority = 3;
    constexpr std::int32_t adjust = 4;

    const auto result = sched_.sched_get_priority_adjust(priority, kPolicy, adjust);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 7);
}

#endif
}  // namespace
}  // namespace os
}  // namespace score
