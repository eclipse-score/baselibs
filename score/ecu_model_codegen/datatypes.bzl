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

"""Generate ECU-model datatype headers and expose them to C++ consumers."""

load("@rules_cc//cc:defs.bzl", "CcInfo", "cc_library")
load("@rules_cc//cc/common:cc_common.bzl", "cc_common")

def _datatype_headers_impl(ctx):
    artifacts = ctx.actions.declare_directory(ctx.label.name + "_out")
    args = ctx.actions.args()
    args.add("--input", ctx.file.model)
    args.add("--output-dir", artifacts.path)
    if ctx.attr.validate_model:
        args.add("--validate-model")
    ctx.actions.run(
        executable = ctx.attr._runner[DefaultInfo].files_to_run,
        inputs = [ctx.file.model],
        outputs = [artifacts],
        arguments = [args],
        mnemonic = "GenerateScoreEcuModelArtifacts",
        progress_message = "Generate datatype headers for {}".format(ctx.label),
    )
    headers = depset([artifacts])
    return [
        DefaultInfo(files = headers),
        CcInfo(compilation_context = cc_common.create_compilation_context(
            headers = headers,
            system_includes = depset([artifacts.path]),
        )),
    ]

datatype_headers = rule(
    implementation = _datatype_headers_impl,
    doc = "Generate datatype headers from a final model pickle.",
    attrs = {
        "model": attr.label(
            mandatory = True,
            allow_single_file = [".pkl"],
        ),
        "validate_model": attr.bool(default = False),
        "_runner": attr.label(
            default = Label("//score/ecu_model_codegen:datatype_generator"),
            cfg = "exec",
            executable = True,
        ),
    },
)

def cc_datatype_library(name, artifacts, **kwargs):
    """Expose generated datatype headers to transitive C++ consumers.

    Args:
        name: Name of the header-only C++ library.
        artifacts: Label of a datatype_headers target supplying generated headers.
        **kwargs: Additional cc_library attributes, including deps and visibility.
    """
    cc_library(
        name = name,
        deps = [
            artifacts,
            Label("//score/language/futurecpp"),
        ] + kwargs.pop("deps", []),
        **kwargs
    )
