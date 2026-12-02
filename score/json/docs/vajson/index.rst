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

VaJson
######

.. document:: vajson
   :id: doc__vajson
   :status: valid
   :version: 3
   :safety: ASIL_B
   :security: NO
   :realizes: wp__cmpt_request[version==1]
   :tags: component_request


Abstract
========

This component request proposes adding VaJson as a JSON parser backend for Eclipse S-CORE.

This component request describes a JSON parser to be used within applications of the Eclipse S-CORE project.

This requests adds VaJson, a SAX-based JSON parser for Eclipse S-CORE applications that enables parsing of JSON data for configuration and data exchange.


Motivation
==========

VaJson provides a safety-qualified JSON parser designed for automotive environments.
It has passed Vector's internal ASIL D qualification process and comes with supporting safety artifacts.

Artifacts such as the safety manual, safety analysis, cybersecurity analysis, and detailed design significantly reduce the effort needed to adapt the component to S-CORE qualification processes.
Its API follows established automotive patterns, which improves integration consistency and reduces project risk.



Rationale
=========

VaJson was selected because it already has ASIL D qualification evidence (within Vector processes) and includes safety and cybersecurity artifacts.
This reduces the effort to satisfy S-CORE internal process requirements.

The SAX-based design is efficient for embedded systems and avoids the memory overhead of fully materialized document models.

Its API style is familiar in automotive projects, making adoption easier and less risky than introducing a new or generic parser.


Specification
=============

VaJson meets the generic requirements for a JSON deserialization library.

* :need:`comp_req__json__deserialization`
* :need:`comp_req__json__user_format`

In addition, VaJson satisfies the extended requirements defined in :need:`doc__vajson_requirements`:

* :need:`comp_req__vajson__validation`
* :need:`comp_req__vajson__trailing_commas`
* :need:`comp_req__vajson__hex_integers`
* :need:`comp_req__vajson__number_grammar`
* :need:`comp_req__vajson__unicode`

Numeric Conversion
==================

Decimal-to-floating-point conversion is locale-independent and bounded by the supplied input.
Values are rounded to the nearest representable double, with ties rounded to even, under the default round-to-nearest floating-point rounding mode.
Representable subnormal values and signed zero are preserved.
Values that underflow to zero retain their sign, while overflow is rejected.

Backward Compatibility
======================

VaJson is integrated through the existing S-CORE JSON wrapper and is the only parser and writer backend; backend
selection has been removed.


Security Impact
===============

Potential security concerns and mitigations for VaJson:

- Malformed JSON Attacks

  Threat: Supplying malformed or deeply nested JSON to exhaust resources during parsing or subsequent tree operations.
  Mitigation: The SAX parser detects malformed input; the S-CORE tree builder separately enforces :need:`comp_req__json__maximum_nesting_depth` for syntactically valid nesting.
  It rejects an excessive container before inserting it into the partial tree and returns the normal parsing error.
  The nesting limit requires stack-budget validation under :need:`aou_req__json__stack_budget`; it does not bound total CPU or heap usage.

- Schema Abuse

  Threat: Using oversized keys/values or unexpected schema elements to bypass validation or trigger buffer overflows.
  Mitigation: Handled by design in VaJson. Input size and structure are validated during parsing.



Safety Impact
=============

A full safety analysis for VaJson exists in an external format and addresses all identified concerns with appropriate measures.
Example:

FM-VaJson-NumberConversion

Details: Number conversion from textual JSON representation to a numerical value could change the value.
Effect: Incorrect numerical values may violate safety requirements.
Measure: Use correctly rounded decimal-to-floating-point conversion, verified through exact boundary and round-trip tests.

The third-party numeric conversion dependency requires a safety review before safety-qualified use.
Regression testing does not establish safety qualification.

**Expected ASIL Level:**

ASIL B.

**Classification:**

Safety-relevant component.


**Safety Related Functionality Required From Other Components**

The Assumptions of Use which apply to the JSON modules public interface also apply to VaJson:

* :need:`aou_req__json__data_integrity`
* :need:`aou_req__json__access_control`

License Impact
==============

None. VaJson was previously released under a commercial license, but is now open sourced under the Apache License Version 2.0.


How to Teach This
=================

- Update baselibs/README.md

  Clearly document the available JSON parser configuration options.
  This component introduces an additional backend, so users must understand the selectable configurations.


Rejected Ideas
==============

None.


Open Issues
===========

- S-CORE process compliance and Vector's role

  The task of adapting the new component to be S-CORE-process-compliant is currently unassigned.
  Vector will not create the required S-CORE process documentation (for example, safety and security analysis).


Footnotes
=========


.. toctree::

   architecture/index.rst
   requirements/index.rst
   detailed_design/CADS.rst
   safety/SafetyAnalysis.rst
   safety/SafetyManual_VaJson.rst

