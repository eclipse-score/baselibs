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

#include "score/json/json_parser.h"

#include "score/json/internal/parser/file_reader.h"
#include "score/json/internal/parser/parser.h"

#include <string_view>

namespace score::json
{

// Suppress "AUTOSAR C++14 A15-5-3" rule findings: "The std::terminate() function shall not be called implicitly".
// Calling std::terminate() if any exceptions are thrown is expected as per safety requirements
// coverity[autosar_cpp14_a15_5_3_violation]
// NOLINTNEXTLINE(bugprone-exception-escape) an exception terminates, as required by the safety concept
auto JsonParser::FromFile(const std::string_view file_path) const noexcept -> score::Result<Any>
{
    // NOLINTNEXTLINE(score-banned-function) Tolerated because JsonParser::FromFile is also on the banned function list
    const auto content{internal::parser::ReadFile(file_path, kMaxFileSize)};
    if (!content.has_value())
    {
        return score::MakeUnexpected<Any>(content.error());
    }
    return internal::parser::Parse(std::string_view{content.value().data(), content.value().size()});
}

// NOLINTNEXTLINE(bugprone-exception-escape) an exception terminates, as required by the safety concept
auto JsonParser::FromBuffer(const std::string_view buffer) const noexcept -> score::Result<Any>
{
    return internal::parser::Parse(buffer);
}

}  // namespace score::json
