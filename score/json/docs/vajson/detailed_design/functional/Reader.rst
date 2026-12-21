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

Reader
======

These are the functionalities of the JSON reader.

Deserialization
---------------
..
  DesignFeature:: DSGN-JSON-Reader-Deserialization
    :safety: ASIL_D
    :trace: CREQ-Json-Deserialization, CREQ-Json-Concurrency

Reading of JSON documents is done by the class score::json::internal::parser::StructureParser by implementing a SAX-style JSON parser.
The JSON data must be provided to the parser as

* a path to a file together with the maximum size of the file, or
* a character buffer.

Reading from a file fails if the path does not refer to a regular file, if the file cannot be read or if the file is
larger than the maximum size.
The number of concurrently parsed documents is not restricted by vaJson.

Sequences
^^^^^^^^^

.. uml::

    @startuml
    !include diagrams/sequences.puml
    @enduml

Encoding
--------
..
  DesignFeature:: DSGN-JSON-Reader-Encoding
    :safety: ASIL_D
    :trace: CREQ-Json-Unicode

JSON syntax is ASCII-based, but JSON strings can contain UTF-8 encoded characters.
The score::json::internal::parser::StructureParser decodes JSON string escapes, including the two-character escapes and the ``\uXXXX`` escapes, before reporting strings and keys to the event handler.
An escaped code point is reported UTF-8 encoded, and a UTF-16 surrogate pair is combined into the single code point it denotes.
Bytes present directly in a string or key must form well-formed UTF-8 according to RFC 3629, otherwise the parser reports a parsing error.
Well-formed UTF-8 is passed through without transcoding.


Data Items
----------
..
  DesignFeature:: DSGN-JSON-Reader-Data-Items
    :safety: ASIL_D
    :trace:  CREQ-Json-EventCallbacks, DSGN-Concept-Polymorphism, DSGN-Concept-ProprietaryJson

The parser creates events for each detected JSON element of the input data and reports them to an event handler that
must be implemented by the application.
The event handler must inherit from score::json::internal::parser::StructureParser and must implement the following functions:

* "null" is reported to the applications event handler by calling ``OnNull()``
* "true" is reported to the applications event handler by calling ``OnBool(bool)``
* "false" is reported to the applications event handler by calling ``OnBool(bool)``
* A number is reported to the applications event handler by calling ``OnNumber(score::json::internal::parser::JsonNumber)``
* A string is reported to the applications event handler by calling ``OnString(CStringView)``
* A key is reported to the applications event handler by calling ``OnKey(CStringView)``
* The start of an object is reported to the applications event handler by calling ``OnStartObject()``
* The end of an object is reported to the applications event handler by calling ``OnEndObject()``
* The start of an array is reported to the applications event handler by calling ``OnStartArray()``
* The end of an array is reported to the applications event handler by calling ``OnEndArray()``

Each function returns a ``score::Result<score::json::internal::parser::ParserState>`` to report errors and to indicate whether the parser shall go on (``score::json::internal::parser::ParserState::kRunning``) or stop (``score::json::internal::parser::ParserState::kFinished``).

A hierarchical parser can be implemented by the application by letting the event handler delegate events to further
classes depending on the last event.
A single parser processes a document from its start to its end, because it checks the structure of the whole document.


Number formatting
-----------------
..
  DesignFeature:: DSGN-JSON-Reader-Number-Formatting
    :safety: ASIL_D
    :trace: CREQ-Json-Deserialization

A number in the document is reported to the applications event handler by calling OnNumber().
The parameter of the function (score::json::internal::parser::JsonNumber) contains the number and can provide it in different formats to the application:

* unsigned int (any unsigned integer smaller or equal to unsigned long long int)
* signed int (any signed integer smaller or equal to long long int)
* float
* double


Error reporting
---------------
..
  DesignFeature:: DSGN-JSON-Reader-Error-Reporting
    :safety: ASIL_D
    :trace: CREQ-Json-Validation

Upon detection of an error, the parser returns from Parse() with a score::Result<void> that holds the error of the
JSON library that describes it.
