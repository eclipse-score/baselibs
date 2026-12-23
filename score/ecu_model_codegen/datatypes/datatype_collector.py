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

"""Collect the input datatypes selected for C++ generation."""

from score.ecu_model.data_types.common import DataTypeBase
from score.ecu_model.model import ModelRegistry


class DatatypeCollector:
    """Pass the current pickle model's datatype entries to lowering."""

    @staticmethod
    def collect() -> tuple[DataTypeBase, ...]:
        """Collect registered datatype entries."""
        return tuple(ModelRegistry.get_all_datatypes().values())
