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

.. document:: Utils Library Requirements
   :id: doc__utils_lib_requirements
   :status: valid
   :version: 4
   :safety: ASIL_B
   :security: YES
   :realizes: wp__requirements_comp[version==1]
   :tags: requirements, utils_library

Functional Requirements
=======================

.. comp_req:: Base64 Encoding
   :id: comp_req__utils__base64_encoding
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid_inspected
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   The Utils component shall provide functions for encoding data to Base64 format.

.. comp_req:: Base64 Decoding
   :id: comp_req__utils__base64_decoding
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid_inspected
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   The Utils component shall provide functions for decoding Base64 data back to its original form.

.. comp_req:: Hexadecimal Encoding
   :id: comp_req__utils__hex_encoding
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   The Utils component shall encode each input byte as exactly two hexadecimal digits in input order, using the caller-selected letter case (lowercase by default).

.. comp_req:: Hexadecimal Encoding Separator
   :id: comp_req__utils__hex_encoding_separator
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   When a separator is supplied, the Utils component shall insert it exactly once between consecutive encoded bytes, with no leading or trailing separator.

.. comp_req:: Hexadecimal Decoding
   :id: comp_req__utils__hex_decoding
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   The Utils component shall decode pairs of hexadecimal digits (accepting uppercase and lowercase letters) into their original byte values in input order.

.. comp_req:: Hexadecimal Decoding Separator
   :id: comp_req__utils__hex_decoding_separator
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   When a separator is supplied for decoding, the Utils component shall accept only text with that separator exactly between consecutive digit pairs.

.. comp_req:: Hexadecimal Invalid Length
   :id: comp_req__utils__hex_invalid_length
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   The Utils component shall return an error when hexadecimal input does not contain complete digit pairs in the specified format.

.. comp_req:: Hexadecimal Invalid Character
   :id: comp_req__utils__hex_invalid_character
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   The Utils component shall return an error when a character in a hexadecimal digit position is not a hexadecimal digit.

.. comp_req:: Hexadecimal Empty Input
   :id: comp_req__utils__hex_empty_input
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   The Utils component shall convert empty input to empty output when encoding or decoding hexadecimal data.

.. comp_req:: Thread-Safe Singleton Instance Creation
   :id: comp_req__utils__threadsafe_singleton
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid_inspected
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   The Utils component shall provide a thread-safe singleton whose instance is created exactly once when accessed concurrently by multiple threads.

.. comp_req:: String Registry
   :id: comp_req__utils__string_registry
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   The Utils component shall provide a string registry that deduplicates strings into a single backing allocation and guarantees stable memory addresses across the registry's lifetime.

.. comp_req:: Registry String View
   :id: comp_req__utils__registry_string_view
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   The Utils component shall provide a Registry_string_view that uses pointer equality and pointer-based hashing to enable O(1) identity comparisons between views originating from the same String_registry.

.. comp_req:: Static Destruction Guard
   :id: comp_req__utils__static_destruction_guard
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__utils_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_utils[version==1]

   The Utils component shall provide a static destruction guard that keeps a guarded object with static storage duration alive until the last guard referencing it is destroyed.

.. needextend:: c.this_doc() and (type == "comp_req" or type == "aou_req")
   :+tags: baselibs, utils
