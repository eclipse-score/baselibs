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

#include <cstdlib>
#include <iostream>
#include <string_view>

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "expected 1 argument, got " << (argc - 1) << '\n';
        return EXIT_FAILURE;
    }

    constexpr std::string_view expected{"hello world"};
    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic): argc confirms argv[1] exists.
    const std::string_view actual{argv[1]};
    if (actual != expected)
    {
        std::cerr << "expected \"" << expected << "\", got \"" << actual << "\"\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
