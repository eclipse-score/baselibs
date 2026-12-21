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

Writer
======

JSON writing is implemented jointly by the JSON-Wrapper and vaJson.
The JSON-Wrapper traverses the data model, formats numbers and reports file, stream, invalid-number and invalid-string errors.
vaJson provides the output layout and string escaping described below.

Layout
------

The vaJson writer writes a JSON document to an output stream in one of two layouts.
The compact layout omits all insignificant whitespace.
The pretty-printed layout starts each element on a new line, indents nested elements by four spaces per level and
writes empty objects and arrays as ``{}`` and ``[]``.
The two layouts differ only in whitespace.

Encoding
--------

The vaJson writer writes strings and object member names as JSON string literals.
It escapes the quotation mark, the reverse solidus and the control characters U+0000 to U+001F.
Control characters without a two-character escape sequence are written as ``\uXXXX`` escape sequences.
All other characters are written unchanged, so that UTF-8 encoded strings stay UTF-8 encoded.
A string or object member name that is not well-formed UTF-8 according to RFC 3629 has no representation in RFC 8259.
The JSON-Wrapper does not write such a string and reports it as an error.

Numbers
-------

The JSON-Wrapper writes integers in decimal notation.
It writes a floating-point number as its shortest representation that reads back to the same value, which may use an exponent.
A floating-point number that is infinity or not a number has no representation in RFC 8259.
The JSON-Wrapper reports such a number as an error.

Error reporting
---------------

The JSON-Wrapper reports a failure of the output stream as an error.
It reports a number or a string that has no JSON representation as an error of a different kind.
