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

"""Verify struct fields, inheritance, dependencies and rendering."""

import tempfile
import unittest
from pathlib import Path

from score.ecu_model.data_types.common import DataTypeSource
from score.ecu_model.data_types.composite import DataTypeField
from score.ecu_model.data_types.enum import EnumDataType, EnumValue
from score.ecu_model.data_types.identifier import Identifier, QualifiedName
from score.ecu_model.data_types.primitives import PrimitiveDataType
from score.ecu_model.data_types.struct import StructDataType
from score.ecu_model.data_types.typedef import TypedefDataType
from score.ecu_model.model import ModelRegistry
from score.generators.cpp_datatypes.common.output_writer import OutputWriter
from score.generators.cpp_datatypes.datatypes.cpp_model import CppField, CppStruct
from score.generators.cpp_datatypes.datatypes.datatype_generator import (
    DatatypeGenerator,
)
from score.generators.cpp_datatypes.datatypes.datatype_utils import DatatypeUtils
from score.generators.cpp_datatypes.datatypes.header_renderer import HeaderRenderer


class StructTypeTest(unittest.TestCase):
    """Verify struct fields, inheritance, dependencies and rendering."""

    def setUp(self):
        """Isolate model objects registered during each test."""
        ModelRegistry.elements.clear()
        self.addCleanup(ModelRegistry.elements.clear)

    @staticmethod
    def _render_headers(selected_datatypes, output_dir, *, emit_base_headers=True):
        renderer = HeaderRenderer()
        writer = OutputWriter(output_dir)
        return DatatypeUtils.build_type_registry(
            selected_datatypes,
            lambda header: writer.write(header.path, renderer.render(header)),
            emit_base_headers=emit_base_headers,
        )

    def test_struct_preserves_field_order_and_renders_primitive_members(self):
        """Primitive fields use direct types with deduplicated definition includes."""
        record = StructDataType(
            name="Record",
            namespace="example",
            source_kind=DataTypeSource.FRANCA,
            fields=[
                DataTypeField(name="count", data_type=PrimitiveDataType.UINT16),
                DataTypeField(name="enabled", data_type=PrimitiveDataType.BOOL),
                DataTypeField(name="text", data_type=PrimitiveDataType.STRING),
            ],
        )
        original_model = record.model_dump()
        headers = []

        registry = DatatypeUtils.build_type_registry([record], headers.append)

        self.assertEqual(headers[0].includes, ("<cstdint>", "<score/string.hpp>"))
        self.assertEqual(
            headers[0].declaration,
            CppStruct(
                "Record",
                (
                    CppField("count", "std::uint16_t", PrimitiveDataType.UINT16),
                    CppField("enabled", "bool", PrimitiveDataType.BOOL),
                    CppField(
                        "text", "score::cpp::pmr::string", PrimitiveDataType.STRING
                    ),
                ),
            ),
        )
        self.assertIs(registry.named_types["example.Record"].header_model, headers[0])
        self.assertEqual(record.model_dump(), original_model)
        with tempfile.TemporaryDirectory() as temporary_directory:
            output_dir = Path(temporary_directory)
            DatatypeGenerator().generate(output_dir)
            content = (output_dir / "datatype_headers/example/Record.h").read_text(
                encoding="utf-8"
            )
            self.assertIn(
                "struct Record {\n    std::uint16_t count;\n    bool enabled;\n    score::cpp::pmr::string text;\n};",
                content,
            )
            self.assertNotIn("SCORE_STRUCT_VISITABLE", content)
            self.assertNotIn("static_reflection_with_serialization", content)
            self.assertFalse(
                (output_dir / "datatype_visitors/example/Record.h").exists()
            )

    def test_struct_named_fields_share_dependencies_and_render_usage_aliases(self):
        """Nested type references emit once before their owners and retain field order."""
        mode = EnumDataType(
            name="Mode",
            namespace="shared",
            source_kind=DataTypeSource.FRANCA,
            values=[EnumValue(name="Idle", value=0)],
        )
        child = StructDataType(
            name="Child",
            namespace="shared",
            source_kind=DataTypeSource.FRANCA,
            fields=[DataTypeField(name="mode", data_type=mode)],
        )
        child_alias = TypedefDataType(
            name="ChildAlias",
            namespace="example",
            source_kind=DataTypeSource.FRANCA,
            data_type=child,
        )
        parent = StructDataType(
            name="Parent",
            namespace="example",
            source_kind=DataTypeSource.FRANCA,
            fields=[
                DataTypeField(name="first", data_type=child_alias),
                DataTypeField(name="second", data_type=child),
                DataTypeField(name="third", data_type=child),
                DataTypeField(name="mode", data_type=mode),
            ],
        )
        original_model = parent.model_dump()
        for selected in (
            [parent, child.model_copy(deep=True), mode],
            [mode, child, child_alias, parent],
        ):
            with self.subTest(order=[datatype.name for datatype in selected]):
                headers = []

                registry = DatatypeUtils.build_type_registry(selected, headers.append)

                self.assertEqual(
                    [header.path for header in headers],
                    [
                        "datatype_headers/shared/Mode.h",
                        "datatype_headers/shared/Child.h",
                        "datatype_headers/example/ChildAlias.h",
                        "datatype_headers/example/Parent.h",
                    ],
                )
                self.assertEqual(
                    headers[-1].includes,
                    (
                        "datatype_headers/example/ChildAlias.h",
                        "datatype_headers/shared/Child.h",
                        "datatype_headers/shared/Mode.h",
                    ),
                )
                self.assertEqual(
                    headers[-1].declaration.fields,
                    (
                        CppField("first", "::example::ChildAlias", child_alias),
                        CppField("second", "::shared::Child", child),
                        CppField("third", "::shared::Child", child),
                        CppField("mode", "::shared::Mode", mode),
                    ),
                )
                self.assertIs(
                    registry.named_types["example.Parent"].header_model, headers[-1]
                )
                self.assertEqual(parent.model_dump(), original_model)

        with tempfile.TemporaryDirectory() as temporary_directory:
            output_dir = Path(temporary_directory)

            self._render_headers([parent], output_dir)

            content = (output_dir / "datatype_headers/example/Parent.h").read_text(
                encoding="utf-8"
            )
            self.assertIn("    ::example::ChildAlias first;", content)
            self.assertIn("    ::shared::Child second;", content)
            self.assertIn("    ::shared::Mode mode;", content)
            self.assertEqual(
                content.count('#include "datatype_headers/shared/Child.h"'), 1
            )
            for path in (
                "datatype_headers/example/ChildAlias.h",
                "datatype_headers/shared/Mode.h",
            ):
                dependency_content = (output_dir / path).read_text(encoding="utf-8")
                self.assertNotIn("SCORE_STRUCT_VISITABLE", dependency_content)
                self.assertNotIn(
                    "static_reflection_with_serialization", dependency_content
                )
            self.assertEqual(len(list(output_dir.rglob("*.h"))), 4)
            self.assertFalse((output_dir / "datatype_visitors").exists())

    def test_struct_inheritance_flattens_fields_and_reuses_parent_headers(self):
        """Local fields precede cached ancestors, preserving cross-namespace type dependencies."""
        count = TypedefDataType(
            name="Count",
            namespace="shared",
            source_kind=DataTypeSource.FRANCA,
            data_type=PrimitiveDataType.UINT16,
        )
        mode = EnumDataType(
            name="Mode",
            namespace="shared",
            source_kind=DataTypeSource.FRANCA,
            values=[EnumValue(name="Idle", value=0)],
        )
        ancestor = StructDataType(
            name="Root",
            namespace="base",
            source_kind=DataTypeSource.FRANCA,
            fields=[
                DataTypeField(name="count", data_type=count),
                DataTypeField(name="text", data_type=PrimitiveDataType.STRING),
            ],
        )
        parent = StructDataType(
            name="Middle",
            namespace="base",
            source_kind=DataTypeSource.FRANCA,
            extends=ancestor,
            fields=[DataTypeField(name="mode", data_type=mode)],
        )
        derived = StructDataType(
            name="Record",
            namespace="app",
            source_kind=DataTypeSource.FRANCA,
            extends=parent,
            fields=[
                DataTypeField(name="enabled", data_type=PrimitiveDataType.BOOL),
                DataTypeField(name="other", data_type=count),
            ],
        )
        original_model = derived.model_dump()
        headers = []

        registry = DatatypeUtils.build_type_registry(
            [derived, parent.model_copy(deep=True), ancestor], headers.append
        )

        self.assertEqual(
            [header.path for header in headers],
            [
                "datatype_headers/shared/Count.h",
                "datatype_headers/base/Root.h",
                "datatype_headers/shared/Mode.h",
                "datatype_headers/base/Middle.h",
                "datatype_headers/app/Record.h",
            ],
        )
        self.assertEqual(
            headers[-1].declaration,
            CppStruct(
                "Record",
                (
                    CppField("enabled", "bool", PrimitiveDataType.BOOL),
                    CppField("other", "::shared::Count", count),
                    CppField("mode", "::shared::Mode", mode),
                    CppField("count", "::shared::Count", count),
                    CppField(
                        "text", "score::cpp::pmr::string", PrimitiveDataType.STRING
                    ),
                ),
            ),
        )
        self.assertEqual(
            headers[-1].includes,
            (
                "<score/string.hpp>",
                "datatype_headers/shared/Count.h",
                "datatype_headers/shared/Mode.h",
            ),
        )
        self.assertIs(registry.named_types["app.Record"].header_model, headers[-1])
        self.assertIs(
            headers[-1].declaration.fields[2], headers[-2].declaration.fields[0]
        )
        self.assertIs(
            headers[-1].declaration.fields[3], headers[1].declaration.fields[0]
        )
        self.assertEqual(derived.model_dump(), original_model)

        with tempfile.TemporaryDirectory() as temporary_directory:
            output_dir = Path(temporary_directory)

            self._render_headers([derived], output_dir, emit_base_headers=False)

            content = (output_dir / "datatype_headers/app/Record.h").read_text(
                encoding="utf-8"
            )
            self.assertIn("struct Record {", content)
            self.assertIn("    ::shared::Mode mode;", content)
            self.assertIn("    ::shared::Count count;", content)
            self.assertIn("    score::cpp::pmr::string text;", content)
            self.assertNotIn("datatype_headers/base/Root.h", content)
            self.assertNotIn("datatype_headers/base/Middle.h", content)
            self.assertEqual(len(list(output_dir.rglob("*.h"))), 3)
            self.assertFalse((output_dir / "datatype_headers/base").exists())
            self.assertFalse((output_dir / "datatype_visitors").exists())

    def test_struct_without_local_fields_preserves_inherited_fields_or_remains_empty(
        self,
    ):
        """An empty local declaration may inherit all fields, including an empty field set."""
        for parent_fields in (
            [],
            [DataTypeField(name="text", data_type=PrimitiveDataType.STRING)],
        ):
            with self.subTest(parent_fields=parent_fields):
                parent = StructDataType(
                    name="Parent",
                    source_kind=DataTypeSource.FRANCA,
                    fields=parent_fields,
                )
                derived = StructDataType(
                    name="Derived", source_kind=DataTypeSource.FRANCA, extends=parent
                )
                headers = []

                DatatypeUtils.build_type_registry([derived], headers.append)

                self.assertEqual(
                    [header.path for header in headers],
                    ["datatype_headers/Parent.h", "datatype_headers/Derived.h"],
                )
                self.assertEqual(
                    headers[1].declaration.fields, headers[0].declaration.fields
                )
                self.assertEqual(headers[1].includes, headers[0].includes)

    def test_struct_inherited_field_name_collisions_are_rejected(self):
        """Local fields never overwrite names from a parent or a more distant ancestor."""
        for inherited_from_ancestor in (False, True):
            with self.subTest(inherited_from_ancestor=inherited_from_ancestor):
                ancestor = StructDataType(
                    name="Ancestor",
                    source_kind=DataTypeSource.FRANCA,
                    fields=[
                        DataTypeField(name="count", data_type=PrimitiveDataType.UINT16)
                    ],
                )
                parent = ancestor
                expected_paths = ["datatype_headers/Ancestor.h"]
                if inherited_from_ancestor:
                    parent = StructDataType(
                        name="Parent",
                        source_kind=DataTypeSource.FRANCA,
                        extends=ancestor,
                        fields=[
                            DataTypeField(
                                name="enabled", data_type=PrimitiveDataType.BOOL
                            )
                        ],
                    )
                    expected_paths.append("datatype_headers/Parent.h")
                derived = StructDataType(
                    name="Derived",
                    source_kind=DataTypeSource.FRANCA,
                    extends=parent,
                    fields=[
                        DataTypeField(name="count", data_type=PrimitiveDataType.STRING)
                    ],
                )
                headers = []

                with self.assertRaisesRegex(
                    ValueError, r"Duplicate struct field name: Derived\.count"
                ):
                    DatatypeUtils.build_type_registry([derived], headers.append)

                self.assertEqual([header.path for header in headers], expected_paths)

    def test_struct_inheritance_cycles_fail_before_header_notification(self):
        """UUID traversal rejects direct, indirect, and mixed inheritance/field cycles."""
        for cycle in ("self", "inheritance", "field"):
            with self.subTest(cycle=cycle):
                first = StructDataType(name="First", source_kind=DataTypeSource.FRANCA)
                if cycle == "self":
                    parent = first
                    expected_chain = "First -> First"
                elif cycle == "inheritance":
                    parent = StructDataType(
                        name="Second", source_kind=DataTypeSource.FRANCA, extends=first
                    )
                    expected_chain = "First -> Second -> First"
                else:
                    parent = StructDataType(
                        name="Second",
                        source_kind=DataTypeSource.FRANCA,
                        fields=[DataTypeField(name="first", data_type=first)],
                    )
                    expected_chain = "First -> Second -> First"
                first = first.model_copy(update={"extends": parent})
                headers = []

                with self.assertRaisesRegex(
                    ValueError, "Cyclic datatype dependency detected: " + expected_chain
                ):
                    DatatypeUtils.build_type_registry([first], headers.append)

                self.assertEqual(headers, [])

    def test_struct_cycles_fail_before_header_notification(self):
        """By-value cycles cannot be broken by a struct reference or typedef."""
        for cycle in ("self", "mutual", "typedef"):
            with self.subTest(cycle=cycle):
                first = StructDataType(name="First", source_kind=DataTypeSource.FRANCA)
                if cycle == "self":
                    target = first
                    expected_chain = "First -> First"
                elif cycle == "mutual":
                    target = StructDataType(
                        name="Second",
                        source_kind=DataTypeSource.FRANCA,
                        fields=[DataTypeField(name="first", data_type=first)],
                    )
                    expected_chain = "First -> Second -> First"
                else:
                    target = TypedefDataType(
                        name="Alias", source_kind=DataTypeSource.FRANCA, data_type=first
                    )
                    expected_chain = "First -> Alias -> First"
                first.fields = (DataTypeField(name="next", data_type=target),)
                headers = []

                with self.assertRaisesRegex(
                    ValueError, "Cyclic datatype dependency detected: " + expected_chain
                ):
                    DatatypeUtils.build_type_registry([first], headers.append)

                self.assertEqual(headers, [])

    def test_struct_unresolved_references_fail_before_emission(self):
        """Field and parent references must already be resolved by the importer."""
        for reference in (
            Identifier("Missing"),
            QualifiedName((Identifier("shared"), Identifier("Missing"))),
        ):
            for dependency in (
                {"fields": [DataTypeField(name="value", data_type=reference)]},
                {"extends": reference},
            ):
                with self.subTest(reference=reference, dependency=dependency):
                    record = StructDataType(
                        name="Record", source_kind=DataTypeSource.FRANCA, **dependency
                    )
                    headers = []

                    with self.assertRaisesRegex(
                        ValueError, "Unresolved datatype reference"
                    ):
                        DatatypeUtils.build_type_registry([record], headers.append)

                    self.assertEqual(headers, [])

    def test_struct_missing_name_is_rejected(self):
        """Struct declarations require a name for their generated header."""
        base = StructDataType(name="Base", source_kind=DataTypeSource.FRANCA)
        unnamed = base.model_copy(update={"name": None})
        with self.assertRaisesRegex(ValueError, "Structs require a declared name"):
            DatatypeUtils.build_type_registry(
                [unnamed], lambda header: self.fail("Unexpected header")
            )


if __name__ == "__main__":
    unittest.main()
