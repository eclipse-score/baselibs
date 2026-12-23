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
#ifndef SCORE_LIB_OS_NETDB_ERROR_H
#define SCORE_LIB_OS_NETDB_ERROR_H

#include "score/os/errno.h"

#include <cstdint>

namespace score::os
{

/// \brief Creates an Error from a non-zero result of a netdb function such as getnameinfo.
/// \detail The EAI_* code is retained as the OS-dependent error code and described by gai_strerror().
///         EAI_SYSTEM is the only code that is reported through errno, so it is mapped from errno instead.
/// \param netdb_result The EAI_* code returned by the failed netdb function.
Error CreateErrorFromNetdbResult(const std::int32_t netdb_result) noexcept;

}  // namespace score::os

#endif  // SCORE_LIB_OS_NETDB_ERROR_H
