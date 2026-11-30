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
#include "score/string_manipulation/string_comparison_adaptor.h"

#include <string>
#include <string_view>
#include <utility>

namespace score::string_manipulation
{

StringComparisonAdaptor::StringComparisonAdaptor(const std::string& str) : str_{str} {}

StringComparisonAdaptor& StringComparisonAdaptor::operator=(const std::string& str)
{
    str_ = str;
    return *this;
}

StringComparisonAdaptor::StringComparisonAdaptor(std::string&& str) : str_{std::move(str)} {}

StringComparisonAdaptor& StringComparisonAdaptor::operator=(std::string&& str)
{
    str_ = std::move(str);
    return *this;
}

StringComparisonAdaptor::StringComparisonAdaptor(const std::string_view& str_view) : str_{str_view} {}

StringComparisonAdaptor& StringComparisonAdaptor::operator=(const std::string_view& str_view)
{
    str_ = std::string{str_view};
    return *this;
}

StringComparisonAdaptor::StringComparisonAdaptor(const char* str) : str_{str} {}

StringComparisonAdaptor& StringComparisonAdaptor::operator=(const char* str)
{
    str_ = str;
    return *this;
}

std::string_view StringComparisonAdaptor::GetAsStringView() const noexcept
{
    return str_;
}

bool operator==(const StringComparisonAdaptor& lhs, const StringComparisonAdaptor& rhs) noexcept
{
    return lhs.GetAsStringView() == rhs.GetAsStringView();
}

bool operator!=(const StringComparisonAdaptor& lhs, const StringComparisonAdaptor& rhs) noexcept
{
    return lhs.GetAsStringView() != rhs.GetAsStringView();
}

bool operator<(const StringComparisonAdaptor& lhs, const StringComparisonAdaptor& rhs) noexcept
{
    return lhs.GetAsStringView().compare(rhs.GetAsStringView()) < 0;
}

}  // namespace score::string_manipulation
