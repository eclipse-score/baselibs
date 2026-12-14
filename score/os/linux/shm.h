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
#ifndef SCORE_LIB_OS_LINUX_SHM_H
#define SCORE_LIB_OS_LINUX_SHM_H

#include <sys/shm.h>
#include <cstdint>

namespace score::os
{

std::int32_t shmctl(const std::int32_t shmid, const std::int32_t cmd, struct shmid_ds* buf);

}  // namespace score::os

#endif  // SCORE_LIB_OS_LINUX_SHM_H
