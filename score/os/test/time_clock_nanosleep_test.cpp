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
#include "score/os/errno.h"
#include "score/os/time.h"
#include "score/scope_exit/scope_exit.h"

#include <gtest/gtest.h>

#include <pthread.h>
#include <signal.h>
#include <time.h>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <thread>

// sigaction() expects a handler with C language linkage.
extern "C" {
static void NoOpSignalHandler(int /* signal_number */) {}
}

namespace score::os
{
namespace
{

constexpr std::int64_t kNanosecondsPerSecond{1000000000L};
constexpr std::int64_t kNanosecondsPerMillisecond{1000000L};
constexpr std::int32_t kRelativeTimeFlag{0};
// TIMER_ABSTIME is an unsigned value above INT32_MAX on QNX, so it needs an explicit conversion.
constexpr std::int32_t kAbsoluteTimeFlag{static_cast<std::int32_t>(TIMER_ABSTIME)};

std::int64_t ToNanoseconds(const struct timespec& time) noexcept
{
    return (static_cast<std::int64_t>(time.tv_sec) * kNanosecondsPerSecond) + static_cast<std::int64_t>(time.tv_nsec);
}

struct timespec FromNanoseconds(const std::int64_t nanoseconds) noexcept
{
    struct timespec time{};
    time.tv_sec = static_cast<time_t>(nanoseconds / kNanosecondsPerSecond);
    time.tv_nsec = static_cast<decltype(time.tv_nsec)>(nanoseconds % kNanosecondsPerSecond);
    return time;
}

std::int64_t NowInNanoseconds(const clockid_t clock_id)
{
    struct timespec now{};
    EXPECT_EQ(::clock_gettime(clock_id, &now), 0);
    return ToNanoseconds(now);
}

TEST(TimeImplTest, ClockNanosleepRelativeSleepsForRequestedInterval)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that clock_nanosleep with a relative CLOCK_MONOTONIC interval returns 0 after the interval.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr std::int64_t kSleepNanoseconds{20 * kNanosecondsPerMillisecond};
    const struct timespec request{FromNanoseconds(kSleepNanoseconds)};

    const std::int64_t start{NowInNanoseconds(CLOCK_MONOTONIC)};
    const auto result{Time::instance().clock_nanosleep(CLOCK_MONOTONIC, kRelativeTimeFlag, &request, nullptr)};
    const std::int64_t end{NowInNanoseconds(CLOCK_MONOTONIC)};

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 0);
    EXPECT_GE(end - start, kSleepNanoseconds);
}

TEST(TimeImplTest, ClockNanosleepAbsoluteSleepsUntilRequestedTime)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that clock_nanosleep with TIMER_ABSTIME returns 0 once CLOCK_MONOTONIC reaches the given "
                   "time and leaves remain unchanged.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const std::int64_t wake_up_time{NowInNanoseconds(CLOCK_MONOTONIC) + (20 * kNanosecondsPerMillisecond)};
    const struct timespec request{FromNanoseconds(wake_up_time)};
    constexpr std::int64_t kRemainSentinel{(7 * kNanosecondsPerSecond) + 123};
    struct timespec remain{FromNanoseconds(kRemainSentinel)};

    const auto result{Time::instance().clock_nanosleep(CLOCK_MONOTONIC, kAbsoluteTimeFlag, &request, &remain)};
    const std::int64_t end{NowInNanoseconds(CLOCK_MONOTONIC)};

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 0);
    EXPECT_GE(end, wake_up_time);
    EXPECT_EQ(ToNanoseconds(remain), kRemainSentinel);
}

TEST(TimeImplTest, ClockNanosleepAbsoluteTimeInThePastReturnsImmediately)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty(
        "Description",
        "Check that clock_nanosleep with TIMER_ABSTIME and a time already passed returns 0 without sleeping.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    // Time zero on CLOCK_MONOTONIC has always passed once the system is running.
    const struct timespec request{};

    const std::int64_t start{NowInNanoseconds(CLOCK_MONOTONIC)};
    const auto result{Time::instance().clock_nanosleep(CLOCK_MONOTONIC, kAbsoluteTimeFlag, &request, nullptr)};
    const std::int64_t end{NowInNanoseconds(CLOCK_MONOTONIC)};

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 0);
    EXPECT_LT(end - start, kNanosecondsPerSecond);
}

TEST(TimeImplTest, ClockNanosleepFailsWithInvalidNanoseconds)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that clock_nanosleep with tv_nsec of one second returns the EINVAL error number it reports.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    struct timespec request{};
    request.tv_sec = 0;
    request.tv_nsec = static_cast<decltype(request.tv_nsec)>(kNanosecondsPerSecond);

    const Time& time{Time::instance()};
    // clock_nanosleep() does not set errno, so a stale errno must not end up in the result.
    seterrno(0);
    const auto result{time.clock_nanosleep(CLOCK_MONOTONIC, kRelativeTimeFlag, &request, nullptr)};

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::Code::kInvalidArgument);
    EXPECT_EQ(result.error().GetOsDependentErrorCode(), EINVAL);
}

TEST(TimeImplTest, ClockNanosleepInterruptedBySignalReportsRemainingTime)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that clock_nanosleep interrupted by a signal returns EINTR and the remaining relative time.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // SIG_IGN would not interrupt the sleep, so install a handler that does nothing.
    struct sigaction no_op_action{};
    no_op_action.sa_handler = &NoOpSignalHandler;
    ASSERT_EQ(::sigemptyset(&no_op_action.sa_mask), 0);
    no_op_action.sa_flags = 0;
    struct sigaction previous_action{};
    ASSERT_EQ(::sigaction(SIGUSR2, &no_op_action, &previous_action), 0);
    const score::utils::ScopeExit<> restore_previous_action{[&previous_action]() {
        EXPECT_EQ(::sigaction(SIGUSR2, &previous_action, nullptr), 0);
    }};

    constexpr std::int64_t kSleepNanoseconds{10 * kNanosecondsPerSecond};
    const struct timespec request{FromNanoseconds(kSleepNanoseconds)};
    struct timespec remain{};
    score::cpp::expected<std::int32_t, Error> result{0};
    std::int32_t unblock_result{-1};
    std::atomic<bool> sleep_returned{false};
    std::atomic<bool> signalling_stopped{false};

    std::thread sleeper{[&request, &remain, &result, &unblock_result, &sleep_returned, &signalling_stopped]() {
        // The thread inherits the signal mask of the test runner, which may block SIGUSR2.
        sigset_t signals{};
        const bool set_created{(::sigemptyset(&signals) == 0) && (::sigaddset(&signals, SIGUSR2) == 0)};
        unblock_result = set_created ? ::pthread_sigmask(SIG_UNBLOCK, &signals, nullptr) : -1;
        result = Time::instance().clock_nanosleep(CLOCK_MONOTONIC, kRelativeTimeFlag, &request, &remain);
        sleep_returned.store(true);
        // Stay alive until the main thread stops sending signals, so pthread_kill() never targets an exited thread.
        while (!signalling_stopped.load())
        {
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
    }};

    // A signal that arrives before the thread enters clock_nanosleep() is handled without interrupting it, so keep
    // signalling until the call returns.
    while (!sleep_returned.load())
    {
        const std::int32_t kill_result{::pthread_kill(sleeper.native_handle(), SIGUSR2)};
        EXPECT_EQ(kill_result, 0);
        if (kill_result != 0)
        {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    signalling_stopped.store(true);
    sleeper.join();

    EXPECT_EQ(unblock_result, 0);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::Code::kOperationWasInterruptedBySignal);
    EXPECT_EQ(result.error().GetOsDependentErrorCode(), EINTR);
    EXPECT_GE(remain.tv_nsec, 0);
    EXPECT_LT(remain.tv_nsec, kNanosecondsPerSecond);
    EXPECT_GT(ToNanoseconds(remain), 0);
    EXPECT_LE(ToNanoseconds(remain), kSleepNanoseconds);
}

}  // namespace
}  // namespace score::os
