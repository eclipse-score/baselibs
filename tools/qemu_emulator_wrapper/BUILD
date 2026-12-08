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

exports_files(
    ["qemu.bzl"],
    visibility = ["//:__pkg__"],
)

cc_binary(
    name = "qemu_wrapper_smoke_binary",
    testonly = True,
    srcs = ["qemu_wrapper_smoke_binary.cpp"],
)

# The host-side harness launches QEMU itself instead of inheriting --run_under.
sh_test(
    name = "qemu_wrapper_smoke_test",
    srcs = ["qemu_wrapper_smoke_test.sh"],
    data = [
        ":qemu_wrapper_smoke_binary",
        "//:qemu_aarch64",
    ],
    env = {
        "QEMU_WRAPPER_RUNFILE": "$(rootpath //:qemu_aarch64)",
        "SMOKE_BINARY_RUNFILE": "$(rootpath :qemu_wrapper_smoke_binary)",
    },
    tags = ["manual"],
)
