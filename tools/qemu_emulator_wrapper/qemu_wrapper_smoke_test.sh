#!/usr/bin/env bash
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

set -euo pipefail

: "${RUNFILES_DIR:?RUNFILES_DIR must be set by Bazel}"
: "${TEST_WORKSPACE:?TEST_WORKSPACE must be set by Bazel}"

qemu_wrapper="${RUNFILES_DIR}/${TEST_WORKSPACE}/${QEMU_WRAPPER_RUNFILE}"
smoke_binary="${RUNFILES_DIR}/${TEST_WORKSPACE}/${SMOKE_BINARY_RUNFILE}"

cd /tmp
"$qemu_wrapper" "$smoke_binary" "argument with spaces"
