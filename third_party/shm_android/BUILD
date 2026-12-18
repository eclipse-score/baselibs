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
# Android implementation of POSIX shared memory (shm_open / shm_unlink)
# Android bionic does not provide these functions. This library implements
# them using files in /dev/shm (tmpfs) on the Android GVM vendor partition.

cc_library(
    name = "shm_android",
    srcs = ["shm_android.c"],
    hdrs = ["shm_android.h"],
    copts = ["-std=c11"],
    target_compatible_with = [
        "@platforms//os:android",
        "@platforms//cpu:aarch64",
    ],
    visibility = ["//visibility:public"],
)
