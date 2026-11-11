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
   :version: 1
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

.. comp_req:: JSON nesting depth
   :id: comp_req__json__nesting_depth
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]
   :covers: aou_req__json__stack_budget[version==1]

   The JSON parser shall return a parsing error for JSON data that exceeds the configured maximum nesting depth.

.. comp_req:: JSON nesting depth configuration
   :id: comp_req__json__nesting_depth_configuration
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON parser shall support an immutable maximum nesting depth that is configured per parser instance.

.. comp_req:: JSON default nesting depth
   :id: comp_req__json__nesting_depth_default
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON parser shall use a maximum nesting depth of 64 when none is configured.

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

   The JSON parser shall accept JSON data whose nesting depth equals the configured maximum nesting depth.

.. comp_req:: JSON zero nesting depth
   :id: comp_req__json__nesting_depth_zero
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON parser shall treat a configured maximum nesting depth of zero as permitting only scalar roots, not unlimited nesting.

.. comp_req:: JSON nesting depth file parsing
   :id: comp_req__json__nesting_depth_file
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON parser shall apply the configured maximum nesting depth to JSON data parsed from files in the same way as to JSON data parsed from buffers.

.. comp_req:: JSON nesting depth independence
   :id: comp_req__json__nesting_depth_independence
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON parser shall not let rejected input affect the nesting depth budget of subsequent parse calls or of other parser instances.

.. comp_req:: JSON literal nesting depth
   :id: comp_req__json__nesting_depth_literal
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_json[version==2]

   The JSON literal shall use the default maximum nesting depth and terminate on a parsing error like any other parsing failure.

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

AoU Requirements
=================
.. aou_req:: JSON stack budget
   :id: aou_req__json__stack_budget
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   The integrator shall validate the chosen maximum nesting depth, including the default, against the available thread stack for parsing cleanup, destruction, cloning, comparison and serialization on the deployed platform and toolchain.

   Note: The default is not a platform-qualified stack bound.
   The parser limit does not constrain manually constructed or subsequently modified trees, document size, container width or heap consumption.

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

.. needextend:: c.this_doc() and (type == "comp_req" or type == "aou_req")
   :+tags: baselibs

.. needextend:: c.this_doc() and (type == "comp_req" or type == "aou_req")
   :+tags: json
