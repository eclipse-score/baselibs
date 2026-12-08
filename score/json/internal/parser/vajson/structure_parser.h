/********************************************************************************
 * Copyright (c) 2026 Contributors to the Eclipse Foundation
 *
 * See the NOTICE file(s) distributed with this work for additional
 * information regarding copyright ownership.
 *
 * This program and the accompanying materials are made available under the
 * terms of the Apache License Version 2.0 which is available at
 * https://www.apache.org/licenses/LICENSE-2.0
 *
 * SPDX-License-Identifier: Apache-2.0
 ********************************************************************************/
/// @file
/// @brief  A SAX-Style JSON parser.
///
/// @details  Parses JSON text from memory and sends events synchronously to the derived class.

#ifndef SCORE_JSON_INTERNAL_PARSER_VAJSON_STRUCTURE_PARSER_H
#define SCORE_JSON_INTERNAL_PARSER_VAJSON_STRUCTURE_PARSER_H

#include <cstdint>

#include "score/json/internal/parser/vajson/json_number.h"
#include "score/json/internal/parser/vajson/json_ops.h"
#include "score/json/internal/parser/vajson/parser_state.h"
#include "score/json/internal/parser/vajson/structure_validator.h"
#include "score/json/internal/parser/vajson/types.h"

namespace score
{
namespace json
{
namespace vajson
{
namespace internal
{

/// @brief           A SAX-style JSON parser that reports each JSON element to the callbacks of the derived class.
/// @details         Not thread-safe.
///                  Objects that refer to the same JsonData must not be used concurrently.
/// @trace           DSGN-JSON-Reader-Data-Items
class StructureParser
{
  public:
    /// @brief           Constructs a StructureParser
    /// @param[in]       doc
    ///                  JSON document to parse. Must outlive the parser.
    explicit StructureParser(JsonData& doc) noexcept;

    /// @brief           Deleted copy constructor
    StructureParser(const StructureParser&) = delete;
    /// @brief           Deleted move constructor
    StructureParser(StructureParser&&) = delete;

    /// @brief           Deleted copy assignment
    StructureParser& operator=(const StructureParser&) = delete;

    /// @brief           Deleted move assignment
    StructureParser& operator=(StructureParser&&) = delete;

    /// @brief           Default destructor
    virtual ~StructureParser() noexcept = default;

    /// @brief           Parses the file until the current parser is finished
    /// @return          The empty Result, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  if parsing has failed due to invalid JSON data.
    /// @error           Any error returned by a callback.
    auto Parse() noexcept -> Result<void>;

  private:
    /// @brief           Called for a null value
    /// @return          The parser state, or an error that aborts parsing.
    virtual auto OnNull() noexcept -> ParserResult = 0;

    /// @brief           Called for a boolean value
    /// @return          The parser state, or an error that aborts parsing.
    virtual auto OnBool(bool) noexcept -> ParserResult = 0;  // NOLINT(readability/casting)

    /// @brief           Called for a number value
    /// @return          The parser state, or an error that aborts parsing.
    virtual auto OnNumber(JsonNumber) noexcept -> ParserResult = 0;

    /// @brief           Called for a string value
    /// @details         The provided StringView is only valid until any other method or parser operating on the same
    ///                  document is called.
    /// @return          The parser state, or an error that aborts parsing.
    virtual auto OnString(CStringView) noexcept -> ParserResult = 0;

    /// @brief           Called for an object key
    /// @details         The provided StringView is only valid until any other method or parser operating on the same
    ///                  document is called.
    /// @return          The parser state, or an error that aborts parsing.
    virtual auto OnKey(CStringView) noexcept -> ParserResult = 0;

    /// @brief           Called for the start of an object
    /// @return          The parser state, or an error that aborts parsing.
    virtual auto OnStartObject() noexcept -> ParserResult = 0;

    /// @brief           Called for the end of an object
    /// @return          The parser state, or an error that aborts parsing.
    virtual auto OnEndObject() noexcept -> ParserResult = 0;

    /// @brief           Called for the start of an array
    /// @return          The parser state, or an error that aborts parsing.
    virtual auto OnStartArray() noexcept -> ParserResult = 0;

    /// @brief           Called for the end of an array
    /// @return          The parser state, or an error that aborts parsing.
    virtual auto OnEndArray() noexcept -> ParserResult = 0;

    /// @brief           Returns a reference to the Json file
    /// @return          Reference to the Json file.
    auto GetJsonDocument() noexcept -> JsonData&;

    /// @brief           Parses a "null" value
    /// @return          The Result of the callback, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  if no valid 'null' literal was encountered.
    auto ParseNull() noexcept -> ParserResult;

    /// @brief           Parses a "true" value
    /// @return          The Result of the callback, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  if no valid string was encountered.
    auto ParseTrue() noexcept -> ParserResult;

    /// @brief           Parses a "false" value
    /// @return          The Result of the callback, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  if the 'false' literal cannot be parsed
    auto ParseFalse() noexcept -> ParserResult;

    /// @brief           Parses a number value
    /// @param[in]       cur
    ///                  The current character.
    /// @return          The Result of the callback, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  if the number literal cannot be parsed
    auto ParseNumber(char cur) noexcept -> ParserResult;

    /// @brief           Parses a string value
    /// @return          The Result of the callback, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  if the next token is no valid string.
    auto ParseString() noexcept -> ParserResult;

    /// @brief           Parses an unescaped string value
    /// @param[in]       string
    ///                  The unescaped string to parse.
    /// @return          The Result of the callback, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  if the next token is no valid string.
    auto ParseUnescapedString(CStringView string) noexcept -> ParserResult;

    /// @brief           Parses a JSON string and removes JSON escape characters
    /// @return          A string view into the parsed string, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  if an invalid JSON string was encountered.
    auto ReadJsonString() noexcept -> Result<CStringView>;

    /// @brief           Unescapes a single character of a two character escape sequence
    /// @param[in]       escaped
    ///                  The character to unescape.
    /// @return          The unescaped character.
    /// @error           score::json::Error::kParsingError
    ///                  If an unknown escape sequence was encountered
    static auto UnescapeChar(char escaped) noexcept -> Result<char>;

    /// @brief           Decodes an escape sequence and appends the decoded characters to a buffer
    /// @details         A decoded code point is appended UTF-8 encoded.
    /// @param[in]       escaped
    ///                  The character following the backslash.
    /// @param[in,out]   buffer
    ///                  The buffer to append to.
    /// @return          An empty Result, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  If an unknown or malformed escape sequence was encountered
    /// @pre             The backslash has already been consumed.
    auto Unescape(char escaped, String& buffer) noexcept -> Result<void>;

    /// @brief           Decodes a \\uXXXX escape sequence into a Unicode code point
    /// @details         A high surrogate must be followed by a \\uXXXX escaped low surrogate, both are combined into
    ///                  a single code point, cf. RFC 8259, section 7.
    /// @return          The decoded code point, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  If the escape sequence is malformed or encodes an unpaired surrogate
    /// @pre             The backslash and the 'u' have already been consumed.
    auto UnescapeCodePoint() noexcept -> Result<std::uint32_t>;

    /// @brief           Reads the \\uXXXX escaped low surrogate that completes a surrogate pair
    /// @return          The decoded low surrogate, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  If no \\uXXXX escape follows, or if it does not encode a low surrogate
    /// @pre             A high surrogate has already been decoded.
    auto ReadLowSurrogate() noexcept -> Result<std::uint32_t>;

    /// @brief           Reads the four hexadecimal digits of a \\uXXXX escape sequence
    /// @return          The decoded UTF-16 code unit, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  If the four characters are no hexadecimal digits
    /// @pre             The backslash and the 'u' have already been consumed.
    auto ReadCodeUnit() noexcept -> Result<std::uint32_t>;

    /// @brief           Parses the start of an Object
    /// @return          The Result of the callback, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  if the object cannot be opened
    auto ParseStartObject() noexcept -> ParserResult;

    /// @brief           Parses the end of an Object
    /// @return          The Result of the callback, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  If no end of an object can be parsed
    auto ParseEndObject() noexcept -> ParserResult;

    /// @brief           Parses the start of an Array
    /// @return          The Result of the callback, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  If no end of an object can be parsed
    auto ParseStartArray() noexcept -> ParserResult;

    /// @brief           Parses the end of an Array
    /// @return          The Result of the callback, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  If no end of an object can be parsed
    auto ParseEndArray() noexcept -> ParserResult;

    /// @brief           Parses a comma in a list/object
    /// @return          kRunning if the comma is allowed at the current position, or an error.
    /// @error           score::json::Error::kParsingError
    ///                  if the comma is outside of an array or object, or follows a key
    auto ParseComma() noexcept -> ParserResult;

    /// @brief           Parses any JSON value
    /// @return          kRunning if the parser has not finished yet, kFinished if the end of the file is reached, or an
    ///                  error.
    /// @error           score::json::Error::kParsingError
    ///                  if the JSON data is invalid.
    /// @error           Any error returned by a callback.
    auto ParseValue() noexcept -> ParserResult;

    /// @brief           Parses a (more or less valid) number
    /// @param[in]       first
    ///                  The first character of the number.
    /// @return          The parsed number string.
    auto GetNumber(char first) noexcept -> CStringView;

    /// @brief           Operations on the JSON document
    JsonOps json_ops_;
    /// @brief           Checks the order of the parsed tokens
    StructureValidator structure_validator_{};
};

}  // namespace internal
}  // namespace vajson
}  // namespace json
}  // namespace score
#endif  // SCORE_JSON_INTERNAL_PARSER_VAJSON_STRUCTURE_PARSER_H
