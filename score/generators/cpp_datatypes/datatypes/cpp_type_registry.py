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

"""Generation-local C++ type identities and usage information."""

from dataclasses import dataclass, field
from uuid import UUID

from score.ecu_model.data_types.primitives import PrimitiveDataType
from score.generators.cpp_datatypes.datatypes.cpp_model import CppHeaderModel


@dataclass
class CppTypeInfo:
    """C++ identity, cached declaration and monotonic header-output state."""

    source_type_name: str
    cpp_type_name: str
    required_includes: tuple[str, ...]
    header_model: CppHeaderModel | None = None
    emit_dt_header: bool = False
    source_type_id: UUID | None = None


@dataclass
class CppTypeRegistry:
    """Keep named and primitive identities distinct within one generation."""

    named_types: dict[str, CppTypeInfo] = field(default_factory=dict)
    primitive_types: dict[PrimitiveDataType, CppTypeInfo] = field(default_factory=dict)
    _cpp_types: dict[str, CppTypeInfo] = field(default_factory=dict, repr=False)

    def register_named_type(
        self,
        source_type_name: str,
        name: str,
        namespaces: tuple[str, ...],
        *,
        source_type_id: UUID,
    ) -> CppTypeInfo:
        """Reuse identical datatype identities and reject distinct identities sharing a name."""
        cpp_namespace = "::" + "::".join(namespaces) if namespaces else ""
        cpp_type_name = f"{cpp_namespace}::{name}"
        existing = self.named_types.get(source_type_name) or self._cpp_types.get(
            cpp_type_name
        )
        if existing is not None:
            if existing.source_type_id != source_type_id:
                raise ValueError(
                    f"Type name conflict: {existing.source_type_name} ({existing.source_type_id}), "
                    f"{source_type_name} ({source_type_id})"
                )
            self.named_types[source_type_name] = existing
            return existing
        path = "/".join(("datatype_headers", *namespaces, name + ".h"))
        type_info = CppTypeInfo(
            source_type_name, cpp_type_name, (path,), source_type_id=source_type_id
        )
        self.named_types[source_type_name] = type_info
        self._cpp_types[cpp_type_name] = type_info
        return type_info
