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

# Toolchains may export LD_LIBRARY_PATH relative to /proc/self/cwd, which breaks once configure runs in the build tmpdir.
if [[ -n "${LD_LIBRARY_PATH:-}" && -n "${EXT_BUILD_ROOT:-}" ]]; then
    export LD_LIBRARY_PATH="${LD_LIBRARY_PATH//\/proc\/self\/cwd/${EXT_BUILD_ROOT}}"
fi

# libtool rejects "-L <dir>" with a space, and a bare -static makes it build only a static libacl.
for flags_var in CFLAGS CPPFLAGS CXXFLAGS LDFLAGS; do
    if [[ -n "${!flags_var:-}" ]]; then
        flags=" ${!flags_var//-L /-L} "
        export "${flags_var}=${flags// -static / }"
    fi
done

# Some toolchains pass -pie in LDFLAGS without compiling PIC, which fails configure's link test.
export CFLAGS="${CFLAGS:-} -fPIC"

if [[ -n "${CC:-}" ]]; then
    LD="$("${CC}" -print-prog-name=ld)"
    export LD
fi
exec "$@"