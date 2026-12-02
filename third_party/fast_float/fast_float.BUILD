# *******************************************************************************
# Copyright (c) 2026 Contributors to the Eclipse Foundation
#
# See the NOTICE file(s) distributed with this work for additional
# information regarding copyright ownership.
#
# This program and the accompanying materials are made available under the
# terms of the Apache License Version 2.0 which is available at
# https://www.apache.org/licenses/LICENSE-2.0
#
# SPDX-License-Identifier: Apache-2.0
# *******************************************************************************

load("@rules_cc//cc:defs.bzl", "cc_library")

# fast_float is available under Apache-2.0, MIT or BSL-1.0, see LICENSE-APACHE, LICENSE-MIT and LICENSE-BOOST.
cc_library(
    name = "fast_float",
    hdrs = glob(["include/fast_float/*.h"]),
    strip_include_prefix = "include",
    visibility = ["@score_baselibs//score/json/internal/parser/vajson:__pkg__"],
)

exports_files([
    "LICENSE-APACHE",
    "LICENSE-BOOST",
    "LICENSE-MIT",
])
