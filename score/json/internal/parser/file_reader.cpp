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

#include "score/json/internal/parser/file_reader.h"

#include "score/filesystem/error.h"
#include "score/filesystem/filestream/file_factory.h"
#include "score/filesystem/filestream/file_stream.h"
#include "score/filesystem/path.h"
#include "score/json/error.h"

#include <ios>
#include <istream>
#include <iterator>
#include <string>

namespace score::json::internal::parser
{
namespace
{
constexpr std::size_t kReadChunkSize{std::size_t{64U} * 1024U};
}  // namespace

auto ReadFile(const std::string_view path, const std::size_t max_size) noexcept -> score::Result<std::vector<char>>
{
    score::filesystem::FileFactory factory{};
    const score::filesystem::Path file_path{std::string(path.data(), path.size())};

    auto file_result{factory.OpenRegularFile(file_path, std::ios::in | std::ios::binary)};
    if (!file_result.has_value())
    {
        const bool not_regular{file_result.error() == score::filesystem::ErrorCode::kNotARegularFile};
        return score::MakeUnexpected(Error::kIoError, not_regular ? "Not a regular file" : "Could not open file");
    }

    std::istream& file{*file_result.value()};
    file.seekg(0, std::ios::end);
    const std::streamoff reported_size{file.tellg()};
    file.seekg(0, std::ios::beg);
    if (file.fail() || (reported_size < 0))
    {
        return score::MakeUnexpected(Error::kIoError, "Could not read file");
    }
    if (static_cast<std::size_t>(reported_size) > max_size)
    {
        return score::MakeUnexpected(Error::kIoError, "File too large");
    }
    std::vector<char> content{};
    content.reserve(static_cast<std::size_t>(reported_size));
    std::vector<char> chunk(kReadChunkSize);
    while (file.good())
    {
        static_cast<void>(file.read(chunk.data(), static_cast<std::streamsize>(chunk.size())));
        const auto count{static_cast<std::size_t>(file.gcount())};
        // The reported size can be wrong, e.g. for a file that grows, so the limit also applies to the bytes read.
        if (count > (max_size - content.size()))
        {
            return score::MakeUnexpected(Error::kIoError, "File too large");
        }
        static_cast<void>(content.insert(
            content.end(), chunk.cbegin(), std::next(chunk.cbegin(), static_cast<std::ptrdiff_t>(count))));
    }
    if (file.bad())
    {
        return score::MakeUnexpected(Error::kIoError, "Could not read file");
    }

    return content;
}

}  // namespace score::json::internal::parser
