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
#include <future>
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
// Linux adds the timer slack of the thread, 50 us by default, to the expiry, so the remainder can exceed the request.
// 10 ms also leaves room for the usual 1 ms timer tick on QNX 8.0.
constexpr std::int64_t kRemainderToleranceNanoseconds{10 * kNanosecondsPerMillisecond};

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

std::int64_t NowInNanoseconds()
{
    struct timespec now{};
    EXPECT_EQ(::clock_gettime(CLOCK_MONOTONIC, &now), 0);
    return ToNanoseconds(now);
}

TEST(TimeImplTest, NanosleepRelativeSleepWithoutRemainSleepsForRequestedInterval)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that nanosleep with a valid interval and a nullptr remainder returns 0 after the "
                   "interval.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given a relative interval of 20 ms
    constexpr std::int64_t kSleepNanoseconds{20 * kNanosecondsPerMillisecond};
    const struct timespec request{FromNanoseconds(kSleepNanoseconds)};

    // When sleeping without a remainder
    const std::int64_t start{NowInNanoseconds()};
    const auto result{Time::instance().nanosleep(&request, nullptr)};
    const std::int64_t end{NowInNanoseconds()};

    // Then 0 is returned after at least the interval
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 0);
    EXPECT_GE(end - start, kSleepNanoseconds);
}

TEST(TimeImplTest, NanosleepZeroIntervalReturnsZero)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that nanosleep with an interval of zero returns 0.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    // Given an interval of zero
    const struct timespec request{};
    struct timespec remain{};

    // When sleeping
    const auto result{Time::instance().nanosleep(&request, &remain)};

    // Then 0 is returned
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), 0);
}

TEST(TimeImplTest, NanosleepFailsWithNegativeNanoseconds)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that nanosleep with a negative tv_nsec returns the error for EINVAL.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    // Given a negative tv_nsec
    struct timespec request{};
    request.tv_sec = 0;
    request.tv_nsec = -1;

    // When sleeping
    const auto result{Time::instance().nanosleep(&request, nullptr)};

    // Then the error for EINVAL is returned
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::createFromErrno(EINVAL));
    EXPECT_EQ(result.error(), Error::Code::kInvalidArgument);
    EXPECT_EQ(result.error().GetOsDependentErrorCode(), EINVAL);
}

TEST(TimeImplTest, NanosleepFailsWithNanosecondsOfOneSecond)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that nanosleep with tv_nsec of one second returns the error for EINVAL.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    // Given a tv_nsec of one second
    struct timespec request{};
    request.tv_sec = 0;
    request.tv_nsec = static_cast<decltype(request.tv_nsec)>(kNanosecondsPerSecond);

    // When sleeping
    const auto result{Time::instance().nanosleep(&request, nullptr)};

    // Then the error for EINVAL is returned
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::createFromErrno(EINVAL));
    EXPECT_EQ(result.error(), Error::Code::kInvalidArgument);
    EXPECT_EQ(result.error().GetOsDependentErrorCode(), EINVAL);
}

TEST(TimeImplTest, NanosleepInterruptedBySignalReportsRemainingTime)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that nanosleep interrupted by a signal returns the error for EINTR and the remaining "
                   "interval.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given a thread that sleeps for 10 s and a handler for SIGUSR2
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
    std::promise<void> signalling_stopped;
    std::future<void> signalling_stopped_future{signalling_stopped.get_future()};

    std::thread sleeper{[&request, &remain, &result, &unblock_result, &sleep_returned, &signalling_stopped_future]() {
        // The thread inherits the signal mask of the test runner, which may block SIGUSR2.
        sigset_t signals{};
        const bool set_created{(::sigemptyset(&signals) == 0) && (::sigaddset(&signals, SIGUSR2) == 0)};
        unblock_result = set_created ? ::pthread_sigmask(SIG_UNBLOCK, &signals, nullptr) : -1;
        result = Time::instance().nanosleep(&request, &remain);
        sleep_returned.store(true);
        // Stay alive until signalling stops, so pthread_kill() never targets an exited thread.
        signalling_stopped_future.wait();
    }};

    // When the sleeping thread receives SIGUSR2
    // A signal sent before nanosleep() starts does not interrupt it, so keep signalling until it returns.
    // No ASSERT may return between starting and joining the thread, so a failure only ends the loop.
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
    signalling_stopped.set_value();
    sleeper.join();

    // Then the error for EINTR is returned and remain holds the time left
    EXPECT_EQ(unblock_result, 0);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::createFromErrno(EINTR));
    EXPECT_EQ(result.error(), Error::Code::kOperationWasInterruptedBySignal);
    EXPECT_EQ(result.error().GetOsDependentErrorCode(), EINTR);
    EXPECT_GE(remain.tv_nsec, 0);
    EXPECT_LT(remain.tv_nsec, kNanosecondsPerSecond);
    EXPECT_GT(ToNanoseconds(remain), 0);
    EXPECT_LE(ToNanoseconds(remain), kSleepNanoseconds + kRemainderToleranceNanoseconds);
}

}  // namespace
}  // namespace score::os
