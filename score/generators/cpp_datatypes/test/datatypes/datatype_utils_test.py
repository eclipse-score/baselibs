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

"""Verify shared datatype registration and dependency traversal."""

import hashlib
import tempfile
import unittest
from pathlib import Path

from score.ecu_model.data_types.common import DataTypeSource
from score.ecu_model.data_types.composite import DataTypeField
from score.ecu_model.data_types.identifier import Identifier, QualifiedName
from score.ecu_model.data_types.primitives import PrimitiveDataType
from score.ecu_model.data_types.struct import StructDataType
from score.ecu_model.data_types.typedef import TypedefDataType
from score.ecu_model.model import ModelRegistry, RegisteredModelElement
from score.generators.cpp_datatypes.datatypes.cpp_model import CppAlias
from score.generators.cpp_datatypes.datatypes.datatype_collector import (
    DatatypeCollector,
)
from score.generators.cpp_datatypes.datatypes.datatype_generator import (
    DatatypeGenerator,
)
from score.generators.cpp_datatypes.datatypes.datatype_utils import DatatypeUtils


class DatatypeUtilsTest(unittest.TestCase):
    """Verify shared datatype registration and dependency traversal."""

    def setUp(self):
        """Isolate model objects registered during each test."""
        ModelRegistry.elements.clear()
        self.addCleanup(ModelRegistry.elements.clear)

    def test_all_supported_primitives_register_without_emitting_headers(self):
        """Primitives have explicit C++ spellings and includes, not standalone headers."""
        scenarios = (
            (PrimitiveDataType.BOOL, "bool", ()),
            (PrimitiveDataType.FLOAT, "float", ()),
            (PrimitiveDataType.DOUBLE, "double", ()),
            (
                PrimitiveDataType.STRING,
                "score::cpp::pmr::string",
                ("<score/string.hpp>",),
            ),
            (PrimitiveDataType.INT8, "std::int8_t", ("<cstdint>",)),
            (PrimitiveDataType.INT16, "std::int16_t", ("<cstdint>",)),
            (PrimitiveDataType.INT32, "std::int32_t", ("<cstdint>",)),
            (PrimitiveDataType.INT64, "std::int64_t", ("<cstdint>",)),
            (PrimitiveDataType.UINT8, "std::uint8_t", ("<cstdint>",)),
            (PrimitiveDataType.UINT16, "std::uint16_t", ("<cstdint>",)),
            (PrimitiveDataType.UINT32, "std::uint32_t", ("<cstdint>",)),
            (PrimitiveDataType.UINT64, "std::uint64_t", ("<cstdint>",)),
        )
        for primitive, spelling, includes in scenarios:
            with self.subTest(primitive=primitive):
                headers = []
                registry = DatatypeUtils.build_type_registry(
                    [primitive, primitive], headers.append
                )
                self.assertEqual(headers, [])
                self.assertEqual(registry.named_types, {})
                self.assertEqual(len(registry.primitive_types), 1)
                self.assertEqual(
                    registry.primitive_types[primitive].cpp_type_name, spelling
                )
                self.assertEqual(
                    registry.primitive_types[primitive].required_includes, includes
                )

    def test_typedef_chain_emits_dependencies_once_before_the_owner(self):
        """Repeated roots and identity-preserving copies reuse dependency headers."""
        target = TypedefDataType(
            name="Text",
            namespace="example",
            source_kind=DataTypeSource.FRANCA,
            data_type=PrimitiveDataType.STRING,
        )
        alias = TypedefDataType(
            name="PublicText",
            namespace="example",
            source_kind=DataTypeSource.FRANCA,
            data_type=target,
        )
        original_model = alias.model_dump()
        copied_alias = alias.model_copy(deep=True)
        self.assertIsNot(copied_alias, alias)
        self.assertEqual(copied_alias.id, alias.id)
        headers = []
        registry = DatatypeUtils.build_type_registry(
            [alias, target, alias, copied_alias], headers.append
        )
        self.assertEqual(
            [header.path for header in headers],
            [
                "datatype_headers/example/Text.h",
                "datatype_headers/example/PublicText.h",
            ],
        )
        self.assertEqual(
            headers[0].declaration, CppAlias("Text", "score::cpp::pmr::string")
        )
        self.assertEqual(headers[0].includes, ("<score/string.hpp>",))
        self.assertEqual(
            headers[1].declaration, CppAlias("PublicText", "::example::Text")
        )
        self.assertEqual(headers[1].includes, ("datatype_headers/example/Text.h",))
        self.assertEqual(
            registry.named_types["example.PublicText"].required_includes,
            ("datatype_headers/example/PublicText.h",),
        )
        type_info = registry.named_types["example.PublicText"]
        self.assertEqual(type_info.source_type_id, alias.id)
        self.assertIs(
            registry.register_named_type(
                "example.PublicText",
                "PublicText",
                ("example",),
                source_type_id=copied_alias.id,
            ),
            type_info,
        )
        self.assertEqual(alias.model_dump(), original_model)

    def test_analysis_only_bases_keep_inherited_member_dependencies(self):
        child = StructDataType(name="Child", source_kind=DataTypeSource.FRANCA)
        base = StructDataType(
            name="Base",
            source_kind=DataTypeSource.FRANCA,
            fields=[DataTypeField(name="child", data_type=child)],
        )
        derived = StructDataType(
            name="Derived", source_kind=DataTypeSource.FRANCA, extends=base
        )
        for emit_base_headers in (False, True):
            with self.subTest(emit_base_headers=emit_base_headers):
                headers = []
                registry = DatatypeUtils.build_type_registry(
                    [derived], headers.append, emit_base_headers=emit_base_headers
                )
                self.assertEqual(
                    [header.declaration.name for header in headers],
                    ["Child", "Base", "Derived"]
                    if emit_base_headers
                    else ["Child", "Derived"],
                )
                self.assertIsNotNone(registry.named_types["Base"].header_model)
                self.assertEqual(
                    registry.named_types["Base"].emit_dt_header, emit_base_headers
                )
                self.assertTrue(registry.named_types["Child"].emit_dt_header)
                self.assertTrue(registry.named_types["Derived"].emit_dt_header)

    def test_analysis_only_base_upgrades_once_when_referenced_directly(self):
        base = StructDataType(name="Base", source_kind=DataTypeSource.FRANCA)
        derived = StructDataType(
            name="Derived", source_kind=DataTypeSource.FRANCA, extends=base
        )
        owner = StructDataType(
            name="Owner",
            source_kind=DataTypeSource.FRANCA,
            fields=[DataTypeField(name="base", data_type=base)],
        )
        alias = TypedefDataType(
            name="Alias", source_kind=DataTypeSource.FRANCA, data_type=base
        )
        for direct_root in (base, owner, alias):
            for roots in (
                [derived, direct_root, base, derived],
                [direct_root, derived, base, direct_root],
            ):
                with self.subTest(
                    direct_root=direct_root.name, roots=[root.name for root in roots]
                ):
                    headers = []
                    registry = DatatypeUtils.build_type_registry(
                        roots, headers.append, emit_base_headers=False
                    )
                    names = [header.declaration.name for header in headers]
                    self.assertEqual(names.count("Base"), 1)
                    self.assertEqual(names.count("Derived"), 1)
                    self.assertIs(
                        next(
                            header
                            for header in headers
                            if header.declaration.name == "Base"
                        ),
                        registry.named_types["Base"].header_model,
                    )
                    self.assertTrue(registry.named_types["Base"].emit_dt_header)
                    if direct_root is not base:
                        self.assertLess(
                            names.index("Base"), names.index(direct_root.name.as_str)
                        )

    def test_typedef_guards_preserve_distinct_paths(self):
        """Distinct path spellings produce readable guards with path-specific digests."""
        datatypes = [
            TypedefDataType(
                name=name,
                namespace=namespace,
                source_kind=DataTypeSource.FRANCA,
                data_type=PrimitiveDataType.UINT8,
            )
            for namespace, name in (
                ("left_right", "Value"),
                ("left", "right_Value"),
                ("foo.bar", "Count"),
                ("foo_bar", "Count"),
                ("Mixed", "Count"),
                ("mixed", "Count"),
            )
        ]
        headers = []

        DatatypeUtils.build_type_registry(datatypes, headers.append)

        self.assertEqual(len(headers), len(datatypes))
        self.assertEqual(len({header.guard for header in headers}), len(headers))
        for header in headers:
            self.assertRegex(header.guard, r"^[A-Z][A-Z0-9_]*_[0-9A-F]{24}_$")
            readable = header.path.replace("/", "_").replace(".", "_").upper()
            digest = (
                hashlib.sha256(header.path.encode("utf-8")).hexdigest()[:24].upper()
            )
            self.assertEqual(header.guard, f"{readable}_{digest}_")
        repeated_headers = []
        DatatypeUtils.build_type_registry(datatypes, repeated_headers.append)
        self.assertEqual(repeated_headers, headers)

    def test_collector_preserves_order_without_filtering_entries(self):
        """Registered datatype entries are passed to lowering in registry order."""
        alias = TypedefDataType(
            name="Count",
            source_kind=DataTypeSource.FRANCA,
            data_type=PrimitiveDataType.UINT8,
        )
        record = StructDataType(
            name="Record", source_kind=DataTypeSource.FRANCA, fields=[]
        )
        selected = DatatypeCollector.collect()
        self.assertEqual(selected, (alias, record))

    def test_unresolved_typedef_target_fails_before_emission(self):
        """Identifier references must be resolved before generation."""
        for target in (
            Identifier("Missing"),
            QualifiedName((Identifier("example"), Identifier("Missing"))),
        ):
            with self.subTest(target=target):
                alias = TypedefDataType(
                    name="Alias", source_kind=DataTypeSource.FRANCA, data_type=target
                )
                with self.assertRaisesRegex(
                    ValueError, "Unresolved datatype reference"
                ):
                    DatatypeUtils.build_type_registry(
                        [alias], lambda header: self.fail("Unexpected header")
                    )

    def test_typedef_self_reference_reports_cycle_before_emission(self):
        """Direct self-reference is rejected by the same traversal as longer cycles."""
        alias = TypedefDataType(
            name="Alias",
            source_kind=DataTypeSource.FRANCA,
            data_type=PrimitiveDataType.UINT8,
        )
        alias.data_type = alias
        with self.assertRaisesRegex(ValueError, "Alias -> Alias"):
            DatatypeUtils.build_type_registry(
                [alias], lambda header: self.fail("Unexpected header")
            )

    def test_typedef_cycle_reports_the_active_dependency_chain(self):
        """A cyclic alias chain never emits a header."""
        first = TypedefDataType(
            name="First",
            source_kind=DataTypeSource.FRANCA,
            data_type=PrimitiveDataType.UINT8,
        )
        second = TypedefDataType(
            name="Second", source_kind=DataTypeSource.FRANCA, data_type=first
        )
        first.data_type = second
        headers = []
        with self.assertRaisesRegex(ValueError, "First -> Second -> First"):
            DatatypeUtils.build_type_registry([first], headers.append)
        self.assertEqual(headers, [])

    def test_case_distinct_names_are_allowed_within_the_same_namespace(self):
        """C++ type names and their generated paths are case-sensitive."""
        first = TypedefDataType(
            name="Count",
            source_kind=DataTypeSource.FRANCA,
            data_type=PrimitiveDataType.UINT8,
        )
        second = TypedefDataType(
            name="count",
            source_kind=DataTypeSource.FRANCA,
            data_type=PrimitiveDataType.UINT8,
        )
        headers = []
        registry = DatatypeUtils.build_type_registry([first, second], headers.append)
        self.assertEqual(
            [header.path for header in headers],
            ["datatype_headers/Count.h", "datatype_headers/count.h"],
        )
        self.assertEqual(registry.named_types["Count"].cpp_type_name, "::Count")
        self.assertEqual(registry.named_types["count"].cpp_type_name, "::count")
        self.assertNotEqual(headers[0].guard, headers[1].guard)

    def test_distinct_ids_with_the_same_name_are_rejected(self):
        """Different datatype identities cannot share one named C++ type."""
        first = TypedefDataType(
            name="Count",
            namespace="example",
            source_kind=DataTypeSource.FRANCA,
            data_type=PrimitiveDataType.UINT8,
        )
        for source_kind in (DataTypeSource.FRANCA, DataTypeSource.CPP_HEADER_FILE):
            with self.subTest(source_kind=source_kind):
                second = TypedefDataType(
                    name="Count",
                    namespace="example",
                    source_kind=source_kind,
                    data_type=PrimitiveDataType.UINT16,
                )
                self.assertNotEqual(first.id, second.id)
                for roots in ([first, second], [second, first]):
                    with self.subTest(
                        roots=[datatype.fully_qualified_name for datatype in roots]
                    ):
                        headers = []
                        with self.assertRaisesRegex(
                            ValueError, "Type name conflict"
                        ) as raised:
                            DatatypeUtils.build_type_registry(roots, headers.append)
                        self.assertIn(str(first.id), str(raised.exception))
                        self.assertIn(str(second.id), str(raised.exception))
                        self.assertEqual(len(headers), 1)
                        self.assertEqual(
                            headers[0].declaration,
                            CppAlias(
                                "Count",
                                "std::uint8_t"
                                if roots[0] is first
                                else "std::uint16_t",
                            ),
                        )

    def test_generator_accepts_empty_datatype_section(self):
        """An empty datatype section returns an empty registry without headers."""
        with tempfile.TemporaryDirectory() as temporary_directory:
            output_dir = Path(temporary_directory) / "out"
            registry = DatatypeGenerator().generate(output_dir)
            self.assertEqual(registry.named_types, {})
            self.assertEqual(registry.primitive_types, {})
            self.assertFalse(output_dir.exists())

    def test_generator_returns_the_registry_used_for_headers(self):
        """Returned type information describes the types written by generation."""
        TypedefDataType(
            name="Count",
            namespace="example",
            source_kind=DataTypeSource.FRANCA,
            data_type=PrimitiveDataType.UINT8,
        )
        with tempfile.TemporaryDirectory() as temporary_directory:
            output_dir = Path(temporary_directory)
            registry = DatatypeGenerator().generate(output_dir)
            type_info = registry.named_types["example.Count"]
            self.assertEqual(type_info.cpp_type_name, "::example::Count")
            self.assertEqual(
                registry.primitive_types[PrimitiveDataType.UINT8].cpp_type_name,
                "std::uint8_t",
            )
            header = output_dir / type_info.required_includes[0]
            self.assertIn(
                "using Count = std::uint8_t;", header.read_text(encoding="utf-8")
            )

    def test_unclassified_elements_are_not_collected_for_generation(self):
        """Elements outside supported registry categories do not reach datatype lowering."""
        element = RegisteredModelElement()
        with tempfile.TemporaryDirectory() as temporary_directory:
            output_dir = Path(temporary_directory) / "out"
            DatatypeGenerator().generate(output_dir)
            self.assertNotIn(element.id, ModelRegistry.get_all_datatypes())
            self.assertFalse(output_dir.exists())

    def test_generator_handles_missing_registry_category_as_empty(self):
        """An absent registry category is treated as an empty datatype set."""
        with tempfile.TemporaryDirectory() as temporary_directory:
            output_dir = Path(temporary_directory) / "out"
            self.assertEqual(DatatypeCollector.collect(), ())
            DatatypeGenerator().generate(output_dir)
            self.assertFalse(output_dir.exists())

    def test_struct_dependency_callback_failure_stops_before_parent_and_later_roots(
        self,
    ):
        """A child must finish output before its parent can notify the caller."""
        child = StructDataType(name="Child", source_kind=DataTypeSource.FRANCA)
        parent = StructDataType(
            name="Parent",
            source_kind=DataTypeSource.FRANCA,
            fields=[DataTypeField(name="child", data_type=child)],
        )
        later = StructDataType(name="Later", source_kind=DataTypeSource.FRANCA)
        headers = []
        failure = RuntimeError("dependency rendering failed")

        def fail_on_dependency(header):
            headers.append(header)
            raise failure

        with self.assertRaises(RuntimeError) as raised:
            DatatypeUtils.build_type_registry([parent, later], fail_on_dependency)

        self.assertIs(raised.exception, failure)
        self.assertEqual(
            [header.path for header in headers], ["datatype_headers/Child.h"]
        )


if __name__ == "__main__":
    unittest.main()
