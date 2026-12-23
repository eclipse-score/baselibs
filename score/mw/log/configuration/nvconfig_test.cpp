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
#include "nvconfig.h"
#include "nvconfigfactory.h"
#include <fstream>
#include <iostream>

#include "score/mw/log/log_level.h"
#include "score/os/mocklib/fcntl_mock.h"
#include "score/os/mocklib/stdlib_mock.h"
#include "score/os/mocklib/unistdmock.h"

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include <cerrno>

namespace
{

using NvConfig = score::mw::log::NvConfig;
using NvConfigFactory = score::mw::log::NvConfigFactory;
using INvConfig = score::mw::log::INvConfig;

class NonVerboseConfig : public ::testing::Test
{
  public:
    std::string JsonPath()
    {
        return GetPath("test-class-id.json");
    };
    std::string JsonPath2()
    {
        return GetPath("second-test-class-id.json");
    };
    std::string EmptyFile()
    {
        return GetPath("empty-class-id.json");
    };
    std::string EmptyJsonObject()
    {
        return GetPath("error-parse-empty-json-object.json");
    };
    std::string WrongJsonPath()
    {
        return GetPath("wrong-path-class-id.json");
    };
    std::string EmptyJson()
    {
        return GetPath("empty-json-class-id.json");
    };
    std::string ErrorParse1Path()
    {
        return GetPath("error-parse-1-json-class-id.json");
    };
    std::string ErrorContent1Path()
    {
        return GetPath("error-content-1-json-class-id.json");
    };
    std::string ErrorContent2Path()
    {
        return GetPath("error-content-2-json-class-id.json");
    };
    std::string ErrorContent3Path()
    {
        return GetPath("error-content-3-json-class-id.json");
    };
    std::string ErrorContentWrongIdValue()
    {
        return GetPath("error-content-wrong-id-value.json");
    };

  private:
    std::string GetPath(const std::string& file_name)
    {
        const std::string default_path = "score/mw/log/configuration/test/data/" + file_name;

        std::ifstream file(default_path);
        if (file.is_open())
        {
            file.close();
            return default_path;
        }
        else
        {
            return "external/safe_posix_platform/" + default_path;
        }
    }
};

TEST_F(NonVerboseConfig, NvConfigReturnsExpectedValues)
{
    RecordProperty("Description", "Logging libraries use static configuration based on .json files.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    auto result = NvConfigFactory::CreateAndInit(JsonPath());
    ASSERT_TRUE(result.has_value());  // Verify config was created successfully
    auto& nvc1 = result.value();
    EXPECT_EQ(301,
              nvc1.GetDltMsgDesc("score::logging::PersistentLogFileEvent")->GetIdMsgDescriptor());  // id value reading
    EXPECT_EQ(
        1,
        static_cast<int>(
            nvc1.GetDltMsgDesc("score::logging::PersistentLogFileEvent")->GetLogLevel()));  // loglevel value reading
    EXPECT_EQ(4,
              static_cast<int>(nvc1.GetDltMsgDesc("poseng::logging::ReprocessingCycle")
                                   ->GetLogLevel()));  // loglevel value reading when using default loglevel
    EXPECT_EQ(
        std::string_view{"Repr"},
        nvc1.GetDltMsgDesc("aas::logging::ReprocessingCycle")->GetCtxId().GetStringView());  // ctxid value reading
    EXPECT_EQ(
        std::string_view{"PE"},
        nvc1.GetDltMsgDesc("poseng::logging::ReprocessingCycle")->GetAppId().GetStringView());  // appid value reading
    EXPECT_EQ(std::string_view{"PERL"},
              nvc1.GetDltMsgDesc("score::logging::PersistentLogFileEvent")
                  ->GetCtxId()
                  .GetStringView());  // ctxid value reading other example
}

TEST_F(NonVerboseConfig, NvConfigReturnsExpectedValuesWithOtherFile)
{
    RecordProperty("Description", "Logging libraries use static configuration based on .json files.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    auto result = NvConfigFactory::CreateAndInit(JsonPath2());
    ASSERT_TRUE(result.has_value());  // Verify config was created successfully
    auto& nvc2 = result.value();
    EXPECT_EQ(8650816, nvc2.GetDltMsgDesc("score::plg::awa::DebugData")->GetIdMsgDescriptor());  // id value reading
    EXPECT_EQ(
        3,
        static_cast<int>(nvc2.GetDltMsgDesc("adp::logging::DynamicInsight")->GetLogLevel()));  // loglevel value reading
    EXPECT_EQ(2,
              static_cast<int>(nvc2.GetDltMsgDesc("score::logging::timesync::DltTimeSyncTimestamp")
                                   ->GetLogLevel()));  // loglevel value reading other example
    EXPECT_EQ(
        8650814,
        nvc2.GetDltMsgDesc("score::pcp::CrocStateTraceable")->GetIdMsgDescriptor());  // id value reading other example
    EXPECT_EQ(
        std::string_view{"Repr"},
        nvc2.GetDltMsgDesc("aas::logging::ReprocessingEvent")->GetCtxId().GetStringView());  // ctxid value reading
    EXPECT_EQ(std::string_view{"Fasi"},
              nvc2.GetDltMsgDesc("score::sli::TsfBaseConfig")->GetAppId().GetStringView());  // appid value reading
    EXPECT_EQ(std::string_view{"DTNV"},
              nvc2.GetDltMsgDesc("score::plg::driving_tube::DiagnosticLogsData")
                  ->GetCtxId()
                  .GetStringView());  // ctxid value reading other example
    EXPECT_EQ(std::string_view{"Plan"},
              nvc2.GetDltMsgDesc("score::plg::driving_tube::DiagnosticLogsData")
                  ->GetAppId()
                  .GetStringView());  // appid value reading other example
}

TEST_F(NonVerboseConfig, NvConfigReturnsErrorOpenWhenGivenEmptyFile)
{
    RecordProperty("Description", "Verifies the inability of parsing a general empty file.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    auto result = NvConfigFactory::CreateAndInit(EmptyFile());
    ASSERT_FALSE(result.has_value());  // error parse because it is a general empty file
    EXPECT_EQ(static_cast<uint8_t>(score::mw::log::NvConfigErrorCode::kParseError), *result.error());
}

TEST_F(NonVerboseConfig, NvConfigReturnsErrorOpenWhenGivenPathToNonExistentFile)
{
    RecordProperty("Description", "ara::log shall discard configuration files that are not found.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    auto result = NvConfigFactory::CreateAndInit(WrongJsonPath());
    ASSERT_FALSE(result.has_value());  // error parse because the file doesn't exist
    EXPECT_EQ(static_cast<uint8_t>(score::mw::log::NvConfigErrorCode::kParseError), *result.error());
}

TEST_F(NonVerboseConfig, NvConfigReturnsOkWhenGivenEmptyJsonFile)
{
    RecordProperty("Description", "Verifies the ability of parsing an empty JSON file.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    auto result = NvConfigFactory::CreateAndInit(EmptyJson());
    EXPECT_TRUE(result.has_value());  // ok because this json file doesn't have items
}

TEST_F(NonVerboseConfig, NvConfigReturnsErrorParseIfEmptyObject)
{
    RecordProperty("Description",
                   "Verifies the inability of parsing JSON file that has array instead of JSON object as a root node.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    auto result = NvConfigFactory::CreateAndInit(EmptyJsonObject());
    ASSERT_FALSE(result.has_value());  // array instead of json object as one of the values
    EXPECT_EQ(static_cast<uint8_t>(score::mw::log::NvConfigErrorCode::kParseError), *result.error());
}

TEST_F(NonVerboseConfig, NvConfigReturnsErrorParseIfThereIsSomethingElseInstedOfObjectAsValue)
{
    RecordProperty("Description", "Verifies the inability of parsing a JSON file that does not have object as value.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    auto result = NvConfigFactory::CreateAndInit(ErrorParse1Path());
    ASSERT_FALSE(result.has_value());  // aray instead of json object as one of the values
    EXPECT_EQ(static_cast<uint8_t>(score::mw::log::NvConfigErrorCode::kParseError), *result.error());
}

TEST_F(NonVerboseConfig, NvConfigReturnsErrorContentIfCtxidValuePairDoesntExistsForOneObject)
{
    RecordProperty(
        "Description",
        "Verifies the inability of parsing JSON file that misses ctxid key-value pair for one of the objects.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    auto result = NvConfigFactory::CreateAndInit(ErrorContent1Path());
    ASSERT_FALSE(result.has_value());  // ctxid key-value pair is missing in one of the objects
    EXPECT_EQ(static_cast<uint8_t>(score::mw::log::NvConfigErrorCode::kContentError), *result.error());
}

TEST_F(NonVerboseConfig, NvConfigReturnsErrorContentIfAppidValuePairDoesntExistsForOneObject)
{
    RecordProperty(
        "Description",
        "Verifies the inability of parsing JSON file that misses appid key-value pair for one of the objects.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    auto result = NvConfigFactory::CreateAndInit(ErrorContent2Path());
    ASSERT_FALSE(result.has_value());  // appid key-value pair is missing in one of the objects
    EXPECT_EQ(static_cast<uint8_t>(score::mw::log::NvConfigErrorCode::kContentError), *result.error());
}

TEST_F(NonVerboseConfig, NvConfigReturnsErrorContentIfIdValuePairDoesntExistsForOneObject)
{
    RecordProperty("Description",
                   "Verifies the inability of parsing JSON file that misses id key-value pair for one of the objects.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    auto result = NvConfigFactory::CreateAndInit(ErrorContent3Path());
    ASSERT_FALSE(result.has_value());  // id key-value pair is missing in one of the objects
    EXPECT_EQ(static_cast<uint8_t>(score::mw::log::NvConfigErrorCode::kContentError), *result.error());
}

TEST_F(NonVerboseConfig, NvConfigReturnsErrorIfIdDataTypeIsWrong)
{
    RecordProperty("Description", "Verifies the inability of parsing JSON file that has wrong id value.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    auto result = NvConfigFactory::CreateAndInit(ErrorContentWrongIdValue());
    ASSERT_FALSE(result.has_value());  // wrong ID data type (string instead of int).
    EXPECT_EQ(static_cast<uint8_t>(score::mw::log::NvConfigErrorCode::kContentError), *result.error());
}

TEST_F(NonVerboseConfig, NvConfigReturnsNullptrForNonExistentTypeName)
{
    RecordProperty("Description",
                   "Verifies that getDltMsgDesc returns nullptr when type name is not found in configuration.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    auto result = NvConfigFactory::CreateAndInit(JsonPath());
    ASSERT_TRUE(result.has_value());  // Verify config was created successfully
    auto& nvc = result.value();

    // Test with a type name that doesn't exist in the configuration
    const score::mw::log::config::NvMsgDescriptor* desc = nvc.GetDltMsgDesc("NonExistentTypeName");
    EXPECT_EQ(nullptr, desc);  // Should return nullptr for non-existent type
}

TEST_F(NonVerboseConfig, CreateEmptyReturnsValidEmptyConfig)
{
    RecordProperty("Description", "Verifies that CreateEmpty creates a valid NvConfig with no message descriptors.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    // Create an empty configuration
    NvConfig empty_config = NvConfigFactory::CreateEmpty();

    // Verify that any lookup returns nullptr since the config is empty
    const score::mw::log::config::NvMsgDescriptor* desc = empty_config.GetDltMsgDesc("AnyTypeName");
    EXPECT_EQ(nullptr, desc);  // Should return nullptr for any type in empty config

    // Try with another type name to be thorough
    const score::mw::log::config::NvMsgDescriptor* desc2 =
        empty_config.GetDltMsgDesc("score::logging::PersistentLogFileEvent");
    EXPECT_EQ(nullptr, desc2);  // Should also return nullptr
}

class NonVerboseConfigEnvironment : public NonVerboseConfig
{
  protected:
    void SetUp() override
    {
        RecordProperty("PartiallyVerifies", "comp_req__log__nv_cfg_file_loc");
        RecordProperty("TestType", "requirements-based");
    }

    void ExpectEnvironmentVariable(const char* value)
    {
        EXPECT_CALL(*stdlib_mock_, getenv(::testing::StrEq("MW_LOG_NV_CONFIG_FILE")))
            .WillOnce(::testing::Return(const_cast<char*>(value)));
    }

    void ExpectFileExists(const std::string& path, const bool exists)
    {
        const score::cpp::expected_blank<score::os::Error> access_result{
            exists ? score::cpp::expected_blank<score::os::Error>{}
                   : score::cpp::expected_blank<score::os::Error>{
                         score::cpp::make_unexpected(score::os::Error::createFromErrno(ENOENT))}};
        EXPECT_CALL(*unistd_mock_, access(::testing::StrEq(path), score::os::Unistd::AccessMode::kExists))
            .WillOnce(::testing::Return(access_result));
    }

    score::os::MockGuard<score::os::StdlibMock> stdlib_mock_{};
    score::os::MockGuard<score::os::UnistdMock> unistd_mock_{};
};

TEST_F(NonVerboseConfigEnvironment, CreateAndInitLoadsFileFromEnvironmentVariable)
{
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("Description",
                   "Check that CreateAndInit() loads the file named by MW_LOG_NV_CONFIG_FILE when that file exists.");

    const std::string path{JsonPath()};
    ExpectEnvironmentVariable(path.c_str());
    ExpectFileExists(path, true);

    auto result = NvConfigFactory::CreateAndInit();

    ASSERT_TRUE(result.has_value());
    EXPECT_NE(nullptr, result.value().GetDltMsgDesc("score::logging::PersistentLogFileEvent"));
}

class NonVerboseConfigDefaultPath : public NonVerboseConfigEnvironment
{
  protected:
    void ExpectDefaultFileOpenAttempt()
    {
        EXPECT_CALL(*fcntl_mock_,
                    open(::testing::StrEq("/opt/datarouter/etc/class-id.json"), ::testing::_, ::testing::_))
            .WillOnce(::testing::Return(score::cpp::make_unexpected(score::os::Error::createFromErrno(ENOENT))));
    }

    score::os::MockGuard<score::os::FcntlMock> fcntl_mock_{};
};

TEST_F(NonVerboseConfigDefaultPath, CreateAndInitUsesDefaultPathIfEnvironmentVariableIsUnset)
{
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("Description",
                   "Check that CreateAndInit() opens /opt/datarouter/etc/class-id.json when MW_LOG_NV_CONFIG_FILE "
                   "is not set.");

    ExpectEnvironmentVariable(nullptr);
    ExpectDefaultFileOpenAttempt();

    auto result = NvConfigFactory::CreateAndInit();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(static_cast<uint8_t>(score::mw::log::NvConfigErrorCode::kParseError), *result.error());
}

TEST_F(NonVerboseConfigDefaultPath, CreateAndInitUsesDefaultPathIfEnvironmentVariableIsEmpty)
{
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("Description",
                   "Check that CreateAndInit() opens /opt/datarouter/etc/class-id.json when MW_LOG_NV_CONFIG_FILE "
                   "is empty.");

    ExpectEnvironmentVariable("");
    ExpectDefaultFileOpenAttempt();

    auto result = NvConfigFactory::CreateAndInit();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(static_cast<uint8_t>(score::mw::log::NvConfigErrorCode::kParseError), *result.error());
}

TEST_F(NonVerboseConfigDefaultPath, CreateAndInitUsesDefaultPathIfFileFromEnvironmentVariableIsMissing)
{
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("Description",
                   "Check that CreateAndInit() ignores the file named by MW_LOG_NV_CONFIG_FILE when access() reports "
                   "it as missing and opens /opt/datarouter/etc/class-id.json instead.");

    const std::string path{JsonPath()};
    ExpectEnvironmentVariable(path.c_str());
    ExpectFileExists(path, false);
    ExpectDefaultFileOpenAttempt();

    auto result = NvConfigFactory::CreateAndInit();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(static_cast<uint8_t>(score::mw::log::NvConfigErrorCode::kParseError), *result.error());
}

}  // namespace
