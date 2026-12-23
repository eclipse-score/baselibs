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
   :version: 3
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
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON-Library shall provide a service to deserialize JSON data that conforms to RFC 8259 extended by hexadecimal integers, as defined in :need:`comp_req__json__hex_integers`.

   Note: Other requirements restrict the accepted JSON data, see :need:`comp_req__json__duplicate_member_names`, :need:`comp_req__json__deserialization_utf8`, :need:`comp_req__json__maximum_nesting_depth`, :need:`comp_req__json__maximum_value_count` and :need:`comp_req__json__max_file_size`.
   The parser also rejects numbers outside the supported range.

.. comp_req:: Rejection of malformed JSON
   :id: comp_req__json__malformed_data
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON parser shall return a parsing error for JSON data that does not match the JSON grammar of RFC 8259 extended by hexadecimal integers, as defined in :need:`comp_req__json__hex_integers`.

.. comp_req:: JSON Deserialization RFC extension hexadecimal integers
   :id: comp_req__json__hex_integers
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON parser shall accept a number of the form ``[ "-" ] "0" ( "x" / "X" ) 1*HEXDIG`` (ABNF) as a hexadecimal integer if its value is representable as a 64-bit signed or unsigned integer.

   Note: This behavior extends RFC 8259.

.. comp_req:: Decoding of string escape sequences
   :id: comp_req__json__string_decoding
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON parser shall decode the escape sequences defined by RFC 8259 in strings and object member names into UTF-8.

.. comp_req:: UTF-8 validation of parsed strings
   :id: comp_req__json__deserialization_utf8
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON parser shall return a parsing error for a string or an object member name that does not decode to well-formed UTF-8.

   Note: Well-formed UTF-8 is defined by RFC 3629.
   It excludes overlong encodings, encoded surrogates, truncated sequences and code points above U+10FFFF.
   An unpaired surrogate escape sequence does not decode to well-formed UTF-8.

.. comp_req:: JSON maximum nesting depth
   :id: comp_req__json__maximum_nesting_depth
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==3]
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
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON parser shall count only the arrays and objects along a root-to-value path, including the root container, as nesting depth.

.. comp_req:: JSON nesting depth limit inclusion
   :id: comp_req__json__nesting_depth_inclusive
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON parser shall accept JSON data whose nesting depth is lower than or equal to 64.

.. comp_req:: JSON nesting depth file parsing
   :id: comp_req__json__nesting_depth_file
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON parser shall apply the maximum nesting depth defined in :need:`comp_req__json__maximum_nesting_depth` to JSON data parsed from files in the same way as to JSON data parsed from buffers.

.. comp_req:: JSON nesting depth independence
   :id: comp_req__json__nesting_depth_independence
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON parser shall not let rejected input affect the nesting depth budget of subsequent parse calls.

.. comp_req:: JSON maximum number of values
   :id: comp_req__json__maximum_value_count
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==3]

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
   :satisfied_by: comp__baselibs_json[version==3]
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
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON-Library shall provide a service to serialize user format into JSON data according to RFC8259.

.. comp_req:: UTF-8 validation of serialized strings
   :id: comp_req__json__serialization_utf8
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==3]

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
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON-Library shall return parsed data in a compatible user format.

   Note: The user format shall be a regular type and not defined within the library.

.. comp_req:: Duplicate object member names
   :id: comp_req__json__duplicate_member_names
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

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
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON-Library shall report the reason of a parsing error together with the parsing error.

.. comp_req:: I/O error
   :id: comp_req__json__io_error
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON-Library shall report a failure to read or write a JSON file as an I/O error.

.. comp_req:: Regular files only
   :id: comp_req__json__regular_file
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

   The JSON-Library shall report reading JSON data from a path that does not refer to a regular file as an I/O error.

.. comp_req:: Failing field of a deserialization error
   :id: comp_req__json__deserialization_error_field
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

   When converting JSON data into a user type fails, the JSON-Library shall report the name of the innermost field
   that failed together with the error.

.. comp_req:: Null into an empty optional value
   :id: comp_req__json__null_to_empty_optional
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

   When converting a JSON null value into an optional value, the JSON-Library shall return an empty optional value.

.. comp_req:: Maximum file size
   :id: comp_req__json__max_file_size
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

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
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

   The public API shall support the idioms of the programming language it is written in.

.. comp_req:: Use programming language infrastructure
   :id: comp_req__json__lang_infra
   :reqtype: Non-Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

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
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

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
   :version: 2
   :satisfied_by: comp__baselibs_json[version==3]

   When a user requests a number as a type whose range does not include the number, the public API shall report an
   out-of-range error.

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
   :satisfied_by: comp__baselibs_json[version==3]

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
   :satisfied_by: comp__baselibs_json[version==3]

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
   :version: 2

   The user shall provide JSON data, in a buffer or in a file, which is not corrupted due to HW or QM SW errors.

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
