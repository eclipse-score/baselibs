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

.. document:: Filesystem Library Requirements
   :id: doc__filesystem_lib_requirements
   :status: draft
   :version: 1
   :safety: ASIL_B
   :security: YES
   :realizes: wp__requirements_comp[version==1]
   :tags: requirements, filesystem_library

Functional Requirements
=======================

.. comp_req:: Standard Filesystem Abstraction
   :id: comp_req__filesystem__api_abstraction
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__filesystem_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_filesystem[version==1]

   The Filesystem library shall provide filesystem API based on the C++ standardization.

.. comp_req:: Path Manipulation Utilities
   :id: comp_req__filesystem__path_utilities
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__filesystem_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_filesystem[version==1]

   The Filesystem library shall provide type-safe utilities for path construction and manipulation.

.. comp_req:: Directory Iterators
   :id: comp_req__filesystem__directory_iterators
   :reqtype: Functional
   :security: NO
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__filesystem_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_filesystem[version==1]

   The Filesystem library shall provide directory iterator types for traversing directory contents.

.. comp_req:: File I/O Operations
   :id: comp_req__filesystem__file_io
   :reqtype: Functional
   :security: NO
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__filesystem_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_filesystem[version==1]

   The Filesystem library shall provide functionality for reading from and writing to files, including buffered I/O operations.

.. comp_req:: Atomic File Update
   :id: comp_req__filesystem__atomic_file_update
   :reqtype: Functional
   :security: NO
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__filesystem_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_filesystem[version==1]

   The Filesystem library shall provide an atomic file update operation for regular files that stages written data in a temporary file, 
   synchronizes the data to storage, and atomically replaces the target file upon closing, or removes the temporary file and leaves the target file unchanged if an error occurs.

.. comp_req:: Regular File Opening
   :id: comp_req__filesystem__regular_file_open
   :reqtype: Functional
   :security: YES
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__filesystem_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_filesystem[version==1]

   The Filesystem library shall provide opening a file that returns an error without blocking when the file is not
   a regular file.

.. comp_req:: Fully testable public API
   :id: comp_req__filesystem__full_testability
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__filesystem_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_filesystem[version==1]

   The public API of the library shall support dependency injection with test doubles.

   Note: This enables full testability of the user code.

.. comp_req:: File Utility Functions
   :id: comp_req__filesystem__file_utils
   :reqtype: Functional
   :security: NO
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__filesystem_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_filesystem[version==1]

   The Filesystem library shall provide file and directory utility operations for creating directories with explicit permissions, 
   changing and validating file group ownership, creating and opening uniquely named temporary files, comparing the contents of two regular files, and synchronizing directory entries to storage.

.. comp_req:: Mock and Fake Implementations
   :id: comp_req__filesystem__mock_fake
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :derived_from: feat_req__baselibs__filesystem_library[version==2]
   :status: valid
   :version: 1
   :satisfied_by: comp__baselibs_filesystem[version==1]

   The Filesystem library shall provide mock and fake implementations for unit testing and validation.

Assumptions of Use (AoU)
========================

.. aou_req:: Low-Level Use Only
   :id: aou_req__filesystem__low_level_use_only
   :reqtype: Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   Users shall use this library only when they need to manipulate files, directories, and paths at the operating system level beyond what higher-level storage abstractions provide, accepting reduced portability to other platforms.

.. aou_req:: Supported Path Formats
   :id: aou_req__filesystem__supported_path_formats
   :reqtype: Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   Users shall not use Windows paths with this library.

.. aou_req:: Error Handling
   :id: aou_req__filesystem__error_handling
   :reqtype: Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   Users shall handle all function return values and take appropriate action on errors.

.. aou_req:: Path Validation
   :id: aou_req__filesystem__path_validation
   :reqtype: Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   User shall ensure that all paths passed to the filesystem library are valid and originate from trusted sources.

   Note: The library does not perform any path sanitization or validation.

.. aou_req:: Thread Safety
   :id: aou_req__filesystem__thread_safety
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   Users shall implement appropriate synchronization mechanisms when accessing shared filesystem resources concurrently.

.. aou_req:: Performance
   :id: aou_req__filesystem__performance
   :reqtype: Non-Functional
   :security: NO
   :safety: ASIL_B
   :status: valid
   :version: 1

   Users shall not assume any performance characteristics.

   Note: Filesystem operations are subject to underlying OS and storage performance.

.. needextend:: c.this_doc() and (type == "comp_req" or type == "aou_req")
   :+tags: baselibs, filesystem
