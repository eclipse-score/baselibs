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

JSON Component Architecture
===========================

.. document:: JSON Architecture
   :id: doc__json_architecture
   :status: draft
   :version: 2
   :safety: ASIL_B
   :security: YES
   :realizes: wp__component_arch[version==1]

Overview
--------
The component JSON implements functionality for reading/parsing JSON data and also to write.
It provides currently only a C++ API.

Requirements Linked to Component Architecture
---------------------------------------------

See the "fulfils" links in static and dynamic architecture below.

Description
-----------

JSON provides an abstraction layer to underlying implementations, in first iteration there is only one
implementation provided. But generally there is a "Wrapper" and an "Implementation" lower-level component.

Design Decisions:

It was decided to use the vaJson parser from Vector (see :need:`doc__vajson`), which is ASIL D certified.

JSON writing is built on the vaJson output formatting and string escaping, and is wrapped by the "Wrapper" component.

Design Constraints:

The feature description states that this component provides a "JSON abstraction layer that can switch between different parsers/serializers under the hood."
Currently vaJson is the only implementation, for parsing as well as for serialization, so nothing is selectable.

Rationale Behind Architecture Decomposition
*******************************************

The decomposition in a wrapper and an implementation component already comes from the feature definition,
the main driver is to re-use existing implementation(s) and to allow replacing the implementation while providing a stable API.

Static Architecture
-------------------

.. comp:: JSON
   :id: comp__baselibs_json
   :security: YES
   :safety:  ASIL_B
   :status: valid
   :version: 2
   :implements: logic_arc_int__baselibs__json[version==1]
   :consists_of: comp__baselibs_json_wrapper[version==1], comp__baselibs_vajson[version==1]
   :belongs_to: feat__baselibs[version==1]

.. comp_arc_sta:: JSON Static view
   :id: comp_arc_sta__baselibs__json
   :security: YES
   :safety:  ASIL_B
   :status: valid
   :version: 7
   :fulfils: comp_req__json__deserialization[version==1], comp_req__json__serialization[version==1], comp_req__json__user_format[version==1], comp_req__json__duplicate_member_names[version==1], comp_req__json__parsing_error_reason[version==1], comp_req__json__io_error[version==1], comp_req__json__regular_file[version==1], comp_req__json__max_file_size[version==1], comp_req__json__deserialization_error_field[version==1], comp_req__json__null_to_empty_optional[version==1], comp_req__json__lang_idioms[version==1], comp_req__json__lang_infra[version==1], comp_req__json__type_compatibility[version==1], comp_req__json__out_of_range_error[version==1], comp_req__json__full_testability[version==1], comp_req__json__asil[version==1]
   :belongs_to: comp__baselibs_json[version==2]

   .. needarch::
      :scale: 50
      :align: center

      {{ draw_component(need(), needs) }}


Dynamic Architecture
--------------------

.. comp_arc_dyn:: JSON dynamic arch
   :id: comp_arc_dyn__baselibs__json_dynamic_view
   :security: YES
   :safety: ASIL_B
   :status: invalid
   :version: 7
   :fulfils: comp_req__json__deserialization[version==1], comp_req__json__serialization[version==1], comp_req__json__user_format[version==1], comp_req__json__duplicate_member_names[version==1], comp_req__json__parsing_error_reason[version==1], comp_req__json__io_error[version==1], comp_req__json__regular_file[version==1], comp_req__json__max_file_size[version==1], comp_req__json__deserialization_error_field[version==1], comp_req__json__null_to_empty_optional[version==1], comp_req__json__lang_idioms[version==1], comp_req__json__lang_infra[version==1], comp_req__json__type_compatibility[version==1], comp_req__json__out_of_range_error[version==1], comp_req__json__full_testability[version==1], comp_req__json__asil[version==1]
   :belongs_to: comp__baselibs_json[version==2]

   put here a sequence diagram (TBD)


Interfaces
----------

.. logic_arc_int_op:: Parse
   :id: logic_arc_int_op__baselibs__parse
   :security: YES
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__json[version==1]

.. logic_arc_int_op:: Write
   :id: logic_arc_int_op__baselibs__write
   :security: YES
   :safety: ASIL_B
   :status: valid
   :version: 1
   :included_by: logic_arc_int__baselibs__json[version==1]

Lower Level Components
----------------------

.. comp:: JSON-Wrapper
   :id: comp__baselibs_json_wrapper
   :security: YES
   :safety:  ASIL_B
   :status: valid
   :version: 1
   :implements: logic_arc_int__baselibs__json[version==1]
   :belongs_to: feat__baselibs[version==1]

See :need:`comp__baselibs_vajson` in :need:`doc__vajson_architecture` for the vaJson lower-level component.
