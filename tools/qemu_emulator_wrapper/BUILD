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

load("@rules_cc//cc:defs.bzl", "cc_binary")
load("@score_baselibs//score/language/safecpp:toolchain_features.bzl", "COMPILER_WARNING_FEATURES")
load("//tools/qemu_emulator_wrapper:qemu.bzl", "qemu_aarch64")

exports_files(
    ["qemu.bzl"],
    visibility = ["//:__pkg__"],
)

cc_binary(
    name = "qemu_wrapper_smoke_binary",
    testonly = True,
    srcs = ["qemu_wrapper_smoke_binary.cpp"],
    features = COMPILER_WARNING_FEATURES,
)

# The host-side harness launches QEMU itself, so override the configured --run_under.
# Run explicitly with:
# bazelisk test --config=score-linux-aarch64 --run_under=/usr/bin/env //tools/qemu_emulator_wrapper:qemu_wrapper_smoke_test
sh_test(
    name = "qemu_wrapper_smoke_test",
    size = "small",
    timeout = "short",
    srcs = ["qemu_wrapper_smoke_test.sh"],
    data = [
        ":qemu_aarch64",
        ":qemu_wrapper_smoke_binary",
    ],
    env = {
        "QEMU_WRAPPER_RUNFILE": "$(rootpath :qemu_aarch64)",
        "SMOKE_BINARY_RUNFILE": "$(rootpath :qemu_wrapper_smoke_binary)",
    },
    tags = ["manual"],
)

qemu_aarch64(
    visibility = ["//tools/qemu_emulator_wrapper:__pkg__"],
)
