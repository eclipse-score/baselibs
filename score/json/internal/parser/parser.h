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

#ifndef SCORE_JSON_INTERNAL_PARSER_PARSER_H
#define SCORE_JSON_INTERNAL_PARSER_PARSER_H

#include "score/json/any.h"
#include "score/result/result.h"

#include <string_view>

namespace score::json::internal::parser
{

/// @brief Parses a JSON document into the data model, without recursion.
/// @param document The JSON document, which may start with a UTF-8 byte order mark.
/// @return The root of the data model, or score::json::Error::kParsingError if the document is rejected.
auto Parse(std::string_view document) noexcept -> score::Result<Any>;

}  // namespace score::json::internal::parser

#endif  // SCORE_JSON_INTERNAL_PARSER_PARSER_H
