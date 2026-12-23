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
/// @file
/// @brief Runs the nst/JSONTestSuite parsing corpus through JsonParser.

#include "score/json/json_parser.h"

#include "score/json/error.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace score::json
{
namespace
{

/// The corpus file names start with y_ (must be accepted), n_ (must be rejected) or i_ (implementation defined).
constexpr std::string_view kAcceptPrefix{"y_"};
constexpr std::string_view kRejectPrefix{"n_"};

/// Valid per RFC 8259, but comp_req__json__duplicate_member_names requires rejection.
constexpr std::array<std::string_view, 2U> kDuplicateMemberNameFiles{
    "y_object_duplicated_key.json",
    "y_object_duplicated_key_and_value.json",
};

struct KnownDeviation
{
    std::string_view file_name;
    std::string_view reason;
};

constexpr std::string_view kNumberReason{"Hexadecimal integers are accepted as a deliberate extension."};

/// Files for which the parser currently returns the opposite of the expected outcome.
/// The test asserts the opposite outcome, so fixing the parser requires removing the file from this list.
constexpr std::array<KnownDeviation, 2U> kKnownDeviations{{
    {"n_number_hex_1_digit.json", kNumberReason},
    {"n_number_hex_2_digits.json", kNumberReason},
}};

/// Implementation-defined files with a string that is not well-formed UTF-8.
/// comp_req__json__deserialization_utf8 requires their rejection.
constexpr std::array<std::string_view, 10U> kInvalidUtf8StringFiles{
    "i_string_UTF-8_invalid_sequence.json",
    "i_string_UTF8_surrogate_U+D800.json",
    "i_string_invalid_utf-8.json",
    "i_string_iso_latin_1.json",
    "i_string_lone_utf8_continuation_byte.json",
    "i_string_not_in_unicode_range.json",
    "i_string_overlong_sequence_2_bytes.json",
    "i_string_overlong_sequence_6_bytes.json",
    "i_string_overlong_sequence_6_bytes_null.json",
    "i_string_truncated-utf-8.json",
};

template <typename Container>
bool Contains(const Container& container, const std::string_view name)
{
    return std::find(container.begin(), container.end(), name) != container.end();
}

template <std::size_t kSize>
const KnownDeviation* Find(const std::array<KnownDeviation, kSize>& deviations, const std::string_view name)
{
    const auto found{std::find_if(deviations.begin(), deviations.end(), [name](const KnownDeviation& deviation) {
        return deviation.file_name == name;
    })};
    return (found != deviations.end()) ? &*found : nullptr;
}

/// Reads the space separated runfiles paths that the BUILD file passes in the given environment variable.
std::vector<std::string> CorpusPaths()
{
    std::vector<std::string> paths{};
    const char* const source_dir{std::getenv("TEST_SRCDIR")};
    const char* const files{std::getenv("JSON_TEST_SUITE_FILES")};
    if ((source_dir == nullptr) || (files == nullptr))
    {
        return paths;
    }
    std::istringstream stream{files};
    std::string runfiles_path{};
    while (stream >> runfiles_path)
    {
        // Bazel shell-quotes paths containing special characters such as '#'.
        if ((runfiles_path.size() >= 2U) && (runfiles_path.front() == '\'') && (runfiles_path.back() == '\''))
        {
            runfiles_path = runfiles_path.substr(1U, runfiles_path.size() - 2U);
        }
        paths.push_back(std::string{source_dir} + "/" + runfiles_path);
    }
    return paths;
}

std::string FileName(const std::string& path)
{
    return path.substr(path.find_last_of('/') + 1U);
}

std::string ReadFile(const std::string& path)
{
    std::ifstream file{path, std::ios::binary};
    return std::string{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}

bool StartsWith(const std::string& text, const std::string_view prefix)
{
    return text.compare(0U, prefix.size(), prefix) == 0;
}

class JsonTestSuiteTest : public ::testing::TestWithParam<std::string>
{
};

TEST(JsonTestSuiteCorpusTest, CorpusIsAvailable)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("Description", "Check that the JSONTestSuite corpus is provided to the test and is not empty.");

    const auto paths{CorpusPaths()};
    ASSERT_FALSE(paths.empty());
    for (const auto& path : paths)
    {
        EXPECT_TRUE(std::ifstream{path}.good()) << path;
    }
}

TEST(JsonTestSuiteCorpusTest, RejectsStringsWithInvalidUtf8)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization_utf8");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("Description",
                   "Check that the implementation-defined JSONTestSuite files with a string that is not well-formed "
                   "UTF-8 are rejected with a parsing error.");

    std::size_t checked_files{0U};
    for (const auto& path : CorpusPaths())
    {
        const std::string name{FileName(path)};
        if (Contains(kInvalidUtf8StringFiles, name))
        {
            const auto result{JsonParser{}.FromBuffer(ReadFile(path))};
            EXPECT_FALSE(result.has_value()) << name;
            if (!result.has_value())
            {
                EXPECT_EQ(result.error(), Error::kParsingError) << name;
            }
            ++checked_files;
        }
    }
    // Detects a listed file that is missing from the corpus, e.g. after a corpus update.
    EXPECT_EQ(checked_files, kInvalidUtf8StringFiles.size());
}

TEST_P(JsonTestSuiteTest, FromBufferMatchesExpectedOutcome)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization, comp_req__json__malformed_data");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("Description",
                   "Check that the parser accepts JSONTestSuite y_ files, rejects n_ files and handles i_ files "
                   "without crashing.");

    const std::string name{FileName(GetParam())};
    const std::string content{ReadFile(GetParam())};

    const auto result{JsonParser{}.FromBuffer(content)};

    if (StartsWith(name, kAcceptPrefix) || StartsWith(name, kRejectPrefix))
    {
        const bool expect_accepted{StartsWith(name, kAcceptPrefix) && !Contains(kDuplicateMemberNameFiles, name)};
        const auto* const deviation{Find(kKnownDeviations, name)};
        const bool is_known_deviation{deviation != nullptr};
        if (is_known_deviation)
        {
            RecordProperty("KnownDeviation", std::string{deviation->reason});
        }
        EXPECT_EQ(result.has_value(), expect_accepted != is_known_deviation)
            << name << (expect_accepted ? " is valid JSON" : " is invalid JSON") << " and was "
            << (result.has_value() ? "accepted" : "rejected")
            << (is_known_deviation ? ", but it is listed in kKnownDeviations; remove it from the list"
                                   : ", which is unexpected; fix the parser or add it to kKnownDeviations");
    }
}

/// Converts a corpus file name into an underscore-free test name, e.g. n_number_1.0e+.json into NNumber1Dot0ePlus.
std::string TestName(const ::testing::TestParamInfo<std::string>& info)
{
    constexpr std::string_view kHexDigits{"0123456789ABCDEF"};
    const std::string file_name{FileName(info.param)};
    std::string name{};
    bool starts_word{true};
    for (const char c : file_name.substr(0U, file_name.size() - std::string_view{".json"}.size()))
    {
        const auto byte{static_cast<unsigned char>(c)};
        if (std::isalnum(byte) != 0)
        {
            name.push_back(starts_word ? static_cast<char>(std::toupper(byte)) : c);
            starts_word = false;
            continue;
        }
        // Spell out symbols instead of dropping them, so that, e.g., 1.0e+ and 1.0e- stay distinct test names.
        switch (c)
        {
            case '_':
                break;
            case '+':
                name += "Plus";
                break;
            case '-':
                name += "Minus";
                break;
            case '.':
                name += "Dot";
                break;
            case '#':
                name += "Hash";
                break;
            default:
                name.push_back('X');
                name.push_back(kHexDigits[byte >> 4U]);
                name.push_back(kHexDigits[byte & 0xFU]);
                break;
        }
        starts_word = true;
    }
    return name;
}

INSTANTIATE_TEST_SUITE_P(Corpus, JsonTestSuiteTest, ::testing::ValuesIn(CorpusPaths()), TestName);

}  // namespace
}  // namespace score::json
