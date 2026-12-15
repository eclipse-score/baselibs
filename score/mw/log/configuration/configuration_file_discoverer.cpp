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
#include "score/mw/log/configuration/configuration_file_discoverer.h"

#include "score/mw/log/detail/error.h"
#include "score/mw/log/detail/initialization_reporter.h"
#include "score/span.hpp"

#include <algorithm>
#include <string_view>

namespace score
{
namespace mw
{
namespace log
{
namespace detail
{

namespace
{
using safecpp::literals::operator""_zsv;

constexpr const safecpp::zstring_view kGlobalConfigPath{"/etc/ecu_logging_config.json"};
constexpr const safecpp::zstring_view kLocalEtcConfigPath{"etc/logging.json"};
constexpr const safecpp::zstring_view kCwdConfigPath{"logging.json"};
constexpr const auto kEnvironmentVariableConfig = "MW_LOG_CONFIG_FILE"_zsv;
constexpr const auto kEnvironmentVariableGlobalConfig = "MW_LOG_ECU_CONFIG_FILE"_zsv;

}  // namespace

ConfigurationFileDiscoverer::ConfigurationFileDiscoverer(score::cpp::pmr::unique_ptr<os::Path>&& path,
                                                         score::cpp::pmr::unique_ptr<os::Stdlib>&& stdlib,
                                                         score::cpp::pmr::unique_ptr<os::Unistd>&& unistd)
    : IConfigurationFileDiscoverer{}, path_(std::move(path)), stdlib_(std::move(stdlib)), unistd_(std::move(unistd))
{
}

std::vector<std::string> ConfigurationFileDiscoverer::FindConfigurationFiles() const noexcept
{
    std::vector<std::string> existing_config_files;

    const auto global_file = GetGlobalConfigFile();
    if (global_file.has_value())
    {
        std::ignore = existing_config_files.emplace_back(global_file.value());
    }

    const auto env_file = FindEnvironmentConfigFile();
    if (env_file.has_value())
    {
        std::ignore = existing_config_files.emplace_back(env_file.value());
    }
    else
    {
        const auto local_file = FindLocalConfigFile();
        if (local_file.has_value())
        {
            std::ignore = existing_config_files.emplace_back(local_file.value());
        }
    }

    return existing_config_files;
}

score::cpp::optional<std::string> ConfigurationFileDiscoverer::GetGlobalConfigFile() const noexcept
{
    const char* const environment_value{stdlib_->getenv(kEnvironmentVariableGlobalConfig.data())};
    if (environment_value != nullptr)
    {
        std::string configured_path{environment_value};
        if ((!configured_path.empty()) && FileExists(configured_path))
        {
            return configured_path;
        }
        ReportInitializationError(MakeError(Error::kConfigurationFilesNotFound,
                                            "MW_LOG_ECU_CONFIG_FILE does not name an existing file, using the default "
                                            "global configuration file"),
                                  configured_path);
    }

    if (FileExists(kGlobalConfigPath))
    {
        return std::string{kGlobalConfigPath.data(), kGlobalConfigPath.size()};
    }
    return {};
}

/// \brief Return true if the file with the given path exists.
/// Yes, a similar utility already exists in lib/filesystem, but we cannot use it here since lib/filesystem is using
/// logging.
bool ConfigurationFileDiscoverer::FileExists(const safecpp::zstring_view& path) const noexcept
{
    return unistd_->access(path.c_str(), score::os::Unistd::AccessMode::kExists).has_value();
}

score::cpp::optional<std::string> ConfigurationFileDiscoverer::FindLocalConfigFile() const noexcept
{
    const std::vector<score::cpp::optional<std::string>> candidates{
        {GetConfigFileByExecutableLocation(), kLocalEtcConfigPath, kCwdConfigPath}};

    const auto result = std::find_if(candidates.cbegin(), candidates.cend(), [this](const auto& candidate) {
        return candidate.has_value() && FileExists(candidate.value());
    });

    if (result != candidates.cend())
    {
        return *result;
    }

    return {};
}

score::cpp::optional<std::string> ConfigurationFileDiscoverer::FindEnvironmentConfigFile() const noexcept
{
    auto* const environmental_config_path = stdlib_->getenv(kEnvironmentVariableConfig.data());
    if (environmental_config_path != nullptr)
    {
        if (FileExists(std::string{environmental_config_path}))
        {
            return environmental_config_path;
        }
    }

    return {};
}

score::cpp::optional<std::string> ConfigurationFileDiscoverer::GetConfigFileByExecutableLocation() const noexcept
{
    const auto exec_path = path_->get_exec_path();
    if (exec_path.has_value())
    {
        const auto bin_path = path_->get_parent_dir(exec_path.value());
        const auto app_path = path_->get_parent_dir(bin_path);
        std::string result{app_path + "/"};
        result += kLocalEtcConfigPath;
        return result;
    }
    return {};
}

}  // namespace detail
}  // namespace log
}  // namespace mw
}  // namespace score
