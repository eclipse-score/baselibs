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

JSON Component Detailed Design
==============================

.. document:: JSON Detailed Design
   :id: doc__json_detailed_design
   :status: draft
   :version: 1
   :safety: ASIL_B
   :security: YES
   :realizes: wp__sw_implementation[version==1]

Description
-----------

This is the detailed design of the JSON component, see :need:`doc__json_architecture`.
The component consists of the data model, the parser, the writer and the declarative conversion.
The parser and the writer do not depend on each other.
Both operate on the data model.

Units
-----

.. list-table::
   :header-rows: 1
   :widths: 20,25,55

   * - Part
     - Unit
     - Responsibility
   * - Data model
     - ``Any``, ``Object``, ``List``
     - Holds one JSON value, which may contain further values.
   * - Data model
     - ``Number``
     - Holds a number in an arithmetic type and converts it to the requested type.
   * - Data model
     - ``Null``
     - Represents the JSON value ``null``.
   * - Data model
     - ``Error``, ``ErrorDomain``
     - Define the errors that the component reports.
   * - Parser
     - ``IJsonParser``, ``JsonParser``
     - Public parser interface and its implementation.
   * - Parser
     - ``AnyTreeBuilder``
     - Builds the data model from parser events and enforces the limits on the data model.
   * - Parser
     - ``StructureParser``
     - Reads the tokens of a JSON document and reports each element as an event.
   * - Parser
     - ``StructureValidator``
     - Checks the order of the tokens of a JSON document.
   * - Parser
     - ``JsonData``
     - Holds the JSON data of a file or a buffer and the buffer for the current string.
   * - Parser
     - ``JsonOps``
     - Reads characters and character sequences from the JSON data.
   * - Parser
     - ``JsonNumber``, ``NumberParser``
     - Check the grammar of a number and convert it to an arithmetic type.
   * - Writer
     - ``IJsonWriter``, ``JsonWriter``
     - Public writer interface and its implementation.
   * - Writer
     - ``Serializer``
     - Traverses the data model, writes numbers and reports errors.
   * - Writer
     - ``FormattingWriter``
     - Writes the structural characters in the compact or the pretty-printed layout.
   * - Writer
     - ``EscapedJsonString``
     - Writes a string with the escape sequences of RFC 8259.
   * - Parser and writer
     - UTF-8 validation
     - Checks that a string is well-formed UTF-8 according to RFC 3629.
   * - Declarative conversion
     - ``JsonSerializer``
     - Converts between user-defined types and the data model.
   * - Test support
     - ``IJsonParserMock``, ``IJsonWriterMock``
     - Test doubles of the public interfaces.
   * - Test support
     - ``_json`` literal
     - Creates a data model from a string literal in tests.

Static View
-----------

.. uml:: class_diagram.puml

Data Model
----------

``Any`` holds exactly one of the JSON value types: object, list, string, number, boolean or null.
An object is a map from member names to values, and a list is a sequence of values.
Objects and lists are owned through pointers, because they contain values themselves.
The data model returns references to nested objects and lists, not pointers.
A data model can be moved, and it is copied only by an explicit clone.
Destruction, cloning and comparison of a data model are recursive.

Parser
------

.. uml::

   @startuml
   hide footbox

   participant "JsonParser" as Parser
   participant "JsonData" as Data
   participant "AnyTreeBuilder\n(StructureParser)" as Builder
   participant "JsonOps" as Ops
   participant "StructureValidator" as Validator

   alt FromFile
     Parser -> Data : FromFile(path, maximum size)
   else FromBuffer
     Parser -> Data : JsonData(buffer)
   end
   Parser -> Builder : GetData()
   Builder -> Builder : Parse()
   loop until the end of the document or an error
     Builder -> Ops : skip whitespace and take the next character
     Builder -> Validator : check that the token is allowed here
     Builder -> Builder : event handler adds the element to the data model
   end
   Builder --> Parser : data model or error
   @enduml

Reading the input
^^^^^^^^^^^^^^^^^

A file is read completely into memory before it is parsed.
Reading fails with an I/O error if the path does not refer to a regular file, if the file cannot be read or if the file is larger than 64 MiB.
A buffer is parsed in place and is not copied.
A UTF-8 byte order mark at the start of the JSON data is skipped.

Grammar
^^^^^^^

``StructureParser`` processes a document from its start to its end without recursion.
``StructureValidator`` keeps the open objects and lists and rejects a token that is not allowed at its position.
A document that is empty or that ends before all objects and lists are closed is rejected.

Strings
^^^^^^^

The parser decodes the two-character escape sequences and the ``\uXXXX`` escape sequences before it reports a string or a member name.
An escaped code point is reported UTF-8 encoded, and a UTF-16 surrogate pair is combined into the single code point it denotes.
The parser rejects malformed escape sequences, unpaired surrogates, unescaped control characters and bytes that are not well-formed UTF-8.

Numbers
^^^^^^^

``JsonNumber`` accepts the number grammar of RFC 8259 and hexadecimal integers.
``NumberParser`` converts decimal integers with base 10, hexadecimal integers with base 16 and floating-point numbers with the C standard library.
Floating-point conversion depends on the numeric locale, see :need:`aou_req__json__numeric_locale`.
A number is stored in the first type of the following sequence that can hold it: unsigned integers of increasing width, signed integers of increasing width, double.
A decimal integer outside the 64-bit range is therefore stored as a double and can lose precision.
A number that none of these types can hold is rejected.

Events
^^^^^^

``StructureParser`` reports each element through a virtual event handler: null, boolean, number, string, member name, start and end of an object, start and end of a list.
Each event handler returns whether parsing continues, stops or fails.
``AnyTreeBuilder`` rejects a second member with the same name in one object.

Limits
^^^^^^

Each parse call creates its own ``AnyTreeBuilder``, so no limit counter is carried over to a later call.
The builder keeps the open objects and lists on a stack, whose size is the nesting depth.
It rejects a new object or list if the stack already holds 64 entries, before the new container is added to the data model.
``StructureValidator`` may at that point hold one additional open container.
Therefore partial and complete data models contain at most 64 nested containers.
The builder also counts the values and rejects the value that exceeds 1048576.

The nesting depth limit is not a platform-qualified stack bound, see :need:`aou_req__json__stack_budget`.
The limits do not apply to a data model that the application creates or modifies.

Errors
^^^^^^

The parser returns either the complete data model or an error, never a partial data model.
It reports an I/O error for a file that cannot be read and a parsing error for JSON data that it rejects.

Writer
------

``JsonWriter`` writes a data model to a buffer or to a file, in the pretty-printed layout by default or in the compact layout.
A file is either written directly or, if file synchronization is requested, replaced by an atomic update.

``Serializer`` traverses the data model recursively.
It writes integers in decimal notation and a floating-point number as its shortest representation that reads back to the same value.

``FormattingWriter`` omits all insignificant whitespace in the compact layout.
In the pretty-printed layout it starts each element on a new line, indents nested elements by four spaces per level and writes empty objects and lists as ``{}`` and ``[]``.

``EscapedJsonString`` escapes the quotation mark, the reverse solidus and the control characters U+0000 to U+001F.
Control characters without a two-character escape sequence are written as ``\uXXXX`` escape sequences.
All other characters are written unchanged.

The writer reports an I/O error if the file cannot be opened or updated, or if the output stream fails.
It reports an invalid value error for a floating-point number that is infinity or not a number, and for a string or member name that is not well-formed UTF-8.

Declarative Conversion
----------------------

``JsonSerializer`` converts booleans, numbers, strings, lists, optional values and visitable structures to and from the data model.
A type can provide its own conversion.
A failed conversion of a structure returns an error that names the failing field.

Concurrency
-----------

The component has no mutable global or static state and needs no initialization.
Parse and write operations on separate data therefore do not interfere with each other.

Design Decisions
----------------

* The parser reports events instead of creating the data model itself, so that the grammar check does not depend on the data model.
* The event handlers are virtual functions.
  This avoids templates in the parser at the cost of a call through the virtual method table.
* The compact and the pretty-printed layout are produced by the same traversal, so that they differ only in whitespace.
* The public parser and writer are interfaces, so that users can replace them by test doubles.

Used Libraries
--------------

* The C++ standard library.
* ``score/result`` for error reporting.
* ``score/filesystem`` for reading and writing files.
* ``score/string_manipulation`` for the member names of objects.
* ``score/language/futurecpp`` for backports of newer standard library facilities and for assertions.
* ``score/language/safecpp`` for null-terminated string views.
* ``score/static_reflection_with_serialization`` for the declarative conversion.
