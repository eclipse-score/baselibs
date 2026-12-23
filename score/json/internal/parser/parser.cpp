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

#include "score/json/internal/parser/parser.h"

#include "score/assert.hpp"
#include "score/json/error.h"
#include "score/json/internal/parser/json_number.h"
#include "score/json/internal/utf8/utf8_validation.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace score::json::internal::parser
{
namespace
{

/// @brief Maximum number of nested arrays and objects, including the root container.
/// @details This is a policy value, not a platform-qualified stack bound.
constexpr std::size_t kMaxNestingDepth{64U};

/// @brief Maximum number of values in a document, including the root and all containers, excluding member names.
/// @details Bounds the heap memory of the parsed tree.
constexpr std::size_t kMaxValueCount{std::size_t{1U} << 20U};

/// @brief Initial capacity of the string buffer
constexpr std::size_t kStringBufferSize{1024U};

constexpr std::string_view kUtf8ByteOrderMark{"\xEF\xBB\xBF"};
constexpr std::string_view kWhitespaceCharacters{" \n\r\t"};
/// @brief Characters that end a number
constexpr std::string_view kNumberDelimiters{",}] \n\r\t"};

/// @brief Number of hexadecimal digits of a \\uXXXX escape sequence
constexpr std::size_t kHexDigitsPerEscape{4U};
/// @brief Number of bits encoded by a single hexadecimal digit
constexpr std::uint32_t kHexDigitWidth{4U};
/// @brief Value of the first hexadecimal digit represented by a letter
constexpr std::uint32_t kHexadecimalLetterOffset{10U};
/// @brief First code point that UTF-8 encodes in more than a single byte
constexpr std::uint32_t kMultiByteFirst{0x80U};
/// @brief First code point that UTF-8 encodes in three bytes
constexpr std::uint32_t kThreeByteFirst{0x800U};
/// @brief First code point that UTF-8 encodes in four bytes, and that UTF-16 encodes as a surrogate pair
constexpr std::uint32_t kSupplementaryPlaneFirst{0x10000U};
/// @brief Marker bits of the leading byte of a two byte UTF-8 sequence
constexpr std::uint32_t kTwoByteMarker{0xC0U};
/// @brief Marker bits of the leading byte of a three byte UTF-8 sequence
constexpr std::uint32_t kThreeByteMarker{0xE0U};
/// @brief Marker bits of the leading byte of a four byte UTF-8 sequence
constexpr std::uint32_t kFourByteMarker{0xF0U};
/// @brief Marker bits of a UTF-8 continuation byte
constexpr std::uint32_t kContinuationMarker{0x80U};
/// @brief Mask of the code point bits carried by a UTF-8 continuation byte
constexpr std::uint32_t kContinuationMask{0x3FU};
/// @brief Number of bits a UTF-8 continuation byte contributes to the code point
constexpr std::uint32_t kContinuationWidth{6U};
/// @brief First code unit of the UTF-16 high surrogate range
constexpr std::uint32_t kHighSurrogateFirst{0xD800U};
/// @brief First code unit of the UTF-16 low surrogate range
constexpr std::uint32_t kLowSurrogateFirst{0xDC00U};
/// @brief Last code unit of the UTF-16 surrogate range
constexpr std::uint32_t kSurrogateLast{0xDFFFU};
/// @brief Number of bits a high surrogate contributes to the code point
constexpr std::uint32_t kSurrogateWidth{10U};
/// @brief Error message for a high surrogate that is not completed by a low surrogate
constexpr std::string_view kMissingLowSurrogate{"Unicode escape: High surrogate is not followed by a low surrogate!"};
/// @brief First character that RFC 8259, section 7 allows to appear unescaped in a JSON string
constexpr std::char_traits<char>::int_type kFirstUnescapedCharacter{0x20};

/// @brief Returns true for the characters U+0000 to U+001F, which must be escaped in a JSON string
auto IsControlCharacter(const char character) noexcept -> bool
{
    return std::char_traits<char>::to_int_type(character) < kFirstUnescapedCharacter;
}

/// @brief Returns the value of a hexadecimal digit, or nothing if the character is none
auto HexDigitValue(const char digit) noexcept -> std::optional<std::uint32_t>
{
    std::optional<std::uint32_t> ret_val{};
    const auto value = std::char_traits<char>::to_int_type(digit);
    if ((value >= '0') && (value <= '9'))
    {
        ret_val = static_cast<std::uint32_t>(value - '0');
    }
    else if ((value >= 'a') && (value <= 'f'))
    {
        ret_val = static_cast<std::uint32_t>(value - 'a') + kHexadecimalLetterOffset;
    }
    else if ((value >= 'A') && (value <= 'F'))
    {
        ret_val = static_cast<std::uint32_t>(value - 'A') + kHexadecimalLetterOffset;
    }
    else
    {
        // The character is no hexadecimal digit.
    }
    return ret_val;
}

auto IsHighSurrogate(const std::uint32_t code_unit) noexcept -> bool
{
    return (code_unit >= kHighSurrogateFirst) && (code_unit < kLowSurrogateFirst);
}

auto IsLowSurrogate(const std::uint32_t code_unit) noexcept -> bool
{
    return (code_unit >= kLowSurrogateFirst) && (code_unit <= kSurrogateLast);
}

/// @brief Combines a UTF-16 surrogate pair into the code point it denotes
auto CombineSurrogatePair(const std::uint32_t high_surrogate, const std::uint32_t low_surrogate) noexcept
    -> std::uint32_t
{
    return kSupplementaryPlaneFirst +
           (((high_surrogate - kHighSurrogateFirst) << kSurrogateWidth) + (low_surrogate - kLowSurrogateFirst));
}

/// @brief Appends a code point, which must not be a surrogate, to a buffer, encoded as UTF-8
void AppendUtf8(const std::uint32_t code_point, std::string& buffer) noexcept
{
    const auto append = [&buffer](const std::uint32_t byte) noexcept {
        buffer.push_back(std::char_traits<char>::to_char_type(static_cast<std::int32_t>(byte)));
    };

    if (code_point < kMultiByteFirst)
    {
        append(code_point);
    }
    else if (code_point < kThreeByteFirst)
    {
        append(kTwoByteMarker | (code_point >> kContinuationWidth));
        append(kContinuationMarker | (code_point & kContinuationMask));
    }
    else if (code_point < kSupplementaryPlaneFirst)
    {
        append(kThreeByteMarker | (code_point >> (2U * kContinuationWidth)));
        append(kContinuationMarker | ((code_point >> kContinuationWidth) & kContinuationMask));
        append(kContinuationMarker | (code_point & kContinuationMask));
    }
    else
    {
        append(kFourByteMarker | (code_point >> (3U * kContinuationWidth)));
        append(kContinuationMarker | ((code_point >> (2U * kContinuationWidth)) & kContinuationMask));
        append(kContinuationMarker | ((code_point >> kContinuationWidth) & kContinuationMask));
        append(kContinuationMarker | (code_point & kContinuationMask));
    }
}

/// @brief Returns the character that a two character escape sequence denotes
auto UnescapeCharacter(const char escaped) noexcept -> score::Result<char>
{
    score::Result<char> ret_val{escaped};
    switch (std::char_traits<char>::to_int_type(escaped))
    {
        case std::char_traits<char>::to_int_type('b'):
            ret_val = '\b';
            break;
        case std::char_traits<char>::to_int_type('f'):
            ret_val = '\f';
            break;
        case std::char_traits<char>::to_int_type('n'):
            ret_val = '\n';
            break;
        case std::char_traits<char>::to_int_type('r'):
            ret_val = '\r';
            break;
        case std::char_traits<char>::to_int_type('t'):
            ret_val = '\t';
            break;
        case std::char_traits<char>::to_int_type('\\'):
        case std::char_traits<char>::to_int_type('/'):
        case std::char_traits<char>::to_int_type('"'):
            break;
        default:
            ret_val = score::MakeUnexpected(Error::kParsingError, "Unknown escape sequence!");
            break;
    }
    return ret_val;
}

/// @brief Converts a number to the first of the listed types that can hold it
template <typename... NumberType>
// NOLINTNEXTLINE(bugprone-exception-escape) an exception terminates, as required by the safety concept
auto ConvertNumber(JsonNumber& value) noexcept -> score::Result<Number>
{
    std::optional<Number> number{};
    auto try_convert{[&number](auto result) -> bool {
        if (result.has_value())
        {
            number.emplace(result.value());
        }
        return result.has_value();
    }};

    // Coverity warning: The operands of a logical && or || shall be parenthesized if the operands contain binary
    // operators. Fold expression automatically sets parenthesis when expression is unfolded. In this case we are
    // using Unary right fold '(E op ...) becomes (E1 op (... op (En-1 op En)))'. That means for ConvertNumber<int,
    // float, double>(value) fold expression will be: ( (try_convert(value.As<int>())) || (
    // (try_convert(value.As<float>())) || (try_convert(value.As<double>())) ) )
    // coverity[autosar_cpp14_a5_2_6_violation]
    static_cast<void>(((try_convert(value.As<NumberType>())) || ...));
    if (!number.has_value())
    {
        return score::MakeUnexpected(Error::kParsingError,
                                     "Number is outside the range of all supported number types.");
    }
    return *number;
}

/// @brief Reads a JSON document and builds the data model while checking its grammar and limits.
class Parser final
{
  public:
    explicit Parser(std::string_view document) noexcept;

    /// @brief Parses the document given to the constructor, must be called only once
    auto Parse() noexcept -> score::Result<Any>;

  private:
    /// @brief The innermost object or list that a value is added to
    using Container = std::variant<Object*, List*>;

    /// @brief Parses the token at the current position, which must not be the end of the document
    auto ParseToken() noexcept -> score::Result<void>;
    /// @brief Parses a literal whose first character has been consumed
    auto ParseLiteral(std::string_view rest, Any value, std::string_view error_message) noexcept -> score::Result<void>;
    /// @brief Parses a number whose first character has been consumed
    auto ParseNumber(char first) noexcept -> score::Result<void>;
    /// @brief Parses a string value or a member name, whose opening quotation mark has been consumed
    auto ParseString() noexcept -> score::Result<void>;
    auto ParseComma() noexcept -> score::Result<void>;

    /// @brief Adds an empty object or list and makes it the innermost open container
    template <typename ContainerType>
    auto Open() noexcept -> score::Result<void>;
    /// @brief Closes the innermost open container, which must be of the given type
    template <typename ContainerType>
    auto Close(std::string_view mismatch_message) noexcept -> score::Result<void>;

    /// @brief Makes the buffered string the name of the next member of the innermost object
    auto AddKey() noexcept -> score::Result<void>;
    /// @brief Adds a value that is complete, i.e. no object or list that is still to be filled
    auto AddValue(Any value) noexcept -> score::Result<void>;
    /// @brief Adds a value to the data model and enforces the value count and unique member names
    auto Store(Any value) noexcept -> score::Result<Any*>;

    /// @brief Rule: a completed value is followed by a comma inside a container, or by the end of the document
    [[nodiscard]] auto CheckSeparated() const noexcept -> score::Result<void>;
    /// @brief Rules for the start of any value
    [[nodiscard]] auto CheckValueAllowed() const noexcept -> score::Result<void>;
    /// @brief Rule: the document consists of exactly one complete value
    [[nodiscard]] auto CheckEndOfDocument() const noexcept -> score::Result<void>;
    /// @brief Returns true if the innermost open container is of the given type
    template <typename ContainerType>
    [[nodiscard]] auto IsIn() const noexcept -> bool;

    /// @brief Skips whitespace, returns false at the end of the document
    auto SkipWhitespace() noexcept -> bool;
    /// @brief Consumes the next character if it equals the given one
    auto Skip(char character) noexcept -> bool;
    /// @brief Consumes and returns the next character
    auto Take() noexcept -> score::Result<char>;
    /// @brief Appends the characters up to the first delimiter or the end of the document to the buffer
    void ReadUntil(std::string_view delimiters) noexcept;

    /// @brief Reads a string up to its closing quotation mark and stores it unescaped in the buffer
    auto ReadString() noexcept -> score::Result<void>;
    /// @brief Reads a string up to the next quotation mark or backslash, which is returned but not consumed
    auto ReadUnescapedRun() noexcept -> score::Result<char>;
    /// @brief Decodes the escape sequence that follows a backslash and appends the result to the buffer
    auto Unescape(char escaped) noexcept -> score::Result<void>;
    /// @brief Decodes the code point of a \\uXXXX escape sequence, combining a surrogate pair
    auto ReadCodePoint() noexcept -> score::Result<std::uint32_t>;
    /// @brief Reads the \\uXXXX escaped low surrogate that must follow a high surrogate
    auto ReadLowSurrogate() noexcept -> score::Result<std::uint32_t>;
    /// @brief Reads the four hexadecimal digits of a \\uXXXX escape sequence
    auto ReadCodeUnit() noexcept -> score::Result<std::uint32_t>;

    /// @brief The unread part of the document
    std::string_view input_;
    /// @brief Holds the string or number that is currently being read
    std::string buffer_{};
    /// @brief The data model built so far
    Any root_{};
    /// @brief The open objects and lists, the innermost one last
    std::vector<Container> open_containers_{};
    /// @brief Name of the member whose value has not been added yet
    std::optional<std::string> key_{};
    /// @brief True if a value has been completed and no comma has followed yet
    bool value_completed_{false};
    /// @brief True if a comma requires another list value or object member
    bool comma_pending_{false};
    /// @brief Number of values added so far
    std::size_t value_count_{0U};
};

Parser::Parser(const std::string_view document) noexcept : input_{document}
{
    buffer_.reserve(kStringBufferSize);
    if (input_.substr(0U, kUtf8ByteOrderMark.size()) == kUtf8ByteOrderMark)
    {
        input_.remove_prefix(kUtf8ByteOrderMark.size());
    }
}

auto Parser::Parse() noexcept -> score::Result<Any>
{
    score::Result<void> status{};
    while (status.has_value() && SkipWhitespace())
    {
        status = ParseToken();
    }
    if (status.has_value())
    {
        status = CheckEndOfDocument();
    }

    if (!status.has_value())
    {
        return score::MakeUnexpected<Any>(status.error());
    }
    return std::move(root_);
}

auto Parser::ParseToken() noexcept -> score::Result<void>
{
    const char current{input_.front()};
    input_.remove_prefix(1U);

    score::Result<void> result{};
    switch (std::char_traits<char>::to_int_type(current))
    {
        case std::char_traits<char>::to_int_type('n'):
            result = ParseLiteral("ull", Any{Null{}}, "Expected 'null'");
            break;
        case std::char_traits<char>::to_int_type('t'):
            result = ParseLiteral("rue", Any{true}, "Expected 'true'");
            break;
        case std::char_traits<char>::to_int_type('f'):
            result = ParseLiteral("alse", Any{false}, "Expected 'false'");
            break;
        case std::char_traits<char>::to_int_type('"'):
            result = ParseString();
            break;
        case std::char_traits<char>::to_int_type('{'):
            result = Open<Object>();
            break;
        case std::char_traits<char>::to_int_type('}'):
            result = Close<Object>("Unexpected closing brace.");
            break;
        case std::char_traits<char>::to_int_type('['):
            result = Open<List>();
            break;
        case std::char_traits<char>::to_int_type(']'):
            result = Close<List>("Unexpected closing bracket.");
            break;
        case std::char_traits<char>::to_int_type(','):
            result = ParseComma();
            break;
        case std::char_traits<char>::to_int_type('-'):
        case std::char_traits<char>::to_int_type('0'):
        case std::char_traits<char>::to_int_type('1'):
        case std::char_traits<char>::to_int_type('2'):
        case std::char_traits<char>::to_int_type('3'):
        case std::char_traits<char>::to_int_type('4'):
        case std::char_traits<char>::to_int_type('5'):
        case std::char_traits<char>::to_int_type('6'):
        case std::char_traits<char>::to_int_type('7'):
        case std::char_traits<char>::to_int_type('8'):
        case std::char_traits<char>::to_int_type('9'):
            result = ParseNumber(current);
            break;
        default:
            result = score::MakeUnexpected(Error::kParsingError, "Got unknown JSON token.");
            break;
    }
    return result;
}

auto Parser::ParseLiteral(const std::string_view rest, Any value, const std::string_view error_message) noexcept
    -> score::Result<void>
{
    if (input_.substr(0U, rest.size()) != rest)
    {
        return score::MakeUnexpected(Error::kParsingError, error_message);
    }
    input_.remove_prefix(rest.size());
    return AddValue(std::move(value));
}

auto Parser::ParseNumber(const char first) noexcept -> score::Result<void>
{
    return CheckValueAllowed()
        .and_then([this, first]() noexcept {
            buffer_.assign(1U, first);
            ReadUntil(kNumberDelimiters);
            return JsonNumber::New(buffer_);
        })
        .and_then([](JsonNumber number) noexcept {
            // The smallest unsigned type that can hold the number is preferred over the signed types and double.
            return ConvertNumber<std::uint8_t,
                                 std::uint16_t,
                                 std::uint32_t,
                                 std::uint64_t,
                                 std::int8_t,
                                 std::int16_t,
                                 std::int32_t,
                                 std::int64_t,
                                 double>(number);
        })
        .and_then([this](Number number) noexcept {
            return AddValue(Any{number});
        });
}

auto Parser::ParseString() noexcept -> score::Result<void>
{
    return ReadString().and_then([this]() noexcept {
        static_cast<void>(SkipWhitespace());
        // A string that is followed by a colon is a member name.
        if (Skip(':'))
        {
            return AddKey();
        }
        // The string is only copied once it is known to be allowed, so that rejected input does not allocate.
        return CheckValueAllowed().and_then([this]() noexcept {
            return AddValue(Any{std::string{buffer_}});
        });
    });
}

auto Parser::ParseComma() noexcept -> score::Result<void>
{
    score::Result<void> result{};
    if (open_containers_.empty())
    {
        result = score::MakeUnexpected(Error::kParsingError, "Comma outside of an array or object.");
    }
    else if (key_.has_value())
    {
        result = score::MakeUnexpected(Error::kParsingError, "Expected a value after a key.");
    }
    else if (!value_completed_)
    {
        result = score::MakeUnexpected(Error::kParsingError, "Unexpected comma.");
    }
    else
    {
        value_completed_ = false;
        comma_pending_ = true;
    }
    return result;
}

template <typename ContainerType>
auto Parser::Open() noexcept -> score::Result<void>
{
    return CheckValueAllowed()
        .and_then([this]() noexcept -> score::Result<Any*> {
            if (open_containers_.size() >= kMaxNestingDepth)
            {
                return score::MakeUnexpected(Error::kParsingError, "Maximum nesting depth exceeded.");
            }
            return Store(Any{ContainerType{}});
        })
        .transform([this](Any* const value) noexcept {
            // The container is owned through a pointer, so its address is stable while its parent grows.
            open_containers_.emplace_back(&value->As<ContainerType>().value().get());
        });
}

template <typename ContainerType>
auto Parser::Close(const std::string_view mismatch_message) noexcept -> score::Result<void>
{
    score::Result<void> result{};
    if (!IsIn<ContainerType>())
    {
        result = score::MakeUnexpected(Error::kParsingError, mismatch_message);
    }
    else if (key_.has_value())
    {
        result = score::MakeUnexpected(Error::kParsingError, "Expected a value after a key.");
    }
    else if (comma_pending_)
    {
        result = score::MakeUnexpected(Error::kParsingError, "Expected a value after a comma.");
    }
    else
    {
        open_containers_.pop_back();
        value_completed_ = true;
    }
    return result;
}

auto Parser::AddKey() noexcept -> score::Result<void>
{
    return CheckSeparated().and_then([this]() noexcept {
        score::Result<void> result{};
        if (key_.has_value())
        {
            result = score::MakeUnexpected(Error::kParsingError, "Expected a value after a key.");
        }
        else if (!IsIn<Object>())
        {
            result = score::MakeUnexpected(Error::kParsingError, "Key outside of an object.");
        }
        else
        {
            key_.emplace(buffer_);
            comma_pending_ = false;
        }
        return result;
    });
}

auto Parser::AddValue(Any value) noexcept -> score::Result<void>
{
    return CheckValueAllowed()
        .and_then([this, &value]() noexcept {
            return Store(std::move(value));
        })
        .transform([this](Any*) noexcept {
            value_completed_ = true;
        });
}

auto Parser::Store(Any value) noexcept -> score::Result<Any*>
{
    if (value_count_ >= kMaxValueCount)
    {
        return score::MakeUnexpected(Error::kParsingError, "Maximum number of values exceeded.");
    }
    ++value_count_;
    comma_pending_ = false;

    if (open_containers_.empty())
    {
        root_ = std::move(value);
        return &root_;
    }

    if (auto* const list = std::get_if<List*>(&open_containers_.back()); list != nullptr)
    {
        return &(*list)->emplace_back(std::move(value));
    }

    // CheckValueAllowed() ensures that a member of an object has a name.
    SCORE_LANGUAGE_FUTURECPP_ASSERT_PRD_MESSAGE(key_.has_value(), "Object member without a name.");
    auto* const object = std::get_if<Object*>(&open_containers_.back());
    // Constructing the member from the value makes clang-tidy's cppcoreguidelines-c-copy-assignment-signature fail on
    // Any::operator=, so the value is assigned afterwards.
    const auto inserted{
        (*object)->emplace(std::piecewise_construct, std::forward_as_tuple(std::move(*key_)), std::forward_as_tuple())};
    key_.reset();
    if (!inserted.second)
    {
        return score::MakeUnexpected(Error::kParsingError, "Duplicate object member name.");
    }
    inserted.first->second = std::move(value);
    return &inserted.first->second;
}

auto Parser::CheckSeparated() const noexcept -> score::Result<void>
{
    score::Result<void> result{};
    if (value_completed_)
    {
        result = score::MakeUnexpected(Error::kParsingError,
                                       open_containers_.empty() ? "Multiple top-level values." : "Missing comma.");
    }
    return result;
}

auto Parser::CheckValueAllowed() const noexcept -> score::Result<void>
{
    return CheckSeparated().and_then([this]() noexcept {
        score::Result<void> result{};
        if (IsIn<Object>() && (!key_.has_value()))
        {
            result = score::MakeUnexpected(Error::kParsingError, "Expected a key.");
        }
        return result;
    });
}

auto Parser::CheckEndOfDocument() const noexcept -> score::Result<void>
{
    score::Result<void> result{};
    if (!open_containers_.empty())
    {
        result = score::MakeUnexpected(Error::kParsingError,
                                       IsIn<List>() ? "Expected closing bracket." : "Expected closing brace.");
    }
    else if (!value_completed_)
    {
        result = score::MakeUnexpected(Error::kParsingError, "Document is empty.");
    }
    else
    {
        // The document consists of exactly one complete value.
    }
    return result;
}

template <typename ContainerType>
auto Parser::IsIn() const noexcept -> bool
{
    return (!open_containers_.empty()) && std::holds_alternative<ContainerType*>(open_containers_.back());
}

auto Parser::SkipWhitespace() noexcept -> bool
{
    input_.remove_prefix(std::min(input_.find_first_not_of(kWhitespaceCharacters), input_.size()));
    return !input_.empty();
}

auto Parser::Skip(const char character) noexcept -> bool
{
    const bool matches{(!input_.empty()) && (input_.front() == character)};
    if (matches)
    {
        input_.remove_prefix(1U);
    }
    return matches;
}

auto Parser::Take() noexcept -> score::Result<char>
{
    if (input_.empty())
    {
        return score::MakeUnexpected(Error::kParsingError, "Unexpected end of the document.");
    }
    const char character{input_.front()};
    input_.remove_prefix(1U);
    return character;
}

void Parser::ReadUntil(const std::string_view delimiters) noexcept
{
    const std::size_t length{std::min(input_.find_first_of(delimiters), input_.size())};
    static_cast<void>(buffer_.append(input_.substr(0U, length)));
    input_.remove_prefix(length);
}

auto Parser::ReadString() noexcept -> score::Result<void>
{
    buffer_.clear();
    score::Result<char> delimiter{ReadUnescapedRun()};
    while (delimiter.has_value() && (delimiter.value() == '\\'))
    {
        static_cast<void>(Skip('\\'));
        delimiter = Take()
                        .and_then([this](const char escaped) noexcept {
                            return Unescape(escaped);
                        })
                        .and_then([this]() noexcept {
                            return ReadUnescapedRun();
                        });
    }

    return delimiter.transform([this](char) noexcept {
        static_cast<void>(Skip('"'));
    });
}

auto Parser::ReadUnescapedRun() noexcept -> score::Result<char>
{
    const std::size_t run_begin{buffer_.size()};
    ReadUntil(R"("\)");

    // A run ends before an ASCII delimiter, which cannot continue a UTF-8 sequence, so runs are validated alone.
    std::string_view run{buffer_};
    run.remove_prefix(run_begin);
    if (std::any_of(run.cbegin(), run.cend(), IsControlCharacter))
    {
        return score::MakeUnexpected(Error::kParsingError, "Unescaped control character in string!");
    }
    if (!IsValidUtf8(run))
    {
        return score::MakeUnexpected(Error::kParsingError, "Invalid UTF-8 in string!");
    }
    if (input_.empty())
    {
        return score::MakeUnexpected(Error::kParsingError, "Runaway string.");
    }
    return input_.front();
}

auto Parser::Unescape(const char escaped) noexcept -> score::Result<void>
{
    if (escaped == 'u')
    {
        return ReadCodePoint().transform([this](const std::uint32_t code_point) noexcept {
            AppendUtf8(code_point, buffer_);
        });
    }
    return UnescapeCharacter(escaped).transform([this](const char unescaped) noexcept {
        buffer_.push_back(unescaped);
    });
}

auto Parser::ReadCodePoint() noexcept -> score::Result<std::uint32_t>
{
    score::Result<std::uint32_t> ret_val{ReadCodeUnit()};

    if (ret_val.has_value())
    {
        const std::uint32_t code_unit{ret_val.value()};
        if (IsHighSurrogate(code_unit))
        {
            ret_val = ReadLowSurrogate().transform([code_unit](const std::uint32_t low_surrogate) noexcept {
                return CombineSurrogatePair(code_unit, low_surrogate);
            });
        }
        else if (IsLowSurrogate(code_unit))
        {
            ret_val = score::MakeUnexpected(Error::kParsingError,
                                            "Unicode escape: Low surrogate is not preceded by a high surrogate!");
        }
        else
        {
            // The code unit is no surrogate, hence it already is the code point.
        }
    }

    return ret_val;
}

auto Parser::ReadLowSurrogate() noexcept -> score::Result<std::uint32_t>
{
    score::Result<std::uint32_t> ret_val{score::MakeUnexpected(Error::kParsingError, kMissingLowSurrogate)};

    if (Skip('\\') && Skip('u'))
    {
        ret_val = ReadCodeUnit();
        if (ret_val.has_value() && (!IsLowSurrogate(ret_val.value())))
        {
            ret_val = score::MakeUnexpected(Error::kParsingError, kMissingLowSurrogate);
        }
    }

    return ret_val;
}

auto Parser::ReadCodeUnit() noexcept -> score::Result<std::uint32_t>
{
    std::uint32_t code_unit{0U};
    for (std::size_t index{0U}; index < kHexDigitsPerEscape; ++index)
    {
        const score::Result<char> taken{Take()};
        if (!taken.has_value())
        {
            return score::MakeUnexpected(Error::kParsingError,
                                         "Unicode escape: Unexpected end of input while reading hexadecimal digits!");
        }
        const std::optional<std::uint32_t> digit{HexDigitValue(taken.value())};
        if (!digit.has_value())
        {
            return score::MakeUnexpected(Error::kParsingError, "Unicode escape: Expected a hexadecimal digit!");
        }
        code_unit = (code_unit << kHexDigitWidth) | digit.value();
    }
    return code_unit;
}

}  // namespace

auto Parse(const std::string_view document) noexcept -> score::Result<Any>
{
    return Parser{document}.Parse();
}

}  // namespace score::json::internal::parser
