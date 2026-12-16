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
#ifndef SCORE_LIB_OS_TIME_IMPL_H
#define SCORE_LIB_OS_TIME_IMPL_H

#include "score/os/time.h"

namespace score::os
{

class TimeImpl final : public Time
{
  public:
    constexpr TimeImpl() = default;
    score::cpp::expected<std::int32_t, Error> clock_settime(const clockid_t clkid,
                                                            const struct timespec* const tp) const noexcept override;

    score::cpp::expected<std::int32_t, Error> clock_gettime(const clockid_t clkid,
                                                            struct timespec* const tp) const noexcept override;

    score::cpp::expected<std::int32_t, Error> clock_getres(const clockid_t clkid,
                                                           struct timespec* const res) const noexcept override;

    struct tm* localtime_r(const time_t* timer, struct tm* tm_local_time) const noexcept override;

    score::cpp::expected<std::int32_t, Error> timer_create(const clockid_t clock_id,
                                                           sigevent* const evp,
                                                           timer_t* const timerid) const noexcept override;

    score::cpp::expected<std::int32_t, Error> timer_delete(const timer_t timerid) const noexcept override;

    score::cpp::expected<std::int32_t, Error> timer_settime(const timer_t timerid,
                                                            const int32_t flags,
                                                            const itimerspec* const value,
                                                            itimerspec* const ovalue) const noexcept override;

    score::cpp::expected<std::int32_t, Error> clock_getcpuclockid(const pid_t pid,
                                                                  clockid_t& clock_id) const noexcept override;

    [[nodiscard]] score::cpp::expected<std::int32_t, Error> clock_nanosleep(
        const clockid_t clock_id,
        const std::int32_t flags,
        const struct timespec* const request,
        struct timespec* const remain) const noexcept override;
};

}  // namespace score::os

#endif  // SCORE_LIB_OS_TIME_IMPL_H
