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

Utils
#####

.. document:: Utils Library
   :id: doc__utils
   :status: draft
   :version: 3
   :safety: ASIL_B
   :security: YES
   :tags: baselibs_utils
   :realizes: wp__cmpt_request[version==1]

.. toctree::
   :hidden:

   requirements/index.rst
   requirements/chklst_req_inspection.rst
   architecture/index.rst
   architecture/chklst_arc_inspection.rst
   safety_analysis/fmea.rst
   safety_analysis/dfa.rst
   detailed_design/chklst_impl_inspection.rst

The Utils component provides general-purpose C++ utilities for S-CORE platform and application developers.
It covers Base64 and hexadecimal encoding and decoding, thread-safe singletons, static destruction ordering guards, and string deduplication with fast view comparisons.


Hexadecimal conversion
======================

Include ``score/utils/hex.h`` and depend on the ``//score/utils:hex`` Bazel target.
Encoding returns lowercase hexadecimal text by default and supports selecting uppercase.
An optional separator character is inserted between bytes.
Decoding accepts mixed letter case.
By default, it expects contiguous digit pairs without prefixes or whitespace.
To decode separated text, pass the same separator used for encoding; it must appear exactly between consecutive pairs.
Decoding returns an error rather than terminating on incomplete digit pairs, non-hexadecimal digits or incorrect separator placement.
Empty input converts to empty output.

.. code-block:: cpp

   const std::vector<std::uint8_t> bytes{0x00U, 0xABU, 0xFFU};
   const auto plain = score::utils::EncodeHex(bytes);  // "00abff"
   const auto formatted = score::utils::EncodeHex(bytes, score::utils::HexCase::kUpper, ':');  // "00:AB:FF"
   const auto decoded = score::utils::DecodeHex(formatted, ':');
   if (decoded.has_value())
   {
       // decoded.value() contains the original bytes.
   }
