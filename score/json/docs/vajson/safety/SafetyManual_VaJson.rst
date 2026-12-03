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

********************
Safety Manual VaJson
********************

Vector created the safety manual below for the standalone VaJson product.
It is retained as upstream evidence.
The commented block is the upstream text and is not rendered.

The assumptions that users of the JSON component must fulfill are the Assumptions of Use of the JSON component:

* :need:`aou_req__json__data_integrity`
* :need:`aou_req__json__access_control`
* :need:`aou_req__json__external_libraries`

The mapping of the upstream items to S-CORE needs is given in :doc:`SafetyAnalysis`.

..
    Assumed Safety Requirements
    ===========================

    This component assumes the following safety requirements:

    .. rst-class:: creq2tsr_table

    ============================== ==============================================================================  =======================  ======
    ID                             Safety Requirement                                                              Associated TSR           ASIL
    ============================== ==============================================================================  =======================  ======
    CREQ-Json-Validation           vaJson shall provide a service to check the well-formedness of JSON data.       TSR-112401, TSR-112402,  ASIL D
                                                                                                                   TSR-112404, TSR-112405,
                                                                                                                   TSR-112406, TSR-112407,
                                                                                                                   TSR-112408, TSR-112409
    CREQ-Json-Deserialization      vaJson shall provide a service to parse JSON data according to RFC8259.         TSR-112401, TSR-112402,  ASIL D
                                                                                                                   TSR-112404, TSR-112405,
                                                                                                                   TSR-112406, TSR-112407,
                                                                                                                   TSR-112408, TSR-112409
    CREQ-Json-EventCallbacks       vaJson shall provide a service to listen to events for every parsed JSON item.  TSR-112401, TSR-112402,  ASIL D
                                                                                                                   TSR-112404, TSR-112405,
                                                                                                                   TSR-112406, TSR-112407,
                                                                                                                   TSR-112408, TSR-112409
    CREQ-Json-Unicode              vaJson shall provide support for UTF-8 encoded strings.                         TSR-112401, TSR-112402,  ASIL D
                                                                                                                   TSR-112404, TSR-112405,
                                                                                                                   TSR-112406, TSR-112407,
                                                                                                                   TSR-112408, TSR-112409
    CREQ-Json-Concurrency          vaJson shall provide support for multiple JSON documents concurrently.          TSR-112401, TSR-112402,  ASIL D
                                                                                                                   TSR-112404, TSR-112405,
                                                                                                                   TSR-112406, TSR-112407,
                                                                                                                   TSR-112408, TSR-112409
    ============================== ==============================================================================  =======================  ======

    This component in addition to the assumed safety requirements ensures freedom from interference with respect to memory with up to ASIL D.


    Configuration Constraints
    =========================

    This component does not have configuration constraints.


    Additional Verification Measures
    ================================

    .. SMI:: SMI-JSON-InitializeJSONWithBuffer

       **The user of the embedded software shall ensure the integrity of the character buffer used to initialize vaJson where safety requirements are assumed.**

       During initialization of vaJson, a user-initialized character buffer can be passed. The Technical Reference uses ara::core::StringView and
       ara::core::Span<char> as an example.  If safety requirements are to be assumed, the user shall verify the data integrity of the provided character buffer.

       This SMI is required to ensure freedom from interference of vaJson.
       Verification can be performed e.g. by review.

    .. SMI:: SMI-JSON-InitializeJSONWithFilePath

       **The user of the embedded software shall ensure the integrity of a file whose path is used to initialize vaJson where safety requirements are assumed.**

       During initialization of vaJson, a file path can be passed. If safety requirements are to be assumed, the user shall verify the integrity of
       the file to which the path points. The file's integrity must be ensured for as long as the JsonData or ParserFile object exists.

       Verification can be performed e.g. by review, verifying that the file integrity is guaranteed by the file system and the OS.

    Safety Requirements Required From Other Components
    ==================================================

    .. SMI:: SMI-JSON-PRIVATE-LibVac

       **This component requires common types/API functionality as an assumed safety requirement (TSR-112401, TSR-112402, TSR-112404-TSR-112409) from LibVac.**

       The used libvac library shall provide common types/API functionality as safety requirement.
       If the libvac library from the embedded software is used, this dependency  is fulfilled.

    .. SMI:: SMI-JSON-PRIVATE-LibOsAbstraction

       **This component requires general OS related functionality as an assumed safety requirement (TSR-112401, TSR-112402, TSR-112404-TSR-112409) from LibOsAbstraction.**

       This includes functionality for converting integers between host and network byte order.

       The used libosabstraction library shall provide functionality byte order conversions as safety requirement.
       If the libosabstraction library from the embedded software is used, this dependency is fulfilled.

    .. SMI:: SMI-JSON-PRIVATE-CharacterConversion

       **This component requires conversions of primitive types to strings as an assumed safety requirement (TSR-112401, TSR-112402, TSR-112404-TSR-112409) from CharacterConversion.**

       The used characterconversion library shall provide functionality to perform conversions between primitive types and strings.
       If the characterconversion library from the embedded software is used, this dependency is fulfilled.



    Dependencies to Hardware
    ========================

    This component does not use a direct hardware interface.
