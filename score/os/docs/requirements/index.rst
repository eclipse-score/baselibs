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

.. comp_req:: File descriptor close-on-exec
   :id: comp_req__os__fd_close_on_exec
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :status: valid
   :version: 1
   :derived_from: feat_req__baselibs__osal[version==1]
   :satisfied_by: comp__baselibs_os[version==1]

   The OS component shall create pipes, accepted sockets and inotify instances with close-on-exec by default.

.. comp_req:: File descriptor creation flags
   :id: comp_req__os__fd_creation_flags
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :status: valid
   :version: 1
   :derived_from: feat_req__baselibs__osal[version==1]
   :satisfied_by: comp__baselibs_os[version==1]

   The OS component shall allow the caller to choose close-on-exec and non-blocking when creating pipes and inotify
   instances, and shall reject unsupported creation flags.

.. needextend:: c.this_doc() and (type == "comp_req" or type == "aou_req")
   :+tags: baselibs, os
