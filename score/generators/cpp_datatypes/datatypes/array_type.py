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

"""Build fixed/dynamic array aliases and anonymous array usage expressions."""

from collections.abc import Mapping

from score.ecu_model.data_types.array import ArrayDataType
from score.ecu_model.data_types.enum import EnumDataType
from score.ecu_model.data_types.primitives import PrimitiveDataType
from score.ecu_model.data_types.struct import StructDataType
from score.ecu_model.data_types.typedef import TypedefDataType
from score.ecu_model.data_types.union import UnionDataType
from score.generators.cpp_datatypes.common.array_bounds import effective_bounds
from score.generators.cpp_datatypes.common.common_utils import (
    generate_header_file_guard,
)
from score.generators.cpp_datatypes.datatypes.cpp_model import CppAlias, CppHeaderModel
from score.generators.cpp_datatypes.datatypes.cpp_type_registry import (
    CppTypeInfo,
    CppTypeRegistry,
)
from score.generators.cpp_datatypes.datatypes.primitive_type import register_primitive


def get_array_type_info(
    datatype: ArrayDataType,
    registry: CppTypeRegistry,
    deployment_properties: Mapping[str, object] | None = None,
    context: str | None = None,
) -> CppTypeInfo:
    """Return C++ type information for a named or inline array."""
    if datatype.is_inline:
        if deployment_properties is None:
            raise NotImplementedError("Inline arrays require field deployment context")
        return _build_array_expression(
            datatype, registry, deployment_properties, context or "<inline array>"
        )
    return registry.named_types[datatype.fully_qualified_name]


def _build_array_expression(
    datatype: ArrayDataType,
    registry: CppTypeRegistry,
    deployment_properties: Mapping[str, object],
    context: str,
) -> CppTypeInfo:
    """Resolve bounds using the explicitly supplied deployment scope.

    Both fixed and dynamic arrays select static_vector with the effective maximum
    capacity, including zero. Minimum and exact sizes are not enforced.
    """
    minimum, maximum = effective_bounds(datatype, deployment_properties, context)
    element = datatype.data_type
    if isinstance(element, PrimitiveDataType):
        element_info = register_primitive(element, registry)
    elif isinstance(element, ArrayDataType):
        element_info = get_array_type_info(element, registry)
    elif isinstance(
        element, (EnumDataType, StructDataType, TypedefDataType, UnionDataType)
    ):
        element_info = registry.named_types[element.fully_qualified_name]
    else:
        raise NotImplementedError(f"Unsupported array element type: {element}")
    # TODO: Use a dedicated fixed-array mapping once serialization supports it.
    # is_fixed = minimum == maximum and maximum > 0
    # if is_fixed:
    #     container = "score::cpp::static_vector"
    # else:
    #     container = "score::cpp::static_vector"
    container = "score::cpp::static_vector"
    return CppTypeInfo(
        source_type_name="",
        cpp_type_name=f"{container}<{element_info.cpp_type_name}, {maximum}>",
        required_includes=tuple(
            sorted({"<score/static_vector.hpp>", *element_info.required_includes})
        ),
    )


def build_array_header(
    datatype: ArrayDataType, registry: CppTypeRegistry
) -> CppHeaderModel:
    """Register a named array alias after its element dependencies complete."""
    if datatype.is_inline or datatype.name is None:
        raise ValueError("Only named arrays have independent headers")
    expression = _build_array_expression(
        datatype,
        registry,
        datatype.deployment_properties,
        datatype.fully_qualified_name,
    )
    name = datatype.name.as_str
    namespaces = tuple(segment.as_str for segment in datatype.namespace)
    type_info = registry.register_named_type(
        datatype.fully_qualified_name, name, namespaces, source_type_id=datatype.id
    )
    path = type_info.required_includes[0]
    header = CppHeaderModel(
        path=path,
        guard=generate_header_file_guard(path),
        namespaces=namespaces,
        includes=expression.required_includes,
        declaration=CppAlias(name, expression.cpp_type_name),
    )
    return header
