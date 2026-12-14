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

"""
Rule for creating a QEMU user-mode emulation wrapper script.

QEMU user-mode emulation allows running Linux executables compiled for one CPU
architecture on a host with a different CPU architecture (e.g. running aarch64
binaries on an x86_64 host). The generated script is intended to be used with
Bazel's --run_under flag to transparently execute cross-compiled test binaries.

The sysroot path is passed to QEMU via the -L flag so that the emulator can
locate the target architecture's shared libraries at runtime.

The emulator is provided by the rules_qemu user-mode toolchain.
"""

load("@rules_cc//cc/common:cc_common.bzl", "cc_common")

_QEMU_USER_TOOLCHAIN_TYPE = Label("@rules_qemu//qemu:toolchain_type")

def _shell_quote(value):
    return "'" + value.replace("'", "'\\''") + "'"

def _qemu_emulator_wrapper_impl(ctx):
    qemu = ctx.toolchains[_QEMU_USER_TOOLCHAIN_TYPE].qemu

    if ctx.attr.sysroot:
        sysroot = ctx.attr.sysroot[DefaultInfo].files.to_list()[0].path
    else:
        cc_toolchain = ctx.attr._cc_toolchain[cc_common.CcToolchainInfo]
        sysroot = cc_toolchain.sysroot

    qemu_runfile = "qemu_toolchain/" + ctx.label.name
    if sysroot.startswith("/"):
        sysroot_expression = _shell_quote(sysroot)
    else:
        sysroot_expression = '"$EXECROOT"/' + _shell_quote(sysroot)

    script = ctx.actions.declare_file(ctx.label.name)
    ctx.actions.write(
        output = script,
        content = """#!/bin/bash
set -euo pipefail
RUNFILES_DIR="${{RUNFILES_DIR:-${{TEST_SRCDIR:-$0.runfiles}}}}"
QEMU="$RUNFILES_DIR/{qemu_runfile}"
if [[ ! -x "$QEMU" ]]; then
    echo "qemu wrapper could not find its QEMU executable at $QEMU" >&2
    exit 127
fi
REAL_SCRIPT="$(readlink -f "$0")"
EXECROOT="${{REAL_SCRIPT%/bazel-out/*}}"
SYSROOT={sysroot_expression}
exec "$QEMU" -L "$SYSROOT" "$@"
""".format(
            qemu_runfile = qemu_runfile,
            sysroot_expression = sysroot_expression,
        ),
        is_executable = True,
    )

    return [
        DefaultInfo(
            executable = script,
            runfiles = ctx.runfiles(root_symlinks = {qemu_runfile: qemu}),
        ),
    ]

qemu_emulator_wrapper = rule(
    implementation = _qemu_emulator_wrapper_impl,
    attrs = {
        "sysroot": attr.label(
            mandatory = False,
            doc = "Label pointing to the sysroot directory that is passed to QEMU. If not provided, uses the CC toolchain's sysroot.",
        ),
        "_cc_toolchain": attr.label(
            default = Label("@bazel_tools//tools/cpp:current_cc_toolchain"),
        ),
    },
    executable = True,
    toolchains = [_QEMU_USER_TOOLCHAIN_TYPE],
    doc = "Generates a wrapper script for running tests under qemu with the correct sysroot.",
)

def qemu_aarch64(name = "qemu_aarch64", sysroot = None, **kwargs):
    """Convenience macro for creating a QEMU aarch64 emulator wrapper.

    Args:
        name: Optional name of the wrapper target.
        sysroot: Optional sysroot label.
        **kwargs: Additional arguments passed to qemu_emulator_wrapper.
    """
    qemu_emulator_wrapper(
        name = name,
        sysroot = sysroot,
        target_compatible_with = [
            "@platforms//cpu:aarch64",
            "@platforms//os:linux",
        ],
        **kwargs
    )
