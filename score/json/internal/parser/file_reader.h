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

#ifndef SCORE_JSON_INTERNAL_PARSER_FILE_READER_H
#define SCORE_JSON_INTERNAL_PARSER_FILE_READER_H

#include "score/result/result.h"

#include <cstddef>
#include <string_view>
#include <vector>

namespace score::json::internal::parser
{

/// @brief Reads a whole regular file into memory.
/// @param path The path to the file.
/// @param max_size The maximum file size in bytes.
/// @return The file content, or score::json::Error::kIoError if the path is not a regular file, the file cannot be
///     opened or read, or the file is larger than max_size.
auto ReadFile(std::string_view path, std::size_t max_size) noexcept -> score::Result<std::vector<char>>;

}  // namespace score::json::internal::parser

#endif  // SCORE_JSON_INTERNAL_PARSER_FILE_READER_H
