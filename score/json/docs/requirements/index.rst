..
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

Requirements
############

.. document:: JSON Requirements
   :id: doc__json_requirements
   :status: draft
   :version: 2
   :safety: ASIL_B
   :security: YES
   :realizes: wp__requirements_comp[version==1]

General Requirements
====================

.. comp_req:: JSON Deserialization
   :id: comp_req__json__deserialization
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON-Library shall provide a service to deserialize JSON data according to RFC8259, i.e.
   parse and check for well-formedness.

.. comp_req:: JSON maximum nesting depth
   :id: comp_req__json__maximum_nesting_depth
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]
   :covers: aou_req__json__stack_budget[version==2]

   The JSON parser shall return a parsing error for JSON data that is nested deeper than 64 levels.

.. comp_req:: JSON nesting depth counting
   :id: comp_req__json__nesting_depth_counting
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON parser shall count only the arrays and objects along a root-to-value path, including the root container, as nesting depth.

.. comp_req:: JSON nesting depth limit inclusion
   :id: comp_req__json__nesting_depth_inclusive
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON parser shall accept JSON data whose nesting depth is lower than or equal to 64.

.. comp_req:: JSON nesting depth file parsing
   :id: comp_req__json__nesting_depth_file
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON parser shall apply the maximum nesting depth defined in :need:`comp_req__json__maximum_nesting_depth` to JSON data parsed from files in the same way as to JSON data parsed from buffers.

.. comp_req:: JSON nesting depth independence
   :id: comp_req__json__nesting_depth_independence
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON parser shall not let rejected input affect the nesting depth budget of subsequent parse calls.

.. comp_req:: JSON maximum number of values
   :id: comp_req__json__maximum_value_count
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON parser shall return a parsing error for JSON data that contains more than 1048576 values.

   Note: Every value counts as one, including the root value, arrays and objects; object member names do not count.
   The limit applies to JSON data parsed from files and from buffers.

.. comp_req:: JSON parsing heap consumption
   :id: comp_req__json__parse_heap_bound
   :reqtype: Non-Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]
   :covers: aou_req__json__heap_budget[version==1]

   At any time during a parse call, the JSON parser shall hold at most 256 bytes of heap memory per value of the JSON data, plus 4 bytes per byte of JSON data, plus 128 bytes per byte of the file path, plus 128 KiB.

   Note: The bound includes the returned data model and, for file input, the file content.
   It excludes the bookkeeping overhead of the heap allocator and the memory of the caller's buffer.
   For file input, the bound assumes that the file does not change while it is read.
   With the maximum number of values defined in :need:`comp_req__json__maximum_value_count`, a parse call holds at most 256 MiB plus 128 KiB plus the terms for the JSON data and the file path.

.. comp_req:: JSON Serialization
   :id: comp_req__json__serialization
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON-Library shall provide a service to serialize user format into JSON data according to RFC8259.

.. comp_req:: UTF-8 validation of serialized strings
   :id: comp_req__json__serialization_utf8
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON-Library shall reject serializing a string or an object member name that is not well-formed UTF-8 with an invalid value error.

   Note: Well-formed UTF-8 is defined by RFC 3629.

.. comp_req:: Return data in user format
   :id: comp_req__json__user_format
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON-Library shall return parsed data in a compatible user format.

   Note: The user format shall be a regular type and not defined within the library.

.. comp_req:: Duplicate object member names
   :id: comp_req__json__duplicate_member_names
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   The JSON-Library shall reject JSON data that contains an object with two or more members of the same name
   with a parsing error.

   Note: RFC 8259 recommends unique member names and leaves the handling of duplicates to the implementation.

.. comp_req:: Parsing error reason
   :id: comp_req__json__parsing_error_reason
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   The JSON-Library shall report the reason of a parsing error together with the parsing error.

.. comp_req:: I/O error
   :id: comp_req__json__io_error
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   The JSON-Library shall report a failure to read or write a JSON file as an I/O error.

.. comp_req:: Regular files only
   :id: comp_req__json__regular_file
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   The JSON-Library shall report reading JSON data from a path that does not refer to a regular file as an I/O error.

.. comp_req:: Failing field of a deserialization error
   :id: comp_req__json__deserialization_error_field
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   When converting JSON data into a user type fails, the JSON-Library shall report the name of the innermost field
   that failed together with the error.

.. comp_req:: Null into an empty optional value
   :id: comp_req__json__null_to_empty_optional
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   When converting a JSON null value into an optional value, the JSON-Library shall return an empty optional value.

.. comp_req:: Maximum file size
   :id: comp_req__json__max_file_size
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   The JSON-Library shall report reading JSON data from a file larger than 64 MiB as an I/O error.

User friendly API for information exchange
==========================================

.. comp_req:: Support for programming language idioms
   :id: comp_req__json__lang_idioms
   :reqtype: Non-Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   The public API shall support the idioms of the programming language it is written in.

.. comp_req:: Use programming language infrastructure
   :id: comp_req__json__lang_infra
   :reqtype: Non-Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   The public API shall use core infrastructure of its programming language and accompanying standard libraries,
   whenever possible and meaningful.

   Note: This includes error handling.

.. comp_req:: Enforce strict type compatibility
   :id: comp_req__json__type_compatibility
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   The public API shall enforce strict type compatibility. When a user requests a value, the API shall
   validate that the requested return type is compatible with the type and value of the stored JSON data.

   Note: This includes checking if the stored value exceeds the range of the expected type.

.. comp_req:: Out-of-range error
   :id: comp_req__json__out_of_range_error
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   When a user requests a number as a type whose range does not include the number, the public API shall report an
   out-of-range error.

.. comp_req:: Integral number conversion
   :id: comp_req__json__integral_number_conversion
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   When a user requests a number without fractional part as an integer type whose range includes the number, the public API shall return the number.

.. comp_req:: Fractional number as integer
   :id: comp_req__json__fractional_number_error
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   When a user requests a number with a fractional part as an integer type whose range includes the number, the public API shall report a wrong-type error.

.. comp_req:: Inexact integer as floating-point type
   :id: comp_req__json__inexact_integer_error
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   When a user requests an integer number as a floating-point type that cannot represent the number exactly, the public API shall report a wrong-type error.

   Note: A number is an integer number if it is constructed from an integer type, or parsed from a JSON number without fraction and exponent that lies within the range of a signed or unsigned 64-bit integer.
   Every other number is a floating-point number.

.. comp_req:: Floating-point number as float
   :id: comp_req__json__float_rounding
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   When a user requests a floating-point number within the range of float as float, the public API shall return the number rounded to the nearest float value.

   Note: :need:`comp_req__json__inexact_integer_error` defines floating-point numbers.
   A floating-point number without fractional part can be serialized without fraction and exponent and is then parsed as an integer number, to which :need:`comp_req__json__inexact_integer_error` applies.

.. comp_req:: Number equality
   :id: comp_req__json__number_equality
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   The public API shall consider two numbers equal if and only if they have the same mathematical value.

   Note: NaN is not equal to any number, including itself.
   Positive and negative zero are equal.

   Note: Equal numbers can convert to different results, see :need:`comp_req__json__inexact_integer_error` and :need:`comp_req__json__float_rounding`.

.. comp_req:: Number storage representation
   :id: comp_req__json__number_storage
   :reqtype: Interface
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json_wrapper[version==1]

   When a user visits a number, the public API shall pass a non-negative integer number as an unsigned 64-bit integer, a negative integer number as a signed 64-bit integer and a floating-point number as an IEEE 754 double-precision value.

   Note: :need:`comp_req__json__inexact_integer_error` defines integer and floating-point numbers.

Full testability for the user facing API
========================================

.. comp_req:: Fully testable public API
   :id: comp_req__json__full_testability
   :reqtype: Non-Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The public API of the library shall support dependency injection with test doubles.

   Note: This enables full testability of the user code.

Safety Impact
=============

.. comp_req:: JSON library ASIL level
   :id: comp_req__json__asil
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON library shall be ASIL-B compliant.

.. _json_aou_requirements:

AoU Requirements
=================
.. aou_req:: JSON stack budget
   :id: aou_req__json__stack_budget
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 2

   The system integrator shall validate the maximum nesting depth defined in :need:`comp_req__json__maximum_nesting_depth` against the available thread stack for parsing cleanup, destruction, cloning, comparison and serialization on the deployed platform and toolchain.

   Note: The maximum nesting depth is not a platform-qualified stack bound.
   The system integrator shall bound manually constructed or subsequently modified trees to a depth validated for these operations.
   Document size, container width and heap consumption are outside this assumption.

.. aou_req:: JSON heap budget
   :id: aou_req__json__heap_budget
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   The system integrator shall provide, for each concurrent parse call, the heap memory defined in :need:`comp_req__json__parse_heap_bound` plus the bookkeeping overhead of the heap allocator on the deployed platform.

   Note: A parse call terminates the process if a heap allocation fails.
   The system integrator can derive the budget from the maximum number of values, the maximum size of the JSON data and the maximum length of the file path of the application.
   For file input, the limits defined in :need:`comp_req__json__maximum_value_count` and :need:`comp_req__json__max_file_size` bound the number of values and the size of the JSON data.
   For buffer input, no size limit applies, so the budget requires an application-specific maximum buffer size.

.. aou_req:: C numeric locale
   :id: aou_req__json__numeric_locale
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   The integrator shall ensure that the process numeric locale is the C locale while parsing JSON floating-point numbers.

.. aou_req:: JSON data integrity
   :id: aou_req__json__data_integrity
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   The user shall provide a string as input which is not corrupted due to HW or QM SW errors.

   Note: This could be achieved by using a safe read-only filesystem for JSON file storage or a checksum protection on the JSON file content.

.. aou_req:: Access control
   :id: aou_req__json__access_control
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   The user shall ensure access control and manipulation prevention on the JSON files.

   Note: This can be done by the hosting process and system configuration (e.g. by using dm-verity).

.. aou_req:: Safe external libraries
   :id: aou_req__json__external_libraries
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   The integrator shall provide every library that the JSON library uses and that is not part of score_baselibs,
   including the C++ standard library, at least at the integrity level ASIL_B.

.. needextend:: c.this_doc() and (type == "comp_req" or type == "aou_req")
   :+tags: baselibs

.. needextend:: c.this_doc() and (type == "comp_req" or type == "aou_req")
   :+tags: json
