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

.. document:: OSAL Requirements
   :id: doc__osal_lib_requirements
   :status: valid
   :version: 2
   :safety: ASIL_B
   :security: YES
   :realizes: wp__requirements_comp[version==1]
   :tags: requirements, os_library

Functional Requirements
=======================

.. comp_req:: ASIL-B OS Operation Delegation
   :id: comp_req__osal__asil_b_operation_delegation
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_osal[version==2]

   For each function allocated to ASIL-B, the OSAL component shall delegate the call to the corresponding operating system or C standard library service with equivalent argument values, propagating the service's return and output values to the caller.

.. comp_req:: QM OS Operation Delegation
   :id: comp_req__osal__qm_operation_delegation
   :reqtype: Functional
   :security: YES
   :safety: QM
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_osal_qm[version==1]

   For each function allocated to QM, the OSAL component shall delegate the call to the corresponding operating system or C standard library service with equivalent argument values, propagating the service's return and output values to the caller.

.. comp_req:: ASIL-B OS Error Reporting
   :id: comp_req__osal__asil_b_error_reporting
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_osal[version==2]

   For each function allocated to ASIL-B with an error-reporting interface, the OSAL component shall return a failure result containing the error code reported by the failed service invocation.

.. comp_req:: QM OS Error Reporting
   :id: comp_req__osal__qm_error_reporting
   :reqtype: Functional
   :security: YES
   :safety: QM
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_osal_qm[version==1]

   For each function allocated to QM with an error-reporting interface, the OSAL component shall return a failure result containing the error code reported by the failed service invocation.

.. comp_req:: Pipe close-on-exec
   :id: comp_req__os__pipe_close_on_exec
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_os[version==1]

   The OS component shall create both ends of a pipe with close-on-exec when the caller does not pass creation flags.

.. comp_req:: Pipe creation flags
   :id: comp_req__os__pipe_creation_flags
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_os[version==1]

   The OS component shall apply each creation flag that the caller passes when it creates a pipe.

   Note: The supported creation flags are close-on-exec and non-blocking.

.. comp_req:: Unsupported pipe creation flags
   :id: comp_req__os__pipe_unsupported_flags
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_os[version==1]

   The OS component shall reject the creation of a pipe with a creation flag that it does not support.

.. comp_req:: Accepted socket close-on-exec
   :id: comp_req__os__accepted_socket_close_on_exec
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_os[version==1]

   The OS component shall create an accepted socket with close-on-exec.

.. comp_req:: Blocking mode of accepted sockets
   :id: comp_req__os__accept_blocking_mode
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_os[version==1]

   The OS component shall create an accepted socket with the same blocking mode as the native accept function of the
   operating system.

.. comp_req:: Accept error reporting
   :id: comp_req__os__accept_error
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_os[version==1]

   The OS component shall return the error of the operating system when accepting a connection fails.

.. comp_req:: Inotify close-on-exec
   :id: comp_req__os__inotify_close_on_exec
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_os[version==1]

   The OS component shall create an inotify instance with close-on-exec when the caller does not pass creation flags.

.. comp_req:: Inotify creation flags
   :id: comp_req__os__inotify_creation_flags
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_os[version==1]

   The OS component shall apply each creation flag that the caller passes when it creates an inotify instance.

   Note: The supported creation flags are close-on-exec and non-blocking.

.. comp_req:: Unsupported inotify creation flags
   :id: comp_req__os__inotify_unsupported_flags
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__osal[version==1]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_os[version==1]

   The OS component shall reject the creation of an inotify instance with a creation flag that it does not support.

.. needextend:: c.this_doc() and (type == "comp_req" or type == "aou_req")
   :+tags: baselibs, os
