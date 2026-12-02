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

# Public access to the JSON schemas of the configuration files consumed by score_baselibs.

filegroup(
    name = "config_schemas_files",
    srcs = [
        "//score/mw/log/configuration:mw_log_class_id_config_schema",
        "//score/mw/log/configuration:mw_log_config_schema",
    ],
    visibility = ["//visibility:private"],
)

alias(
    name = "config_schemas",
    actual = ":config_schemas_files",
    visibility = ["//visibility:public"],
)

alias(
    name = "mw_log_config.schema.json",
    actual = "//score/mw/log/configuration:mw_log_config_schema",
    visibility = ["//visibility:public"],
)

alias(
    name = "mw_log_class_id_config.schema.json",
    actual = "//score/mw/log/configuration:mw_log_class_id_config_schema",
    visibility = ["//visibility:public"],
)
