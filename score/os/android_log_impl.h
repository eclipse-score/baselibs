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
#ifndef SCORE_LIB_OS_ANDROID_LOG_IMPL_H
#define SCORE_LIB_OS_ANDROID_LOG_IMPL_H

#include "score/os/android_log.h"

namespace score
{
namespace os
{

class AndroidLogImpl final : public AndroidLog
{
  public:
    std::int32_t write(const std::int32_t priority,
                       const char* const tag,
                       const char* const message) const noexcept override;
};

}  // namespace os
}  // namespace score

#endif  // SCORE_LIB_OS_ANDROID_LOG_IMPL_H
