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
#include "score/os/qnx/neutrino_impl.h"
#include "score/os/qnx/sigevent_qnx_impl.h"
#include <gtest/gtest.h>
#include <sys/neutrino.h>
#include <iostream>

using namespace score::os::qnx;

class NeutrinoImplFixture : public ::testing::Test
{
  protected:
    NeutrinoImpl neutrino_;
};

TEST_F(NeutrinoImplFixture, ThreadCtlTestReturnsError)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that ThreadCtl returns kInvalidArgument when invoked with an invalid command code.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    std::int32_t cmd = static_cast<std::int32_t>(0xFFFFFFFF);
    std::int32_t data = 10;

    const auto val = Neutrino::instance().ThreadCtl(cmd, &data);
    EXPECT_FALSE(val.has_value());
    EXPECT_EQ(val.error(), score::os::Error::Code::kInvalidArgument);
}

TEST_F(NeutrinoImplFixture, ThreadCtlGetThreadNme)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that ThreadCtl with _NTO_TCTL_NAME succeeds and retrieves the current thread name matching "
                   "pthread_getname_np.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    std::int32_t valid_cmd{_NTO_TCTL_NAME};
    struct _thread_name thread_name{};
    thread_name.new_name_len = -1;
    void* data = &thread_name;
    const auto result = neutrino_.ThreadCtl(valid_cmd, data);

    ASSERT_TRUE(result.has_value());
    EXPECT_GE(result.value(), 0);

    char name_buffer[32U];
    ASSERT_EQ(::pthread_getname_np(0, name_buffer, 32U), EOK);
    EXPECT_STREQ(thread_name.name_buf, name_buffer);
}

TEST_F(NeutrinoImplFixture, InterruptAttachAndDetachTest)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that InterruptAttachEvent, InterruptUnmask, InterruptWait_r, and InterruptDetach delegate "
                   "to the QNX interrupt services with valid parameters.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    std::uint64_t timeout{0U};
    std::int32_t intr{10};
    struct sigevent event;
    event.sigev_notify = SIGEV_SIGNAL;
    event.sigev_signo = SIGUSR1;
    event.sigev_value.sival_ptr = NULL;
    unsigned int new_flags{_NTO_INTR_FLAGS_NO_UNMASK};

    std::int32_t id = neutrino_.InterruptAttachEvent(intr, &event, new_flags);
    EXPECT_NE(id, -1);

#if defined(__QNX__)
#if __QNX__ >= 800
    // first argument is reserved, must be zero as you can see in documentation.
    // https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/i/interruptunmask.html?hl=interruptunmask
    EXPECT_NE(neutrino_.InterruptUnmask(0, id), -1);
#else  // QNX 7.x or earlier
    // first argument is interrupt number as you can see in documentation.
    // https://www.qnx.com/developers/docs/7.1/index.html#com.qnx.doc.neutrino.lib_ref/topic/i/interruptunmask.html
    EXPECT_NE(neutrino_.InterruptUnmask(intr, id), -1);
#endif
#endif

    EXPECT_NE(neutrino_.InterruptWait_r(id, &timeout), EOK);

    std::int32_t ret = neutrino_.InterruptDetach(id);
    EXPECT_NE(ret, -1);
}

TEST_F(NeutrinoImplFixture, ChannelCreateSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that ChannelCreate succeeds when called with a valid channel flag.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto result = neutrino_.ChannelCreate(Neutrino::ChannelFlag::kDisconnect);
    ASSERT_TRUE(result.has_value());
}

TEST_F(NeutrinoImplFixture, ChannelCreateFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that ChannelCreate returns an error when invoked with invalid channel flags.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const auto result =
        neutrino_.ChannelCreate(static_cast<Neutrino::ChannelFlag>(std::numeric_limits<std::uint32_t>::max()));
    ASSERT_FALSE(result.has_value());
    // errno value is OS specific
}

TEST_F(NeutrinoImplFixture, ChannelDestroySuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that ChannelDestroy succeeds when given a valid channel ID created by ChannelCreate.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto channel_id = neutrino_.ChannelCreate(Neutrino::ChannelFlag::kDisconnect);
    ASSERT_TRUE(channel_id.has_value());

    const auto destroy_result = neutrino_.ChannelDestroy(channel_id.value());
    ASSERT_TRUE(destroy_result.has_value());
}

TEST_F(NeutrinoImplFixture, ChannelDestroyFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that ChannelDestroy returns an error when invoked with an invalid channel ID.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const std::int32_t failed_channel_id = 0;
    const auto destroy_result = neutrino_.ChannelDestroy(failed_channel_id);
    ASSERT_FALSE(destroy_result.has_value());
}

TEST_F(NeutrinoImplFixture, ClockAdjustSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that ClockAdjust succeeds for CLOCK_REALTIME and applies the requested clock adjustment.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    clockid_t clockid{CLOCK_REALTIME};
    const auto tick_nsec{500000000};
    _clockadjust new_adjust{1, tick_nsec};
    _clockadjust old_adjust{0, 0};

    const auto result = neutrino_.ClockAdjust(clockid, &new_adjust, &old_adjust);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 0);

    EXPECT_GE((new_adjust.tick_count * new_adjust.tick_nsec_inc) - (old_adjust.tick_count * old_adjust.tick_nsec_inc),
              tick_nsec);
}

TEST_F(NeutrinoImplFixture, ClockAdjust_Failure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that ClockAdjust returns kInvalidArgument when invoked with an invalid clock ID.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    clockid_t invalid_clockid{-1};
    _clockadjust new_adjust{0, 0};

    const auto result = neutrino_.ClockAdjust(invalid_clockid, &new_adjust, nullptr);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), score::os::Error::Code::kInvalidArgument);
}

TEST_F(NeutrinoImplFixture, TimerTimeoutSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that TimerTimeout succeeds for valid clock types, timeout flags, signal events, and "
                   "durations with and without an optional remaining-time output.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    std::unique_ptr<score::os::SigEvent> signal_event1 = std::make_unique<score::os::SigEventQnxImpl>();
    std::chrono::milliseconds min_sleep{2};

    auto* signal_event_qnx_ptr = dynamic_cast<score::os::SigEventQnxImpl*>(signal_event1.get());
    ASSERT_NE(signal_event_qnx_ptr, nullptr);

    // Proceed only if cast succeeded
    signal_event_qnx_ptr->SetUnblock();

    auto result = neutrino_.TimerTimeout(
        Neutrino::ClockType::kRealtime, Neutrino::TimerTimeoutFlag::kSend, std::move(signal_event1), min_sleep);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 0);

    std::optional<std::chrono::nanoseconds> otime = std::chrono::nanoseconds{0};
    std::unique_ptr<score::os::SigEvent> signal_event2 = std::make_unique<score::os::SigEventQnxImpl>();

    signal_event_qnx_ptr = dynamic_cast<score::os::SigEventQnxImpl*>(signal_event2.get());
    ASSERT_NE(signal_event_qnx_ptr, nullptr);

    // Proceed only if cast succeeded
    signal_event_qnx_ptr->SetUnblock();

    result = neutrino_.TimerTimeout(Neutrino::ClockType::kMonotonic,
                                    Neutrino::TimerTimeoutFlag::kNanoSleep,
                                    std::move(signal_event2),
                                    min_sleep,
                                    otime);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 0);
}

TEST_F(NeutrinoImplFixture, TimerTimeoutFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that TimerTimeout returns an error when invoked with a null signal event or an invalid "
                   "clock type.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    std::unique_ptr<score::os::SigEvent> signal_event = nullptr;
    std::chrono::milliseconds ntime{2};

    auto result = neutrino_.TimerTimeout(
        Neutrino::ClockType::kRealtime, Neutrino::TimerTimeoutFlag::kSend, std::move(signal_event), ntime);
    ASSERT_FALSE(result.has_value());

    signal_event = std::make_unique<score::os::SigEventQnxImpl>();
    result = neutrino_.TimerTimeout(
        static_cast<Neutrino::ClockType>(-1), Neutrino::TimerTimeoutFlag::kSend, std::move(signal_event), ntime);
    ASSERT_FALSE(result.has_value());
}

TEST_F(NeutrinoImplFixture, ClockCyclesMonotonicity)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that consecutive calls to ClockCycles return monotonically non-decreasing cycle counts.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto start = neutrino_.ClockCycles();
    const auto end = neutrino_.ClockCycles();
    ASSERT_GE(end, start);
}

TEST_F(NeutrinoImplFixture, ClockCyclesElapsedTime)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that ClockCycles advances strictly after executing a busy-wait loop.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto start = neutrino_.ClockCycles();
    for (volatile int i = 0; i < 1000000; ++i)
        ;
    const auto end = neutrino_.ClockCycles();
    ASSERT_GT(end, start);
}

TEST_F(NeutrinoImplFixture, ClockIdSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that ClockId succeeds and returns a non-negative clock ID for the current process and "
                   "thread.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    pid_t pid = ::getpid();
    int32_t tid = ::gettid();

    const auto clock_id = neutrino_.ClockId(pid, tid);
    ASSERT_TRUE(clock_id.has_value());
    ASSERT_GE(clock_id.value(), 0);
}

TEST_F(NeutrinoImplFixture, ClockIdFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that ClockId returns an error when given an invalid thread ID.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");
    pid_t invalid_pid{0};
    int32_t invalid_tid{-1};

    const auto clock_id = neutrino_.ClockId(invalid_pid, invalid_tid);
    ASSERT_FALSE(clock_id.has_value());
}
