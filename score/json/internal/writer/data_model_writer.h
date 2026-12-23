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

#ifndef SCORE_JSON_INTERNAL_WRITER_DATA_MODEL_WRITER_H
#define SCORE_JSON_INTERNAL_WRITER_DATA_MODEL_WRITER_H

#include "score/json/any.h"
#include "score/json/formatting.h"
#include "score/result/result.h"

#include <ostream>
#include <string>

namespace score::json::internal::writer
{

/// @brief Writes json_data as JSON text into out_stream
/// @param out_stream The stream to write the JSON text to
/// @param json_data The data to write
/// @param formatting Layout of the output. Pretty-printed output is indented by four spaces and writes empty arrays
///                   and objects as `[]` and `{}`. `Formatting::kCompact` omits insignificant whitespace instead.
/// @return empty result on success, error otherwise
score::Result<void> WriteToStream(std::ostream& out_stream,
                                  const score::json::Object& json_data,
                                  const score::json::Formatting formatting);
/// @brief Writes a JSON list into out_stream, see the Object overload
score::Result<void> WriteToStream(std::ostream& out_stream,
                                  const score::json::List& json_data,
                                  const score::json::Formatting formatting);
/// @brief Writes a JSON value into out_stream, see the Object overload
score::Result<void> WriteToStream(std::ostream& out_stream,
                                  const score::json::Any& json_data,
                                  const score::json::Formatting formatting);

/// @brief Writes json_data as JSON text into a string
/// @param json_data The data to write
/// @param formatting Layout of the output, see WriteToStream()
/// @return the JSON text on success, error otherwise
score::Result<std::string> WriteToBuffer(const score::json::Object& json_data,
                                         const score::json::Formatting formatting);
/// @brief Writes a JSON list into a string, see the Object overload
score::Result<std::string> WriteToBuffer(const score::json::List& json_data, const score::json::Formatting formatting);
/// @brief Writes a JSON value into a string, see the Object overload
score::Result<std::string> WriteToBuffer(const score::json::Any& json_data, const score::json::Formatting formatting);

}  // namespace score::json::internal::writer

#endif  // SCORE_JSON_INTERNAL_WRITER_DATA_MODEL_WRITER_H
