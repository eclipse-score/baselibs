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
#include "score/os/netdb_error.h"

extern "C" {
#include <netdb.h>
}

// Note 1
// Suppress "AUTOSAR C++14 M6-4-5" and "AUTOSAR C++14 M6-4-3", The rule states: An unconditional throw or break
// statement shall terminate every nonempty switch-clause." and "A switch statement shall be a well-formed
// switch statement.", respectively. This is false positive. The `return` statement in this case clause
// unconditionally exits the function, making an additional `break` statement redundant.

namespace score::os
{

namespace
{

Error::Code ConvertNetdbErrorToCode(const std::int32_t netdb_result) noexcept
{
    // coverity[autosar_cpp14_m6_4_3_violation] see Note 1
    switch (netdb_result)
    {
        // coverity[autosar_cpp14_m6_4_5_violation] see Note 1
        case EAI_AGAIN:
            return Error::Code::kResourceTemporarilyUnavailable;
        // coverity[autosar_cpp14_m6_4_5_violation] see Note 1
        case EAI_BADFLAGS:
        // coverity[autosar_cpp14_m6_4_5_violation] see Note 1
        case EAI_FAMILY:
        // coverity[autosar_cpp14_m6_4_5_violation] see Note 1
        case EAI_SOCKTYPE:
            return Error::Code::kInvalidArgument;
        // coverity[autosar_cpp14_m6_4_5_violation] see Note 1
        case EAI_FAIL:
            return Error::Code::kUnexpected;
        // coverity[autosar_cpp14_m6_4_5_violation] see Note 1
        case EAI_MEMORY:
            return Error::Code::kNotEnoughSpace;
        // coverity[autosar_cpp14_m6_4_5_violation] see Note 1
        case EAI_NONAME:
#if defined(EAI_NODATA) && (EAI_NODATA != EAI_NONAME)
        // coverity[autosar_cpp14_m6_4_5_violation] see Note 1
        case EAI_NODATA:
#endif
            return Error::Code::kNoSuchDeviceOrAddress;
#ifdef EAI_SERVICE
        // coverity[autosar_cpp14_m6_4_5_violation] see Note 1
        case EAI_SERVICE:
            return Error::Code::kOperationNotSupported;
#endif
#ifdef EAI_OVERFLOW
        // coverity[autosar_cpp14_m6_4_5_violation] see Note 1
        case EAI_OVERFLOW:
            return Error::Code::kValueTooLargeForDataType;
#endif
        default:
            break;
    }
    return Error::Code::kUnexpected;
}

const char* GetNetdbErrorString(const std::int32_t netdb_result) noexcept
{
    return ::gai_strerror(netdb_result);
}

}  // namespace

Error CreateErrorFromNetdbResult(const std::int32_t netdb_result) noexcept
{
    if (netdb_result == EAI_SYSTEM)
    {
        return Error::createFromErrno();
    }

    return Error::CreateFromDomainError(ConvertNetdbErrorToCode(netdb_result), netdb_result, &GetNetdbErrorString);
}

}  // namespace score::os
