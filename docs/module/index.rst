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

.. mod:: Baselibs
   :id: mod__baselibs
   :includes: comp__baselibs_json[version==2], comp__baselibs_json_wrapper[version==1],
              comp__baselibs_vajson[version==1],
              comp__baselibs_memory[version==1], comp__baselibs_result[version==1],
              comp__baselibs_bit_manipulation[version==1], comp__baselibs_containers[version==2],
              comp__baselibs_containers_rust[version==2], comp__baselibs_filesystem[version==1],
              comp__baselibs_utils[version==1], comp__baselibs_concurrency[version==1],
              comp__baselibs_safecpp[version==1], comp__baselibs_osal[version==2],
              comp__baselibs_osal_qm[version==1],
              comp__baselibs_flatbuffers[version==1], comp__baselibs_hash[version==1],
              comp__baselibs_static_reflection[version==1], comp__baselibs_scope_exit[version==1],
              comp__log[version==1]
   :status: valid
   :maturity: experimental
   :version: 4
   :safety: ASIL_B
   :security: YES

.. mod_view_sta:: Baselibs Static View
   :id: mod_view_sta__baselibs__baselibs
   :version: 4
   :includes: comp__baselibs_json[version==2], comp__baselibs_json_wrapper[version==1],
              comp__baselibs_vajson[version==1],
              comp__baselibs_memory[version==1], comp__baselibs_result[version==1],
              comp__baselibs_bit_manipulation[version==1], comp__baselibs_containers[version==2],
              comp__baselibs_containers_rust[version==2], comp__baselibs_filesystem[version==1],
              comp__baselibs_utils[version==1], comp__baselibs_concurrency[version==1],
              comp__baselibs_safecpp[version==1], comp__baselibs_osal[version==2],
              comp__baselibs_osal_qm[version==1],
              comp__baselibs_flatbuffers[version==1], comp__baselibs_hash[version==1],
              comp__baselibs_static_reflection[version==1], comp__baselibs_scope_exit[version==1],
              comp__log[version==1]

   .. needarch::
      :scale: 50
      :align: center

      {{ draw_module(need(), needs) }}

.. mod_view_sta:: Baselibs Dependable Element Static View
   :id: mod_view_sta__baselibs__dependable_element
   :version: 1
   :belongs_to: mod__baselibs[version==3]
   :includes: comp__baselibs_bit_manipulation[version==1]

   Components and units of the ``baselibs`` dependable element (prototype, currently
   bitmanipulation only). The architecture validation of ``//dependable_element:baselibs``
   checks this diagram against the Bazel targets.

   .. uml:: dependable_element.puml
      :scale: 50
      :align: center

.. _baselibs_module_docs:

Module
======

.. toctree::
   :maxdepth: 1
   :glob:

   manuals/index.rst
   safety_mgt/index.rst
   release/release_note.rst
