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

Verification Report
===================

.. mod_ver_report:: Baselibs Module Verification Report
   :id: mod_vrep__baselibs__report
   :post_template: module_verification_report
   :status: valid
   :safety: ASIL_B
   :security: YES
   :verification_method: test_and_inspection
   :belongs_to: mod__baselibs
   :realizes: wp__verification_module_ver_report
   :applies_to_module_version: v1.0
   :version: 1

Architecture Coverage
---------------------

- :need:`comp__log`: the architecture elements are not linked to unit tests,
  which verify the detailed design, and this repository has no component tests
  for them. They will be tracked in score_logging.

.. toctree::
   :maxdepth: 1

   requirements_statistics

Software Bill of Materials
--------------------------

The Software Bill of Materials (SBOM) lists the external dependencies of the public libraries in the Linux x86_64 build.
Every CI build generates it.
Each `Baselibs release <https://github.com/eclipse-score/baselibs/releases>`_ attaches it in SPDX 2.3 (``sbom_product.spdx.json``) and CycloneDX 1.6 (``sbom_product.cdx.json``).
