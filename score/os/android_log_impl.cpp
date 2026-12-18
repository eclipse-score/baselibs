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
#include "score/os/android_log_impl.h"

namespace score
{
namespace os
{

std::int32_t AndroidLogImpl::write(const std::int32_t priority,
                                   const char* const tag,
                                   const char* const message) const noexcept
{
    return __android_log_write(priority, tag, message);
}

}  // namespace os
}  // namespace score
