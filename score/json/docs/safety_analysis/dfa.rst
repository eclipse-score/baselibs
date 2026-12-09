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
   :version: 1
   :safety: ASIL_B
   :security: NO
   :realizes: wp__sw_component_dfa[version==1]

.. note:: Use the content of the document to describe e.g. why a fault model is not applicable for the diagram.

The DFA for the component JSON is performed.
To show evidence that all failure initiators are considered, the applicability has to be filled out in the following tables.
For all applicable failure initiators, the DFA has to be performed.

Dependent Failure Initiators
----------------------------

Shared resources
^^^^^^^^^^^^^^^^

The dependent failure initiators related to shared resources are not applicable for the component.
The shared resources will be considered in the platform DFA.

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
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - CO_01_02
    - Data or message corruption / repetition / loss / delay / masquerading or incorrect addressing of information
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - CO_01_03
    - Insertion / sequence of information
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - CO_01_04
    - Corruption of information, inconsistent data
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - CO_01_05
    - Asymmetric information sent from a sender to multiple receivers, so that not all defined receivers have the same information
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - CO_01_06
    - Information from a sender received by only a subset of the receivers
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - CO_01_07
    - Blocking access to a communication channel
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>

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
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - SI_01_03
    - Constants, or variables, being global to the two software functions
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - SI_01_04
    - Basic software passes data (read from hardware register and converted into logical information) to two applications software functions
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - SI_01_05
    - Data / function parameter arguments / messages delivered by software function to more than one other function
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>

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
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - UI_01_02
    - Read/Write access to memory allocated to another software element
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - UI_01_03
    - Stack/Buffer under-/overflow
    - yes
    - :need:`comp_saf_dfa__json__nesting_depth`
  * - UI_01_04
    - Deadlocks
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - UI_01_05
    - Livelocks
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - UI_01_06
    - Blocking of execution
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - UI_01_07
    - Incorrect allocation of execution time
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - UI_01_08
    - Incorrect execution flow
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - UI_01_09
    - Incorrect synchronization between software elements
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - UI_01_10
    - CPU time depletion
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - UI_01_11
    - Memory depletion
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>
  * - UI_01_12
    - Other HW unavailability
    - <yes | no>
    - <Rationale if not applicable, otherwise link to filled out DFA>

DFA
===
For all identified applicable failure initiators, the DFA is performed in the following section.

.. comp_saf_dfa:: JSON excessive nesting depth
   :violates: comp_arc_sta__baselibs__json[version==6]
   :id: comp_saf_dfa__json__nesting_depth
   :failure_id: UI_01_03
   :failure_effect: Recursive destruction, cloning, comparison or serialization of a deeply nested JSON tree, including destruction of a partially parsed tree, overflows the thread stack.
   :mitigated_by: comp_req__json__maximum_nesting_depth[version==1], aou_req__json__stack_budget[version==1]
   :sufficient: yes
   :status: valid
   :version: 1

   The JSON parser rejects input that is nested deeper than 64 levels before inserting the excessive container into the tree, so parsed trees are at most 64 levels deep.
   The limit is a policy value, not a platform-qualified stack bound.
   Therefore the system integrator validates the stack consumption at this depth on the deployed platform and toolchain.
   Trees that the application constructs or modifies itself are not limited by the parser.
