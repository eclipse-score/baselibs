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

OS Component Architecture
*************************

.. document:: OS Architecture
   :id: doc__os_architecture
   :status: valid
   :version: 2
   :security: YES
   :safety: ASIL_B
   :realizes: wp__component_arch[version==1]

Overview/Description
--------------------
see :need:`doc__os`

Static Architecture
-------------------

.. comp:: OS
   :id: comp__baselibs_os
   :security: YES
   :safety: ASIL_B
   :status: valid
   :version: 1
   :tags: baselibs_os
   :implements:
   :belongs_to: feat__baselibs[version==1]


.. comp_arc_sta:: OS Static view
   :id: comp_arc_sta__baselibs__os
   :security: YES
   :safety:  ASIL_B
   :status: valid
   :version: 2
   :fulfils: comp_req__os__env_get[version==1], comp_req__os__env_set[version==1], comp_req__os__env_unset[version==1], comp_req__os__pipe_close_on_exec[version==1], comp_req__os__pipe_creation_flags[version==1], comp_req__os__pipe_unsupported_flags[version==1], comp_req__os__accepted_socket_close_on_exec[version==1], comp_req__os__accept_blocking_mode[version==1], comp_req__os__accept_error[version==1], comp_req__os__inotify_close_on_exec[version==1], comp_req__os__inotify_creation_flags[version==1], comp_req__os__inotify_unsupported_flags[version==1]
   :belongs_to: comp__baselibs_os[version==1]

   .. needarch::
      :scale: 50
      :align: center

      {{ draw_component(need(), needs) }}

Dynamic Architecture
--------------------

No need for sequence diagram. Simple caller callee flow.

Interfaces
----------

.. .. logic_arc_int_op:: Get environment variable
..    :id: logic_arc_int_op__os__env_get
..    :security: YES
..    :safety: ASIL_B
..    :status: valid
..    :version: 1
..    :included_by: logic_arc_int__baselibs__os_env[version==1]

.. .. logic_arc_int_op:: Set environment variable
..    :id: logic_arc_int_op__os__env_set
..    :security: YES
..    :safety: ASIL_B
..    :status: valid
..    :version: 1
..    :included_by: logic_arc_int__baselibs__os_env[version==1]

.. .. logic_arc_int_op:: Unset environment variable
..    :id: logic_arc_int_op__os__env_unset
..    :security: YES
..    :safety: ASIL_B
..    :status: valid
..    :version: 1
..    :included_by: logic_arc_int__baselibs__os_env[version==1]

.. needextend:: c.this_doc() and type == "logic_arc_int_op"
   :+tags: baselibs, os
