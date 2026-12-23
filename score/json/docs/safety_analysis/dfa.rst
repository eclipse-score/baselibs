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


DFA (Dependent Failure Analysis)
================================

.. document:: JSON DFA
   :id: doc__json_dfa
   :status: draft
   :version: 3
   :safety: ASIL_B
   :security: NO
   :realizes: wp__sw_component_dfa[version==1]

The analysis covers communication between the structure parser and the data model builder, and between the component and the libraries it uses.
All of them share one memory space.
The used libraries are all libraries that the JSON component depends on directly or transitively, including the C++ standard library.
The libraries from score_baselibs are covered by their own safety analyses.
The libraries outside score_baselibs are covered by :need:`aou_req__json__external_libraries`.


Dependent Failure Initiators
----------------------------

Shared resources
^^^^^^^^^^^^^^^^

The dependent failure initiators related to shared resources are not applicable for the component. The shared resources
are considered in the platform and feature DFA.

Communication between the two elements
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Receiving function is affected by information that is false, lost, sent multiple times, or in the wrong order etc. from the sender.

.. list-table:: DFA communication between elements
  :header-rows: 1
  :widths: 10,20,10,20

  * - ID
    - Violation cause communication between elements
    - Applicability
    - Rationale
  * - CO_01_01
    - Information passed via argument through a function call, or via writing/reading a variable being global to the two software functions (data flow)
    - Yes
    - The data model builder receives parser callback arguments and the component calls used libraries, :need:`comp_saf_dfa__json__callback_events`, :need:`comp_saf_dfa__json__ffi`
  * - CO_01_02
    - Data or message corruption / repetition / loss / delay / masquerading or incorrect addressing of information
    - yes
    - Callback values can be corrupted or omitted between the structure parser and the data model builder, :need:`comp_saf_dfa__json__callback_events`
  * - CO_01_03
    - Insertion / sequence of information
    - yes
    - Callback events can be inserted, omitted or reordered, :need:`comp_saf_dfa__json__callback_events`
  * - CO_01_04
    - Corruption of information, inconsistent data
    - yes
    - Inconsistent key, value or container events can produce an incorrect data model, :need:`comp_saf_dfa__json__callback_events`
  * - CO_01_05
    - Asymmetric information sent from a sender to multiple receivers, so that not all defined receivers have the same information
    - no
    - One callback stream has one receiver.
  * - CO_01_06
    - Information from a sender received by only a subset of the receivers
    - no
    - One callback stream has one receiver.
  * - CO_01_07
    - Blocking access to a communication channel
    - no
    - The callback interface is synchronous and has no independently shared channel.

Shared information inputs
^^^^^^^^^^^^^^^^^^^^^^^^^

Same information input used by multiple functions.

.. list-table:: DFA shared information inputs
  :header-rows: 1
  :widths: 10,20,10,20

  * - ID
    - Violation cause shared information inputs
    - Applicability
    - Rationale
  * - SI_01_02
    - Configuration data
    - yes
    - Floating-point parsing depends on the process numeric locale, :need:`comp_saf_dfa__json__numeric_locale`
  * - SI_01_03
    - Constants, or variables, being global to the two software functions
    - yes
    - The process numeric locale is shared global state that can change floating-point parsing, :need:`comp_saf_dfa__json__numeric_locale`.
      The component has no mutable global or static state of its own, so concurrent operations on separate data do not interfere with each other.
  * - SI_01_04
    - Basic software passes data (read from hardware register and converted into logical information) to two applications software functions
    - no
    - JSON and used libraries are not sharing HW related data.
  * - SI_01_05
    - Data / function parameter arguments / messages delivered by software function to more than one other function
    - no
    - Not expected for JSON and used libraries.

Unintended impact
^^^^^^^^^^^^^^^^^

Unintended impacts to function due to various failures.

.. list-table:: DFA unintended impact
  :header-rows: 1
  :widths: 10,20,10,20

  * - ID
    - Violation cause unintended impact
    - Applicability
    - Rationale
  * - UI_01_01
    - Memory miss-allocation and leaks
    - no
    - Not a specific json topic, therefore covered at platform DFA.
  * - UI_01_02
    - Read/Write access to memory allocated to another software element
    - yes
    - JSON and used libraries are in same memory space so the memory could be corrupted, :need:`comp_saf_dfa__json__ffi`
  * - UI_01_03
    - Stack/Buffer under-/overflow
    - yes
    - Deeply nested parsed or application-created trees can exhaust stack during recursive writer traversal, :need:`comp_saf_dfa__json__nesting_depth`
  * - UI_01_04
    - Deadlocks
    - no
    - Not a specific json topic, therefore covered at feature level.
  * - UI_01_05
    - Livelocks
    - no
    - Not a specific json topic, therefore covered at feature level.
  * - UI_01_06
    - Blocking of execution
    - yes
    - JSON operations execute in the caller's thread and may block, :need:`comp_saf_dfa__json__execution`
  * - UI_01_07
    - Incorrect allocation of execution time
    - no
    - Execution time allocated by (external) OS on platform level, should be covered centrally at platform level.
  * - UI_01_08
    - Incorrect execution flow
    - no
    - Execution flow controlled by (external) OS on platform level, should be covered centrally at platform level.
  * - UI_01_09
    - Incorrect synchronization between software elements
    - no
    - JSON and used libraries have no synchronization needs.
  * - UI_01_10
    - CPU time depletion
    - yes
    - Recursive traversal or a non-terminating operation may consume the caller's CPU time, :need:`comp_saf_dfa__json__execution`
  * - UI_01_11
    - Memory depletion
    - yes
    - The heap consumption of parsing depends on the JSON input, :need:`comp_saf_dfa__json__heap_consumption`
  * - UI_01_12
    - Other HW unavailability
    - no
    - No special HW used for baselibs.



DFA
===

For all identified applicable failure initiators, the DFA is performed in the following section.

.. comp_saf_dfa:: JSON component FFI
   :violates: comp_arc_sta__baselibs__json[version==8]
   :id: comp_saf_dfa__json__ffi
   :failure_id: CO_01_01,UI_01_02
   :failure_effect: A used library can return incorrect data or corrupt JSON state in the shared memory space.
   :mitigated_by: aou_req__json__external_libraries[version==1]
   :sufficient: yes
   :status: draft
   :version: 1

   Libraries outside score_baselibs, including the C++ standard library, are required to be provided at least as ASIL_B.

.. comp_saf_dfa:: JSON parser callback events
   :violates: comp_arc_sta__baselibs__json[version==8]
   :id: comp_saf_dfa__json__callback_events
   :failure_id: CO_01_01,CO_01_02,CO_01_03,CO_01_04
   :failure_effect: Missing, corrupted, duplicated or misordered parser events can cause the data model builder to build a data model that differs from the input.
   :mitigated_by: comp_req__json__deserialization[version==2], comp_req__json__user_format[version==1]
   :mitigation_issue: https://github.com/eclipse-score/baselibs/issues/1172
   :sufficient: no
   :status: draft
   :version: 1

   The structure validator checks input grammar and callback errors are propagated to the caller.
   Tests verify nominal event sequences and parsed values, but no measure is established to detect arbitrary corruption at this internal interface.
   Mitigation for a faulty callback stream remains unresolved.

.. comp_saf_dfa:: JSON numeric locale
   :violates: comp_arc_sta__baselibs__json[version==8]
   :id: comp_saf_dfa__json__numeric_locale
   :failure_id: SI_01_02,SI_01_03
   :failure_effect: A process numeric locale other than the C locale can change floating-point number conversion.
   :mitigated_by: aou_req__json__numeric_locale[version==1]
   :sufficient: yes
   :status: draft
   :version: 1

   The library does not enforce a locale for the process.
   The integrator shall maintain the C numeric locale while parsing JSON floating-point numbers.

.. comp_saf_dfa:: JSON execution monitoring
   :violates: comp_arc_sta__baselibs__json[version==8]
   :id: comp_saf_dfa__json__execution
   :failure_id: UI_01_06,UI_01_10
   :failure_effect: A JSON operation can block the caller or consume excessive execution time.
   :mitigated_by: aou_req__platform__flow_monitoring[version==1]
   :sufficient: yes
   :status: draft
   :version: 1

   JSON operations execute in the calling thread.
   Platform flow monitoring covers blocking or excessive execution time when the application has timing requirements.

.. comp_saf_dfa:: JSON excessive nesting depth
   :violates: comp_arc_sta__baselibs__json[version==8]
   :id: comp_saf_dfa__json__nesting_depth
   :failure_id: UI_01_03
   :failure_effect: Recursive destruction, cloning, comparison or serialization of a deeply nested JSON tree, including destruction of a partially parsed tree, overflows the thread stack.
   :mitigated_by: comp_req__json__maximum_nesting_depth[version==1], aou_req__json__stack_budget[version==2]
   :sufficient: yes
   :status: draft
   :version: 2

   The JSON parser rejects input that is nested deeper than 64 levels before inserting the excessive container into the tree, so parsed trees are at most 64 levels deep.
   The limit is a policy value, not a platform-qualified stack bound.
   Therefore the system integrator validates stack consumption at this depth on the deployed platform and toolchain.
   The system integrator also bounds application-created or modified trees to the validated depth before recursive operations.

.. comp_saf_dfa:: JSON heap consumption
   :violates: comp_arc_sta__baselibs__json[version==8]
   :id: comp_saf_dfa__json__heap_consumption
   :failure_id: UI_01_11
   :failure_effect: Parsing JSON data with many values or long strings depletes heap memory that other software elements rely on, or terminates the process when a heap allocation fails.
   :mitigated_by: comp_req__json__maximum_value_count[version==1], comp_req__json__parse_heap_bound[version==1], aou_req__json__heap_budget[version==1]
   :sufficient: yes
   :status: draft
   :version: 1

   The JSON parser rejects JSON data with more than 1048576 values before storing the excessive value, and its heap consumption is bounded per value and per byte of JSON data.
   The system integrator provides this heap budget for each concurrent parse call.
