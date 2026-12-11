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

# Prototype: baselibs as dependable element of rules_score with requirements read from
# Sphinx-Needs (*_spn macros) instead of TRLC. Currently one component.
# Kept out of //score/...: score_tooling is a dev dependency and //score/... is built for QNX.

load(
    "@score_tooling//bazel/rules/rules_score:rules_score.bzl",
    "architectural_design",
    "assumed_system_requirements_spn",
    "component",
    "component_requirements_spn",
    "dependable_element",
    "feature_requirements_spn",
    "unit",
    "unit_design",
)

# Targets of the feat_req derived_from links; without them the feat_req items carry
# unknown tracing targets. Holds all platform stkh_req, not only the baselibs ones.
assumed_system_requirements_spn(
    name = "assumed_system_requirements",
    needs = ["@score_platform//:needs_json_file"],
)

feature_requirements_spn(
    name = "feature_requirements",
    feat_id = "feat__baselibs",
    needs = ["@score_platform//:needs_json_file"],
    deps = [":assumed_system_requirements"],
)

# The project-wide needs.json of //:docs holds the component requirements of all bundles.
component_requirements_spn(
    name = "bitmanipulation_requirements",
    comp_id = "comp__baselibs_bit_manipulation",
    needs = ["//:needs_json_file"],
)

unit_design(
    name = "bit_manipulation_design",
    static = ["//score/bitmanipulation:docs/architecture/bit_manipulation.puml"],
)

unit(
    name = "bit_manipulation_unit",
    design_name = "bit_manipulation",
    tests = ["//score/bitmanipulation:bit_manipulation_test"],
    unit_design = [":bit_manipulation_design"],
    implementation = ["//score/bitmanipulation"],
)

unit_design(
    name = "bitmask_operators_design",
    static = ["//score/bitmanipulation:docs/architecture/bitmask_operators.puml"],
)

unit(
    name = "bitmask_operators_unit",
    design_name = "bitmask_operators",
    tests = ["//score/bitmanipulation:bitmask_operators_test"],
    unit_design = [":bitmask_operators_design"],
    implementation = ["//score/bitmanipulation:bitmask_operators"],
)

component(
    name = "bitmanipulation",
    components = [
        ":bit_manipulation_unit",
        ":bitmask_operators_unit",
    ],
    requirements = [
        ":bitmanipulation_requirements",
        ":feature_requirements",
    ],
    tests = [],
)

architectural_design(
    name = "architectural_design",
    dynamic = ["//score/bitmanipulation:docs/architecture/dynamic.puml"],
    # TRLC package of the generated ApiMethod records (public_api.trlc).
    package = "baselibs_api",
    public_api = ["//score/bitmanipulation:docs/architecture/public_api.puml"],
    static = ["//:docs/module/dependable_element.puml"],
)

dependable_element(
    name = "baselibs",
    architectural_design = [":architectural_design"],
    components = [":bitmanipulation"],
    # Requirements traceability only; the safety analysis is not part of this prototype.
    dependability_analysis = [],
    integrity_level = "B",
    # Traceability gaps are reported as warnings while the prototype is incomplete.
    maturity = "development",
    requirements = [":feature_requirements"],
    tests = [],
)
