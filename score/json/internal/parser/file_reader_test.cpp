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

#include <cstddef>
#include <cstdio>
#include <fstream>
#include <limits>
#include <string>

#include "gtest/gtest.h"
#include "score/json/error.h"

namespace score::json::internal::parser
{

constexpr std::size_t kNoSizeLimit{std::numeric_limits<std::size_t>::max()};

TEST(FileReaderTest, AcceptsExistingFile)
{
    const std::string file{::testing::TempDir() + "file_reader_test.json"};
    std::FILE* const fp{std::fopen(file.c_str(), "w")};
    ASSERT_NE(fp, nullptr);
    ASSERT_EQ(std::fclose(fp), 0);

    const auto result{ReadFile(file, kNoSizeLimit)};
    ASSERT_TRUE(result.has_value());
}

TEST(FileReaderTest, ReturnsIoErrorForMissingFile)
{
    const auto result{ReadFile("doesnotexist", kNoSizeLimit)};

    ASSERT_FALSE(result.has_value());
    ASSERT_EQ(result.error(), Error::kIoError);
}

class FileReaderSizeTest : public ::testing::TestWithParam<std::size_t>
{
  protected:
    void SetUp() override
    {
        RecordProperty("PartiallyVerifies", "comp_req__json__max_file_size");
        RecordProperty("TestType", "requirements-based");
        RecordProperty("DerivationTechnique", "boundary-values");

        std::ofstream file{file_path_, std::ios::binary};
        file << std::string(GetParam(), ' ');
        file.close();
        ASSERT_FALSE(file.fail());
    }

    void TearDown() override
    {
        static_cast<void>(std::remove(file_path_.c_str()));
    }

    const std::string file_path_{::testing::TempDir() + "size_limit.json"};
};

TEST_P(FileReaderSizeTest, AcceptsFileAtSizeLimit)
{
    RecordProperty("Description", "Check that ReadFile accepts a file whose size equals the limit.");

    const auto result{ReadFile(file_path_, GetParam())};

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value().size(), GetParam());
}

TEST_P(FileReaderSizeTest, RejectsFileAboveSizeLimit)
{
    RecordProperty("Description", "Check that ReadFile rejects a file one byte larger than the limit.");

    const auto result{ReadFile(file_path_, GetParam() - 1U)};

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::kIoError);
}

INSTANTIATE_TEST_SUITE_P(ChunkBoundaries, FileReaderSizeTest, ::testing::Values(1U, 65535U, 65536U, 65537U, 200000U));

TEST(FileReaderTest, AppliesSizeLimitToBytesReadBeyondReportedSize)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__max_file_size");
    RecordProperty("Description", "Check that ReadFile limits the bytes read from a file that reports size 0.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "error-guessing");
#if defined(__linux__)
    // Procfs reports size 0 for this regular file, although it has content.
    const std::string file{"/proc/self/cmdline"};

    EXPECT_TRUE(ReadFile(file, kNoSizeLimit).has_value());
    const auto result{ReadFile(file, 1U)};

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::kIoError);
#else
    GTEST_SKIP() << "Requires Linux procfs";
#endif
}

}  // namespace score::json::internal::parser
