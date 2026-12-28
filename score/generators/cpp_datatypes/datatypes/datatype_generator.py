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

"""Generate C++ datatype headers below the shared output root."""

import argparse
from pathlib import Path

from score.ecu_model.model import ModelRegistry
from score.generators.cpp_datatypes.common.output_writer import OutputWriter
from score.generators.cpp_datatypes.datatypes.cpp_model import CppHeaderModel
from score.generators.cpp_datatypes.datatypes.cpp_type_registry import CppTypeRegistry
from score.generators.cpp_datatypes.datatypes.datatype_collector import (
    DatatypeCollector,
)
from score.generators.cpp_datatypes.datatypes.datatype_utils import DatatypeUtils
from score.generators.cpp_datatypes.datatypes.header_renderer import HeaderRenderer


class DatatypeGenerator:
    """Collect input types and immediately render and write each completed header."""

    def generate(self, output_dir: Path) -> CppTypeRegistry:
        """Generate supported types from the registry's datatype category."""
        selected = DatatypeCollector.collect()
        renderer = HeaderRenderer()
        writer = OutputWriter(output_dir)

        def on_header_ready(header: CppHeaderModel) -> None:
            writer.write(header.path, renderer.render(header))

        return DatatypeUtils.build_type_registry(selected, on_header_ready)


def main() -> None:
    """Load a trusted model and generate its datatype headers."""
    argument_parser = argparse.ArgumentParser(description=__doc__)
    argument_parser.add_argument("--input", type=Path, required=True)
    argument_parser.add_argument("--output-dir", type=Path, required=True)
    argument_parser.add_argument("--validate-model", action="store_true")
    arguments = argument_parser.parse_args()
    ModelRegistry.deserialize(
        arguments.input.read_bytes(), validate_model=arguments.validate_model
    )
    arguments.output_dir.mkdir(parents=True, exist_ok=True)
    try:
        DatatypeGenerator().generate(arguments.output_dir)
    except Exception as error:
        raise RuntimeError("DatatypeGenerator generation failed") from error


if __name__ == "__main__":
    main()
