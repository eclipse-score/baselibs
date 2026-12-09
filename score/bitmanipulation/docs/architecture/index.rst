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

Bitmanipulation Component Architecture
**************************************

.. document:: bitmanipulation Architecture
   :id: doc__bitmanipulation_architecture
   :status: valid
   :version: 2
   :safety: ASIL_B
   :security: YES
   :realizes: wp__component_arch[version==1]

Overview/Description
--------------------

see :need:`doc__bitmanipulation`

Static Architecture
-------------------

.. comp:: Bit Manipulation
   :id: comp__baselibs_bit_manipulation
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :tags: baselibs_bit_manipulation
   :implements: logic_arc_int__baselibs__bit_manipulation[version==1],logic_arc_int__baselibs__bit_mask_operator[version==1]
   :belongs_to: feat__baselibs[version==1]


.. comp_arc_sta:: Bit Manipulation Static view
   :id: comp_arc_sta__baselibs__bit_manipulation
   :security: NO
   :safety:  ASIL_B
   :status: valid
   :version: 1
   :fulfils: comp_req__bitmanipulation__bit_operations[version==1],comp_req__bitmanipulation__byte_operations[version==2],comp_req__bitmanipulation__byte_extraction[version==1],comp_req__bitmanipulation__bitmask_operators[version==1],comp_req__bitmanipulation__bounds_safety[version==1],comp_req__bitmanipulation__header_only[version==1]
   :belongs_to: comp__baselibs_bit_manipulation[version==1]

   .. needarch::
      :scale: 50
      :align: center

      {{ draw_component(need(), needs) }}

.. comp_arc_sta:: Bit Manipulation Unit Static view
   :id: comp_arc_sta__baselibs__bit_manipulation_unit
   :security: NO
   :safety:  ASIL_B
   :status: valid
   :version: 1
   :fulfils: comp_req__bitmanipulation__bit_operations[version==1],comp_req__bitmanipulation__byte_operations[version==2],comp_req__bitmanipulation__byte_extraction[version==1],comp_req__bitmanipulation__bounds_safety[version==1]
   :belongs_to: comp__baselibs_bit_manipulation[version==1]

   Byte types of ``bit_manipulation.h``; the bit functions are free function templates.

   .. uml:: bit_manipulation.puml
      :scale: 50
      :align: center

.. comp_arc_sta:: Bitmask Operators Unit Static view
   :id: comp_arc_sta__baselibs__bitmask_operator_unit
   :security: NO
   :safety:  ASIL_B
   :status: valid
   :version: 1
   :fulfils: comp_req__bitmanipulation__bitmask_operators[version==1]
   :belongs_to: comp__baselibs_bit_manipulation[version==1]

   Opt-in trait of ``bitmask_operators.h``; the operators are free function templates.

   .. uml:: bitmask_operators.puml
      :scale: 50
      :align: center

Dynamic Architecture
--------------------

.. comp_arc_dyn:: Bit Manipulation Dynamic view
   :id: comp_arc_dyn__baselibs__bit_manipulation
   :security: NO
   :safety:  ASIL_B
   :status: valid
   :version: 1
   :fulfils: comp_req__bitmanipulation__bit_operations[version==1],comp_req__bitmanipulation__bitmask_operators[version==1]
   :belongs_to: comp__baselibs_bit_manipulation[version==1]

   A user combines and queries scoped-enum flags and sets and checks a bit; every call
   goes through the public API (validated by ``//dependable_element:architectural_design``).

   .. uml:: dynamic.puml
      :scale: 50
      :align: center

Interfaces
----------

.. comp_arc_sta:: Bit Manipulation Public API
   :id: comp_arc_sta__baselibs__bitmanipulation_public_api
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :belongs_to: comp__baselibs_bit_manipulation[version==1]
   :uses: real_arc_int_op__baselibs__set_bit[version==1], real_arc_int_op__baselibs__clear_bit[version==1],
          real_arc_int_op__baselibs__toggle_bit[version==1], real_arc_int_op__baselibs__check_bit[version==1],
          real_arc_int_op__baselibs__get_byte[version==1], real_arc_int_op__baselibs__bitmask_or[version==1],
          real_arc_int_op__baselibs__bitmask_and[version==1], real_arc_int_op__baselibs__bitmask_xor[version==1],
          real_arc_int_op__baselibs__bitmask_not[version==1], real_arc_int_op__baselibs__bitmask_or_assign[version==1],
          real_arc_int_op__baselibs__bitmask_and_assign[version==1]

   Public API of the component; the architecture validation of the dependable element
   checks it against the static and dynamic views.

   .. uml:: public_api.puml
      :scale: 50
      :align: center

.. logic_arc_int_op:: Set Bit
   :id: logic_arc_int_op__baselibs__set_bit
   :security: NO
   :safety:  ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__bit_manipulation[version==1]

.. logic_arc_int_op:: Clear Bit
   :id: logic_arc_int_op__baselibs__clear_bit
   :security: NO
   :safety:  ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__bit_manipulation[version==1]

.. logic_arc_int_op:: Toggle Bit
   :id: logic_arc_int_op__baselibs__toggle_bit
   :security: NO
   :safety:  ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__bit_manipulation[version==1]

.. logic_arc_int_op:: Test Bit
   :id: logic_arc_int_op__baselibs__test_bit
   :security: NO
   :safety:  ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__bit_manipulation[version==1]

.. logic_arc_int_op:: Extract (Half)-Byte
   :id: logic_arc_int_op__baselibs__extract_byte
   :security: NO
   :safety:  ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__bit_manipulation[version==1]

.. logic_arc_int_op:: OR operator
   :id: logic_arc_int_op__baselibs__bitmask_or
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__bit_mask_operator[version==1]

.. logic_arc_int_op:: AND operator
   :id: logic_arc_int_op__baselibs__bitmask_and
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__bit_mask_operator[version==1]

.. logic_arc_int_op:: XOR operator
   :id: logic_arc_int_op__baselibs__bitmask_xor
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__bit_mask_operator[version==1]

.. logic_arc_int_op:: Complement operator
   :id: logic_arc_int_op__baselibs__bitmask_not
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__bit_mask_operator[version==1]

.. logic_arc_int_op:: Assignment Operators
   :id: logic_arc_int_op__baselibs__bitmask_assignmnt
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__bit_mask_operator[version==1]

Component Interfaces
^^^^^^^^^^^^^^^^^^^^

The interfaces and operations of ``public_api.puml``.

.. real_arc_int:: BitManipulationApi
   :id: real_arc_int__baselibs__bit_manipulation
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :language: cpp
   :fulfils: comp_req__bitmanipulation__bit_operations[version==1],comp_req__bitmanipulation__byte_extraction[version==1]

.. real_arc_int_op:: SetBit
   :id: real_arc_int_op__baselibs__set_bit
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: real_arc_int__baselibs__bit_manipulation[version==1]
   :implements: logic_arc_int_op__baselibs__set_bit[version==1]

.. real_arc_int_op:: ClearBit
   :id: real_arc_int_op__baselibs__clear_bit
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: real_arc_int__baselibs__bit_manipulation[version==1]
   :implements: logic_arc_int_op__baselibs__clear_bit[version==1]

.. real_arc_int_op:: ToggleBit
   :id: real_arc_int_op__baselibs__toggle_bit
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: real_arc_int__baselibs__bit_manipulation[version==1]
   :implements: logic_arc_int_op__baselibs__toggle_bit[version==1]

.. real_arc_int_op:: CheckBit
   :id: real_arc_int_op__baselibs__check_bit
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: real_arc_int__baselibs__bit_manipulation[version==1]
   :implements: logic_arc_int_op__baselibs__test_bit[version==1]

.. real_arc_int_op:: GetByte
   :id: real_arc_int_op__baselibs__get_byte
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: real_arc_int__baselibs__bit_manipulation[version==1]
   :implements: logic_arc_int_op__baselibs__extract_byte[version==1]

.. real_arc_int:: BitmaskOperatorsApi
   :id: real_arc_int__baselibs__bitmask_operators
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :language: cpp
   :fulfils: comp_req__bitmanipulation__bitmask_operators[version==1]

.. real_arc_int_op:: operator|
   :id: real_arc_int_op__baselibs__bitmask_or
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: real_arc_int__baselibs__bitmask_operators[version==1]
   :implements: logic_arc_int_op__baselibs__bitmask_or[version==1]

.. real_arc_int_op:: operator&
   :id: real_arc_int_op__baselibs__bitmask_and
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: real_arc_int__baselibs__bitmask_operators[version==1]
   :implements: logic_arc_int_op__baselibs__bitmask_and[version==1]

.. real_arc_int_op:: operator^
   :id: real_arc_int_op__baselibs__bitmask_xor
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: real_arc_int__baselibs__bitmask_operators[version==1]
   :implements: logic_arc_int_op__baselibs__bitmask_xor[version==1]

.. real_arc_int_op:: operator~
   :id: real_arc_int_op__baselibs__bitmask_not
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: real_arc_int__baselibs__bitmask_operators[version==1]
   :implements: logic_arc_int_op__baselibs__bitmask_not[version==1]

.. real_arc_int_op:: operator|=
   :id: real_arc_int_op__baselibs__bitmask_or_assign
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: real_arc_int__baselibs__bitmask_operators[version==1]
   :implements: logic_arc_int_op__baselibs__bitmask_assignmnt[version==1]

.. real_arc_int_op:: operator&=
   :id: real_arc_int_op__baselibs__bitmask_and_assign
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: real_arc_int__baselibs__bitmask_operators[version==1]
   :implements: logic_arc_int_op__baselibs__bitmask_assignmnt[version==1]
