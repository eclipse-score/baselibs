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

"""Linux-compatible Python rules for ECU model C++ datatype header generator."""

load("@rules_python//python:defs.bzl", _py_binary = "py_binary", _py_library = "py_library", _py_test = "py_test")

def py_binary(name, **kwargs):
    """Declare a Python tool compatible with Linux target platforms."""
    _py_binary(
        name = name,
        target_compatible_with = ["@platforms//os:linux"] + kwargs.pop("target_compatible_with", []),
        **kwargs
    )

def py_library(name, **kwargs):
    """Declare a Python library compatible with Linux target platforms."""
    _py_library(
        name = name,
        target_compatible_with = ["@platforms//os:linux"] + kwargs.pop("target_compatible_with", []),
        **kwargs
    )

def py_test(name, **kwargs):
    """Declare a Python test compatible with Linux x86_64 target platforms."""
    _py_test(
        name = name,
        target_compatible_with = [
            "@platforms//cpu:x86_64",
            "@platforms//os:linux",
        ] + kwargs.pop("target_compatible_with", []),
        **kwargs
    )
