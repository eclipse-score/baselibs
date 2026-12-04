# *******************************************************************************
# Copyright (c) 2025 Contributors to the Eclipse Foundation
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

"""Compiler warning features for libraries using the safecpp language rules."""

# Owned by @score_cpp_policies. `minimal_warnings` and `warnings_as_errors` are enabled
# globally, so only the opt-in level belongs here.
COMPILER_WARNING_FEATURES = [
    "strict_warnings",
]
