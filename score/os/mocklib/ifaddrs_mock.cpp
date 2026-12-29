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
#include "score/os/mocklib/ifaddrs_mock.h"

#include <netinet/in.h>

namespace score::os
{
IfaddrsMock::IfaddrsMock() : ifaddrs_list_(nullptr)
{
    ON_CALL(*this, getifaddrs()).WillByDefault(testing::Invoke(this, &IfaddrsMock::GetIfaddrsList));
}

IfaddrsMock::~IfaddrsMock() = default;

void IfaddrsMock::AddIfaddrsListEntry(const std::string& name,
                                      std::uint32_t address,
                                      bool should_add_netmask,
                                      std::uint32_t netmask,
                                      std::uint16_t family_addr)
{
    Entry& entry = entries_.emplace_back();
    entry.name = name;
    entry.ifa.ifa_name = entry.name.data();

    sockaddr_in sockaddr_in_aux{};
    sockaddr_in_aux.sin_family = static_cast<sa_family_t>(family_addr);
    sockaddr_in_aux.sin_addr = in_addr{address};
    sockaddr_in_aux.sin_port = 0;

    entry.address = sockaddr_in_aux;
    entry.ifa.ifa_addr = reinterpret_cast<sockaddr*>(&entry.address);

    if (should_add_netmask)
    {
        sockaddr_in_aux.sin_addr = in_addr{netmask};
        entry.netmask = sockaddr_in_aux;
        entry.ifa.ifa_netmask = reinterpret_cast<sockaddr*>(&entry.netmask);
    }
    ifaddrs* const new_ifa = &entry.ifa;
    if (ifaddrs_list_ == nullptr)
    {
        ifaddrs_list_ = new_ifa;
    }
    else
    {
        auto ifa = ifaddrs_list_;
        while (ifa->ifa_next != nullptr)
        {
            ifa = ifa->ifa_next;
        }
        ifa->ifa_next = new_ifa;
    }
}

score::cpp::expected<ifaddrs*, Error> IfaddrsMock::GetIfaddrsList() const noexcept
{
    return ifaddrs_list_;
}
}  // namespace score::os
