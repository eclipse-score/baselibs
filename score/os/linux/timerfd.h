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
#ifndef SCORE_LIB_OS_LINUX_TIMERFD_H
#define SCORE_LIB_OS_LINUX_TIMERFD_H

#include <sys/timerfd.h>
#include <cstdint>

namespace score::os
{

// timerfd
std::int32_t timerfd_create(const std::int32_t clock_id, const std::int32_t flags);
std::int32_t timerfd_gettime(const std::int32_t fd, struct itimerspec* curr_value);
std::int32_t timerfd_settime(const std::int32_t fd,
                             const std::int32_t flags,
                             const struct itimerspec* new_value,
                             struct itimerspec* old_value);

}  // namespace score::os

#endif  // SCORE_LIB_OS_LINUX_TIMERFD_H
