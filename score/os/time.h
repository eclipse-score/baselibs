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
#ifndef SCORE_LIB_OS_TIME_H
#define SCORE_LIB_OS_TIME_H

#include "score/os/ObjectSeam.h"
#include "score/os/errno.h"

#include "score/expected.hpp"

#include <cstdint>
#include <ctime>

namespace score::os
{

class Time : public ObjectSeam<Time>
{
  public:
    /// \brief thread-safe singleton accessor
    /// \return Either concrete OS-dependent instance or respective set mock instance
    static Time& instance() noexcept;
    virtual score::cpp::expected<std::int32_t, Error> clock_settime(const clockid_t clkid,
                                                                    const struct timespec* const tp) const noexcept = 0;

    virtual score::cpp::expected<std::int32_t, Error> clock_gettime(const clockid_t clkid,
                                                                    struct timespec* const tp) const noexcept = 0;

    virtual score::cpp::expected<std::int32_t, Error> clock_getres(const clockid_t clkid,
                                                                   struct timespec* const res) const noexcept = 0;

    virtual struct tm* localtime_r(const time_t* timer, struct tm* tm_local_time) const noexcept = 0;

    /// @brief Creates a timer
    /// @see https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/t/timer_create.html
    virtual score::cpp::expected<std::int32_t, Error> timer_create(const clockid_t clock_id,
                                                                   sigevent* const evp,
                                                                   timer_t* const timerid) const noexcept = 0;

    /// @brief Deletes a timer
    /// @see https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/t/timer_delete.html
    virtual score::cpp::expected<std::int32_t, Error> timer_delete(const timer_t timerid) const noexcept = 0;

    /// @brief Arms a timer with the given expiration time, disarm it, or set its tolerance
    /// @see https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/t/timer_settime.html
    virtual score::cpp::expected<std::int32_t, Error> timer_settime(const timer_t timerid,
                                                                    const int32_t flags,
                                                                    const itimerspec* const value,
                                                                    itimerspec* const ovalue) const noexcept = 0;

    /// @brief Obtains ID of a process CPU-time clock
    /// @see https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/c/clock_getcpuclockid.html
    virtual score::cpp::expected<std::int32_t, Error> clock_getcpuclockid(const pid_t pid,
                                                                          clockid_t& clock_id) const noexcept = 0;

    /// @brief Suspends the calling thread until a relative interval or an absolute time on the given clock elapses.
    /// @details A signal handled by the calling thread interrupts the sleep, and the sleep is not restarted.
    /// @param clock_id Clock against which the sleep is measured, for example CLOCK_MONOTONIC.
    ///                 The supported clocks depend on the operating system.
    /// @param flags 0 for a relative interval, or TIMER_ABSTIME for an absolute time on @p clock_id.
    /// @param request Interval or absolute wake-up time. It must not be nullptr.
    /// @param remain Receives the remaining interval when a relative sleep is interrupted by a signal.
    ///               It may be nullptr, and it is not written for an absolute sleep.
    /// @return 0 on success, or an Error created from the error number that clock_nanosleep() returned.
    ///         clock_nanosleep() returns the error number directly and does not set errno.
    /// @see https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/c/clock_nanosleep.html
    [[nodiscard]] virtual score::cpp::expected<std::int32_t, Error> clock_nanosleep(
        const clockid_t clock_id,
        const std::int32_t flags,
        const struct timespec* const request,
        struct timespec* const remain) const noexcept = 0;

    ~Time() override = default;
    // Below special member functions declared to avoid autosar_cpp14_a12_0_1_violation
    Time(const Time&) = delete;
    Time& operator=(const Time&) = delete;
    Time(Time&& other) = delete;
    Time& operator=(Time&& other) = delete;

  protected:
    Time() = default;
};

}  // namespace score::os

#endif  // SCORE_LIB_OS_TIME_H
