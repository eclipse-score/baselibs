..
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

.. document:: VaJson Requirements
    :id: doc__vajson_requirements
    :status: draft
    :version: 2
    :safety: ASIL_B
    :security: YES
    :realizes: wp__requirements_comp[version==1]

Requirements
============

VaJson implements the following generic JSON module requirements:

* :need:`comp_req__json__deserialization`
* :need:`comp_req__json__user_format`

In addition, the following VaJson-specific requirements apply:

.. comp_req:: Rejection of malformed JSON
   :id: comp_req__vajson__validation
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 3
   :satisfied_by: comp__baselibs_vajson[version==1]

   VaJson shall reject malformed JSON data with an error that identifies the data as invalid JSON.

   Note: JSON data is malformed if it does not conform to RFC 8259 extended by hexadecimal integers.

.. comp_req:: JSON Deserialization RFC extension hexadecimal integers
   :id: comp_req__vajson__hex_integers
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_vajson[version==1]

   VaJson shall accept a number of the form ``[ "-" ] "0" ( "x" / "X" ) 1*HEXDIG`` (ABNF) as a hexadecimal integer
   if its value is representable as a 64-bit signed or unsigned integer.
   This behavior extends RFC 8259.

.. comp_req:: JSON Deserialization number grammar
   :id: comp_req__vajson__number_grammar
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_vajson[version==1]

   VaJson shall reject a number that matches neither the RFC 8259 number grammar nor the hexadecimal integer extension
   as malformed JSON.

.. comp_req:: Unicode Support
   :id: comp_req__vajson__unicode
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 2
   :satisfied_by: comp__baselibs_vajson[version==1]

   VaJson shall encode and decode UTF-8 encoded strings, including the escape sequences defined by RFC 8259.

.. comp_req:: UTF-8 validation of parsed strings
   :id: comp_req__vajson__utf8_validation
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_vajson[version==1]

   VaJson shall reject a string or an object member name that is not well-formed UTF-8 as malformed JSON.

   Note: Well-formed UTF-8 is defined by RFC 3629.
   It excludes overlong encodings, encoded surrogates, truncated sequences and code points above U+10FFFF.

Safety Impact
=============

.. comp_req:: VaJson library ASIL level
   :id: comp_req__vajson__asil
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__json_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_vajson[version==1]

   VaJson shall be ASIL-B compliant.