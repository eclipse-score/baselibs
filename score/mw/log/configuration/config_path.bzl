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

def _config_path_impl(ctx):
    encoded_path = json.encode(ctx.build_setting_value)
    if "\\u00" in encoded_path.replace("\\\\", ""):
        fail("{} cannot contain control characters".format(ctx.label.name))

    header = ctx.actions.declare_file(ctx.label.name + ".h")
    guard = "SCORE_MW_LOG_CONFIGURATION_{}_H".format(ctx.label.name.upper())
    ctx.actions.write(
        output = header,
        content = """\
#ifndef {guard}
#define {guard}

#include "score/language/safecpp/string_view/zstring_view.h"

namespace {{
constexpr score::safecpp::zstring_view {constant}{{{path}}};
}}

#endif  // {guard}
""".format(guard = guard, constant = ctx.attr.constant_name, path = encoded_path),
    )
    return [DefaultInfo(files = depset([header]))]

config_path_flag = rule(
    implementation = _config_path_impl,
    attrs = {"constant_name": attr.string(mandatory = True)},
    build_setting = config.string(flag = True),
)
