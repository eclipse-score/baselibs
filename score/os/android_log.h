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
#ifndef SCORE_LIB_OS_ANDROID_LOG_H
#define SCORE_LIB_OS_ANDROID_LOG_H

#include "score/memory.hpp"

#include <android/log.h>

#include <cstdint>

namespace score
{
namespace os
{

/// @brief Object-seam wrapper around Android's liblog API.
class AndroidLog
{
  public:
    static score::cpp::pmr::unique_ptr<AndroidLog> Default(score::cpp::pmr::memory_resource* memory_resource) noexcept;

    virtual std::int32_t write(const std::int32_t priority,
                               const char* const tag,
                               const char* const message) const noexcept = 0;

    /// @brief Construct a new AndroidLog object
    AndroidLog() = default;

    virtual ~AndroidLog() = default;
    AndroidLog(const AndroidLog&) = delete;
    AndroidLog& operator=(const AndroidLog&) = delete;
    AndroidLog(AndroidLog&&) = delete;
    AndroidLog& operator=(AndroidLog&&) = delete;
};

}  // namespace os
}  // namespace score

#endif  // SCORE_LIB_OS_ANDROID_LOG_H
