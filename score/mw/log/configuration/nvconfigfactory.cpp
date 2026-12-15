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
#include "nvconfigfactory.h"

#include "score/os/stdlib.h"
#include "score/os/unistd.h"

#include <iostream>

namespace score
{
namespace mw
{
namespace log
{

namespace
{

// Error domain for NvConfig errors
class NvConfigErrorDomain final : public score::result::ErrorDomain
{
  public:
    constexpr NvConfigErrorDomain() noexcept = default;

    std::string_view MessageFor(const score::result::ErrorCode& code) const noexcept override
    {
        /*
        Deviation from Rules M6-4-5 and M6-4-3
        - The rule states: "An unconditional throw or break statement shall terminate every nonempty switch-clause." and
        "A switch statement shall be a well-formed switch statement.", respectively.
        Justification:
        - The `return` statements in this case clause unconditionally exits the switch case, making an additional
        `break` statement redundant.

        Deviation from Rule A7-2-1:
        - An expression with enum underlying type shall only have values
        corresponding to the enumerators of the enumeration.
        Justification:
        - static_cast is necessary to convert
        from score::result::ErrorDomain to NvConfigErrorDomain.
        This conversion required because score::result::ErrorDomain is error type from base class.
        */
        // coverity[autosar_cpp14_m6_4_3_violation]
        // coverity[autosar_cpp14_a7_2_1_violation]
        switch (static_cast<NvConfigErrorCode>(code))
        {
            // coverity[autosar_cpp14_m6_4_5_violation] Return will terminate this switch clause
            case NvConfigErrorCode::kParseError:
                return "Failed to parse JSON configuration file";
            // coverity[autosar_cpp14_m6_4_5_violation] Return will terminate this switch clause
            case NvConfigErrorCode::kContentError:
                return "Invalid JSON content - missing required fields";
            // LCOV_EXCL_START
            // Coverage exclusion rationale: This default case is defensive programming for
            // handling invalid/unknown error codes. It cannot be tested because:
            // 1. NvConfigErrorCode enum only defines two values: kParseError(1) and kContentError(2)
            // 2. MakeError() function is in anonymous namespace and not accessible from tests
            // 3. All production code paths use only the two defined error codes
            // 4. Testing would require either exposing internal implementation details or
            //    adding test-specific code to production, both of which violate coding standards
            // This code serves as a safety net for potential future enum extensions or
            // corruption scenarios, following ASIL-B defensive programming practices.
            // coverity[autosar_cpp14_m6_4_5_violation] Return will terminate this switch clause
            default:
                return "Unknown NvConfig error";
                // LCOV_EXCL_STOP
        }
    }
};

constexpr NvConfigErrorDomain kNvConfigErrorDomain{};

// MakeError function for NvConfigErrorCode (for ADL)
/*
Deviation from Rule A2-10-4
- The rule states: The identifier name of a non-member object with static storage duration or static function
shall not be reused within a namespace.
Justification:
- Using unnamed namespaces for internal linkage ensures that the identifiers within the unnamed namespace are unique
to their translation unit and are not accessible or reusable within other translation units or namespaces.
MakeError() is common function name to generate error as score::result::Error
*/
// coverity[autosar_cpp14_a2_10_4_violation]
constexpr score::result::Error MakeError(NvConfigErrorCode code, std::string_view user_message) noexcept
{
    return score::result::Error{static_cast<score::result::ErrorCode>(code), kNvConfigErrorDomain, user_message};
}

}  // anonymous namespace

constexpr mw::log::LogLevel kDefaultLogLevel = mw::log::LogLevel::kInfo;
constexpr const char* kConfigFileEnvironmentVariable{"MW_LOG_NV_CONFIG_FILE"};
constexpr const char* kDefaultConfigFilePath{"/opt/datarouter/etc/class-id.json"};
/*
Deviation from Rule A15-5-3
- The rule states: "The std::terminate() function shall not be called implicitly".
Justification:
- Issue comes from score::json::Object, Any()::operator== (std::bad_variant_access exception),
exception is covered by SCORE_LANGUAGE_FUTURECPP_ASSERT_PRD() macro and function is declared as noexcept,
so suppressing this warning
*/
// coverity[autosar_cpp14_a15_5_3_violation]
config::NvMsgDescriptor NvConfigFactory::GetMsgDescriptor(
    const std::uint32_t id,
    const score::json::Object& object_array_value,
    const score::json::Object::const_iterator& object_appid_iterator,
    const score::json::Object::const_iterator& object_ctxid_iterator) noexcept
{
    const auto& object_loglevel_iterator = object_array_value.find("loglevel");
    auto log_level = kDefaultLogLevel;
    if (object_loglevel_iterator != object_array_value.end())
    {
        log_level = mw::log::TryGetLogLevelFromU8(object_loglevel_iterator->second.As<std::uint8_t>().value())
                        .value_or(kDefaultLogLevel);
    }

    auto object_appid_result = object_appid_iterator->second.As<std::string_view>();
    const score::mw::log::detail::LoggingIdentifier appid(object_appid_result.value());
    auto object_ctxid_result = object_ctxid_iterator->second.As<std::string_view>();
    const score::mw::log::detail::LoggingIdentifier ctxid(object_ctxid_result.value());
    return config::NvMsgDescriptor{id, appid, ctxid, log_level};
}

score::Result<NvConfig> NvConfigFactory::CreateAndInit()
{
    const char* const environment_value{score::os::Stdlib::instance().getenv(kConfigFileEnvironmentVariable)};
    if (environment_value != nullptr)
    {
        const std::string configured_path{environment_value};
        if ((!configured_path.empty()) && score::os::Unistd::instance()
                                              .access(configured_path.c_str(), score::os::Unistd::AccessMode::kExists)
                                              .has_value())
        {
            return CreateAndInit(configured_path);
        }
        std::cerr << "NvConfig warning: " << kConfigFileEnvironmentVariable << " does not name an existing file, using "
                  << kDefaultConfigFilePath << '\n';
    }
    return CreateAndInit(std::string{kDefaultConfigFilePath});
}

score::Result<NvConfig> NvConfigFactory::CreateAndInit(const std::string& file_path)
{
    auto typemap_result = ParseFromJson(file_path);
    if (!typemap_result.has_value())
    {
        const auto& error = typemap_result.error();
        /*
        Deviation from Rule M8-4-4
        - The rule states: "A function identifier shall either be used to call the function
        or it shall be preceded by &."
        Justification:
        - std::endl is used with the stream insertion operator, which invokes the function
        */
        // coverity[autosar_cpp14_m8_4_4_violation]
        std::cerr << "NvConfig error: " << error.Message() << std::endl;
        return score::MakeUnexpected<NvConfig>(error);
    }
    return NvConfig{std::move(typemap_result.value())};
}

NvConfig NvConfigFactory::CreateEmpty() noexcept
{
    return NvConfig{TypeMap{}};
}

/*
Deviation from Rule A15-5-3
- The rule states: "The std::terminate() function shall not be called implicitly".
Justification:
- Issue comes from score::json::Any (used by score::json::JsonParser),
Any()::operator== (std::bad_variant_access exception),
exception is covered by SCORE_LANGUAGE_FUTURECPP_ASSERT_PRD() macro and function is declared as noexcept,
so suppressing this warning
*/
// coverity[autosar_cpp14_a15_5_3_violation]
score::Result<NvConfigFactory::TypeMap> NvConfigFactory::ParseFromJson(const std::string& json_path) noexcept
{
    const score::json::JsonParser json_parser_obj;
    // FromFile() is safe, if the JSON file is stored in stored on qtsafefs (integrity protection).
    // See broken_link_c/item/13777082 and broken_link_c/issue/6576406
    // NOLINTNEXTLINE(score-banned-function) - Argumentation is above.
    auto root = json_parser_obj.FromFile(json_path);
    if (!root.has_value())
    {
        return score::MakeUnexpected<TypeMap>(MakeError(NvConfigErrorCode::kParseError, "Failed to parse JSON file"));
    }

    auto parse_result = root.value().As<score::json::Object>();
    if (!parse_result.has_value())
    {
        return score::MakeUnexpected<TypeMap>(
            MakeError(NvConfigErrorCode::kParseError, "Invalid JSON structure in file"));
    }

    auto typemap = NvConfigFactory::TypeMap{};
    auto result_code = HandleParseResult(parse_result.value(), typemap);
    if (result_code == INvConfig::ReadResult::kOK)
    {
        return typemap;
    }
    else if (result_code == INvConfig::ReadResult::kErrorContent)
    {
        return score::MakeUnexpected<TypeMap>(
            MakeError(NvConfigErrorCode::kContentError, "Invalid JSON content in file"));
    }
    else
    {
        return score::MakeUnexpected<TypeMap>(MakeError(NvConfigErrorCode::kParseError, "Failed to parse JSON file"));
    }
}

/*
Deviation from Rule A15-5-3
- The rule states: "The std::terminate() function shall not be called implicitly".
Justification:
- Issue comes from score::json::Object, Any()::operator== (std::bad_variant_access exception),
exception is covered by SCORE_LANGUAGE_FUTURECPP_ASSERT_PRD() macro and function is declared as noexcept,
so suppressing this warning
*/
// coverity[autosar_cpp14_a15_5_3_violation]
INvConfig::ReadResult NvConfigFactory::HandleParseResult(const score::json::Object& parse_result,
                                                         NvConfigFactory::TypeMap& typemap) noexcept
{
    for (const auto& result_iterator : parse_result)
    {
        auto object_array_result = result_iterator.second.As<score::json::Object>();
        if (!object_array_result.has_value())
        {
            return INvConfig::ReadResult::kErrorParse;
        }

        const auto& object_array_value = object_array_result.value().get();
        const auto& object_ctxid_iterator = object_array_value.find("ctxid");
        if (object_ctxid_iterator == object_array_value.end())
        {
            return INvConfig::ReadResult::kErrorContent;
        }

        const auto& object_id_iterator = object_array_value.find("id");
        if (object_id_iterator == object_array_value.end())
        {
            return INvConfig::ReadResult::kErrorContent;
        }

        const auto& object_appid_iterator = object_array_value.find("appid");
        if (object_appid_iterator == object_array_value.end())
        {
            return INvConfig::ReadResult::kErrorContent;
        }

        auto id = object_id_iterator->second.As<std::uint32_t>();
        if (!id.has_value())
        {
            return INvConfig::ReadResult::kErrorContent;
        }

        auto object_name = result_iterator.first.GetAsStringView();
        typemap[{object_name.data(), object_name.size()}] =
            GetMsgDescriptor(id.value(), object_array_value, object_appid_iterator, object_ctxid_iterator);
    }
    return INvConfig::ReadResult::kOK;
}

}  // namespace log
}  // namespace mw
}  // namespace score
   //
