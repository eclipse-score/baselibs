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
/// @brief  Unit tests for Number
#include "score/json/internal/parser/vajson/json_number.h"

#include <gtest/gtest.h>
#include <clocale>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "score/json/error.h"
#include "score/json/internal/parser/vajson/types.h"
#include "score/language/futurecpp/include/score/optional.hpp"

namespace score
{
namespace json
{
namespace vajson
{
namespace unit_test
{
// Unqualified access to gtest classes.
using namespace ::testing;  // NOLINT(build/namespaces)

namespace
{

template <typename T, std::enable_if_t<std::is_floating_point<T>::value, bool> = true>
constexpr inline auto CompareFloat(T lhs, T rhs) noexcept -> bool
{
    return (std::abs(lhs - rhs) < std::numeric_limits<T>::epsilon());
}

/// @brief           Creates a number from a view and converts it to T
/// @return          The converted number, or an empty Optional if the view is no valid number or the conversion fails.
template <typename T>
auto NewAs(const StringView view) noexcept -> Optional<T>
{
    const Result<JsonNumber> number{JsonNumber::New(view)};
    return number.has_value() ? number.value().As<T>() : Optional<T>{};
}

/// @brief           Small abstraction for test values consisting of a string & number value
template <typename T>
class TestValue
{
  public:
    /// @brief           Constructor from string - view will end with the null terminator
    /// @param[in]       str
    ///                  the string to be used for the conversion
    /// @param[in]       expected
    ///                  the expected converted value
    /// @context         ANY
    /// @pre             -
    /// @threadsafe      TRUE, for different this pointer
    TestValue(std::string&& str, T expected) : value_{str}, with_zero_{true}, expected_{expected}
    {
        ShortenView();
    }

    /// @brief           Constructor from string - view will end with the null terminator
    /// @param[in]       str
    ///                  the string to be used for the conversion
    /// @context         ANY
    /// @pre             -
    /// @threadsafe      TRUE, for different this pointer
    explicit TestValue(std::string&& str) : value_{str}, with_zero_{true}, expected_{}
    {
        ShortenView();
    }

    /// @brief           Get a TestValue without the null terminator
    /// @param[in]       str
    ///                  the string to convert
    /// @return          a constructed TestValue
    /// @context         ANY
    /// @pre             -
    /// @threadsafe      TRUE, for different this pointer
    static TestValue<T> Nonzeroed(std::string&& str)
    {
        return TestValue<T>(std::move(str), false, score::cpp::optional<T>{});
    }

    /// @brief           Get a TestValue without the null terminator
    /// @param[in]       str
    ///                  the string to convert
    /// @param[in]       expected
    ///                  the expected converted value
    /// @return          a constructed TestValue
    /// @context         ANY
    /// @pre             -
    /// @threadsafe      TRUE, for different this pointer
    static TestValue<T> Nonzeroed(std::string&& str, T expected)
    {
        return TestValue<T>(std::move(str), false, score::cpp::optional<T>{expected});
    }

    /// @brief           Gets a view of the string with potentially manipulated length
    StringView View() const
    {
        return StringView(this->mod_value_.data(), this->mod_value_.size());
    }

    /// @brief           Gets the expected output from the Conversion function
    score::cpp::optional<T> Expected() const
    {
        return this->expected_;
    }

    /// @brief           Enable GTest to print the type without resorting to bytes
    /// @param[in]       os
    ///                  the out stream
    /// @context         ANY
    /// @pre             -
    /// @threadsafe      TRUE, for different this pointer
    void Debug(::std::ostream& os) const noexcept
    {
        auto v{this->View()};
        auto exp{this->Expected()};
        os << "Value{Input: " << std::string(v.data(), v.size());
        if (exp.has_value())
        {
            os << ", Expected: " << static_cast<std::int64_t>(exp.value());
        }
        os << "}";
    }

  private:
    /// @brief           Constructor from string
    /// @param[in]       str
    ///                  the string to be used for the conversion
    /// @param[in]       with_zero
    ///                  if true, the whole string will be used (with the null terminator)
    /// @param[in]       expected
    ///                  the expected converted value
    /// @context         ANY
    /// @pre             -
    /// @threadsafe      TRUE, for different this pointer
    TestValue(std::string&& str, bool with_zero, score::cpp::optional<T>&& expected)
        : value_{str}, with_zero_{with_zero}, expected_{std::move(expected)}
    {
        ShortenView();
    }

    /// @brief           Shorten the data and the length of the input by 1
    void ShortenView() noexcept
    {
        std::size_t len{this->value_.size()};
        if (!this->with_zero_)
        {
            len -= 1;
        }
        this->mod_value_ = this->value_.substr(0, len);
    }

    /// @brief           the stored string
    std::string value_;

    /// @brief           The modified string
    std::string mod_value_{};

    /// @brief           should have zero?
    bool with_zero_;

    /// @brief           The expected value
    score::cpp::optional<T> expected_;
};

/// @brief           Enable GTest to print the type without resorting to bytes
/// @param[in]       os
///                  the out stream
/// @param[in]       val
///                  the testvalue to print
/// @return          the out stream
/// @context         ANY
/// @pre             -
/// @threadsafe      TRUE, for different this pointer
template <typename T>
::std::ostream& operator<<(::std::ostream& os, const TestValue<T>& val)
{
    val.Debug(os);
    return os;
}

/// @brief           Fixture for all parameterized number tests
template <typename Num, typename = typename std::enable_if_t<std::is_arithmetic<Num>::value>>
class NumberTest : public testing::TestWithParam<TestValue<Num>>
{
  protected:
    /// @brief           Sets up the fixture
    void SetUp() noexcept override
    {
        params_.emplace(this->GetParam());
    }
    /// @brief           Gets the Input into the Conversion function
    StringView Input() const
    {
        return this->params_->View();
    }

    /// @brief           Gets the constructed number
    JsonNumber GetNumber() const
    {
        return JsonNumber(Input());
    }

    /// @brief           Gets the expected output from the Conversion function
    Optional<Num> Expected() const
    {
        return this->params_->Expected();
    }

    /// @brief           Gets the actual output from the Conversion function As<Signed>
    template <typename Signed = Num, typename = typename std::enable_if_t<std::is_signed<Signed>::value>>
    Optional<Signed> ActualSigned() const
    {
        return NewAs<Signed>(Input());
    }

    /// @brief           Gets the actual output from the Conversion function As<Unsigned>
    template <typename Unsigned = Num, typename = typename std::enable_if_t<std::is_unsigned<Unsigned>::value>>
    Optional<Unsigned> ActualUnsigned() const
    {
        return NewAs<Unsigned>(Input());
    }

    /// @brief           Gets the actual output from the Conversion function As<Float>
    template <typename Float = Num, typename = typename std::enable_if_t<std::is_floating_point<Float>::value>>
    Optional<Float> ActualFloat() const
    {
        return NewAs<Float>(Input());
    }

    /// @brief           Container for test in/out parameters
    Optional<TestValue<Num>> params_;
};

template <typename T>
std::optional<T> ParseNumberAs(const std::string& json_number)
{
    const auto result{JsonNumber::New(json_number).value().As<T>()};
    if (result.has_value())
    {
        return result.value();
    }
    return {};
}

/// @brief Smoke tests that the values just below and just above the range of T are rejected.
template <typename T>
void ExpectOutOfRangeRejected(const ::std::string& underflow, const std::string& overflow)
{
    EXPECT_FALSE(ParseNumberAs<T>(underflow).has_value());
    EXPECT_FALSE(ParseNumberAs<T>(overflow).has_value());
}
}  // namespace

// General & Misc Tests

/// @brief           Tests that a failed conversion does not affect the next conversion
/// @trace           score::json::vajson::JsonNumber::New
TEST(JsonNumberTest, FailedConversionDoesNotAffectNextConversion)
{
    Optional<std::uint64_t> result_64{NewAs<std::uint64_t>("0x1FFFFFFFFFFFFFFFF")};
    ASSERT_FALSE(result_64.has_value());

    Optional<std::uint8_t> result_8{NewAs<std::uint8_t>("1")};
    ASSERT_TRUE(result_8.has_value());
    ASSERT_EQ(result_8.value(), 1);

    result_64 = NewAs<std::uint64_t>("0x1FFFFFFFFFFFFFFFF");
    ASSERT_FALSE(result_64.has_value());

    result_8 = NewAs<std::uint8_t>("1");
    ASSERT_TRUE(result_8.has_value());
    ASSERT_EQ(result_8.value(), 1);

    const Optional<std::double_t> result_d{NewAs<std::double_t>("this_is_no_double")};
    ASSERT_FALSE(result_d.has_value());

    result_8 = NewAs<std::uint8_t>("1");
    ASSERT_TRUE(result_8.has_value());
    ASSERT_EQ(result_8.value(), 1);
}

/// Tests that certain invalid numbers are detected.
///
/// - Assert that octal numbers are detected as invalid.
/// - Assert that a single minus sign is detected as invalid.
/// - Assert that an empty view is detected as invalid.
/// - Assert that a number to a negative char is detected as invalid.
/// @trace           score::json::vajson::JsonNumber::New
TEST(JsonNumberTest, NewRejectsInvalidNumbers)
{
    {
        StringView sv{"0a"};
        Result<JsonNumber> uut{JsonNumber::New(sv)};
        ASSERT_FALSE(uut.has_value());
        ASSERT_EQ(uut.error(), Error::kParsingError);
    }
    {
        StringView sv{"-"};
        Result<JsonNumber> uut{JsonNumber::New(sv)};
        ASSERT_FALSE(uut.has_value());
        ASSERT_EQ(uut.error(), Error::kParsingError);
    }
    {
        StringView sv{""};
        Result<JsonNumber> uut{JsonNumber::New(sv)};
        ASSERT_FALSE(uut.has_value());
        ASSERT_EQ(uut.error(), Error::kParsingError);
    }
    {
        // Using an extended ASCII character does not work since this document is UTF-8 encoded.
        unsigned char ch{'a'};
        // 'a' is 0b0110'0001 so after the shift the most significant bit is 1.
        ch = static_cast<unsigned char>(ch << 1);
        const std::string str(1, static_cast<char>(ch));
        StringView sv{str};

        Result<JsonNumber> uut{JsonNumber::New(sv)};
        ASSERT_FALSE(uut.has_value());
        ASSERT_EQ(uut.error(), Error::kParsingError);
    }
}

// Signed integer tests

/// @brief           Test value for Int8
using I8Value = TestValue<std::int8_t>;
/// @brief           Test fixture for Int8 Success
class JsonNumberInt8ValidTest : public NumberTest<std::int8_t>
{
};
/// @brief           Test fixture for Int8 Failure
class JsonNumberInt8InvalidTest : public NumberTest<std::int8_t>
{
};

/// @brief           Test that checks that conversions succeed if valid values are passed
/// @trace           score::json::vajson::JsonNumber::As
TEST_P(JsonNumberInt8ValidTest, ConvertsToExpectedValue)
{
    auto actual{ActualSigned()};
    ASSERT_TRUE(actual.has_value());
    EXPECT_EQ(actual, Expected());
}

/// @brief           Instantiation of test cases for multiple values with successful conversion
/// @details         Input data:
///                  - Positive and negative integers within the range of a std::int8_t, including min, max,
///                    intermediate, and zero values
INSTANTIATE_TEST_SUITE_P(ValidInt8,
                         JsonNumberInt8ValidTest,
                         Values(I8Value::Nonzeroed("0,", 0),
                                I8Value::Nonzeroed("1;", 1),
                                I8Value::Nonzeroed("-1;", -1),
                                I8Value("0", 0),
                                I8Value("-0", 0),
                                I8Value("-1", -1),
                                I8Value("1", 1),
                                I8Value("-128", -128),
                                I8Value("127", 127)));

/// @brief           Test that checks that conversions fail if invalid values are passed
/// @trace           score::json::vajson::JsonNumber::As
TEST_P(JsonNumberInt8InvalidTest, RejectsConversion)
{
    auto actual{ActualSigned()};

    ASSERT_FALSE(actual.has_value());
}

/// @brief           Instantiation of test cases for multiple values where conversion fails
/// @details         Input data:
///                  - Numbers that cannot be converted to a std::int8_t, such as floating point, scientific notation,
///                    invalid characters, and to integers that are too big
INSTANTIATE_TEST_SUITE_P(InvalidInt8,
                         JsonNumberInt8InvalidTest,
                         Values(I8Value::Nonzeroed(";,"),
                                I8Value::Nonzeroed("1.01;"),
                                I8Value::Nonzeroed("-1e-2;"),
                                I8Value("0.0"),
                                I8Value("-0.0"),
                                I8Value("128"),
                                I8Value("-129")));

// Unsigned integer tests

/// @brief           Test value for Uint8
using U8Value = TestValue<std::uint8_t>;
/// @brief           Test fixture for Int8 Success
class JsonNumberUint8ValidTest : public NumberTest<std::uint8_t>
{
};
/// @brief           Test fixture for Int8 Failure
class JsonNumberUint8InvalidTest : public NumberTest<std::uint8_t>
{
};

/// @brief           Test that checks that conversions succeed if valid values are passed
/// @trace           score::json::vajson::JsonNumber::As
TEST_P(JsonNumberUint8ValidTest, ConvertsToExpectedValue)
{
    auto actual{ActualUnsigned()};
    ASSERT_TRUE(actual.has_value());
    EXPECT_EQ(actual, Expected());
}

/// @brief           Instantiation of test cases for multiple values with successful conversion
/// @details         Input data:
///                  - Positive integers within the range of a std::uint8_t including min, max, intermediate, and zero
///                    values
INSTANTIATE_TEST_SUITE_P(ValidUint8,
                         JsonNumberUint8ValidTest,
                         Values(U8Value::Nonzeroed("0,", 0),
                                U8Value::Nonzeroed("1;", 1),
                                U8Value("0", 0),
                                U8Value("1", 1),
                                U8Value("127", 127),
                                U8Value("255", 255)));

/// @brief           Test that checks that conversions fail if invalid values are passed
/// @trace           CREQ-Json-Validation
TEST_P(JsonNumberUint8InvalidTest, RejectsConversion)
{
    auto actual{ActualUnsigned()};

    ASSERT_FALSE(actual.has_value());
}

/// @brief           Instantiation of test cases for multiple values where conversion fails
/// @details         Input data:
///                  - Numbers that cannot be converted to a std::uint8_t, such as negative values, floating point,
///                    scientific notation, invalid characters, and integers that are too big
INSTANTIATE_TEST_SUITE_P(InvalidUint8,
                         JsonNumberUint8InvalidTest,
                         Values(U8Value::Nonzeroed("-1;"),
                                U8Value::Nonzeroed(";,"),
                                U8Value::Nonzeroed("1.01;"),
                                U8Value::Nonzeroed("-1e-2;"),
                                U8Value("-0"),
                                U8Value("-1"),
                                U8Value("0.0"),
                                U8Value("-0.0"),
                                U8Value("256")));

// Floating point number tests

/// @brief           Test value for Double
using DoubleValue = TestValue<double>;
/// @brief           Test fixture for Int8 Success
class JsonNumberDoubleValidTest : public NumberTest<double>
{
};
/// @brief           Test fixture for Int8 Failure
class JsonNumberDoubleInvalidTest : public NumberTest<double>
{
};

/// @brief           Test that checks that conversions succeed if valid values are passed
/// @trace           score::json::vajson::JsonNumber::As
TEST_P(JsonNumberDoubleValidTest, ConvertsToExpectedValue)
{
    auto actual{ActualFloat()};
    ASSERT_TRUE(actual.has_value());
    ASSERT_TRUE(CompareFloat(actual.value(), Expected().value()));
}

/// @brief           Instantiation of test cases for multiple values with successful conversion
/// @details         Input data:
///                  - Positive and negative numbers, such as integers and floats, including zero
INSTANTIATE_TEST_SUITE_P(ValidDouble,
                         JsonNumberDoubleValidTest,
                         Values(DoubleValue("0", 0),
                                DoubleValue::Nonzeroed("1;", 1),
                                DoubleValue::Nonzeroed("-1;", -1),
                                DoubleValue("0", 0),
                                DoubleValue("-0", 0),
                                DoubleValue("-1", -1),
                                DoubleValue("1", 1),
                                DoubleValue::Nonzeroed("1.01;", 1.01),
                                DoubleValue::Nonzeroed("-1e-2;", -0.01),
                                DoubleValue("0.0", 0.0),
                                DoubleValue("-0.0", 0.0),
                                DoubleValue::Nonzeroed("-0.1E+2;", -10)));

/// @brief           Test that checks that conversions fail if invalid values are passed
/// @trace           score::json::vajson::JsonNumber::As
TEST_P(JsonNumberDoubleInvalidTest, RejectsConversion)
{
    auto actual{ActualFloat()};

    ASSERT_FALSE(actual.has_value());
}

/// @brief           Instantiation of test cases for multiple values where conversion fails
/// @details         Input data:
///                  - Numbers that cannot be converted to a double, such as invalid characters, bases without exponent,
///                    exponent with a base of zero, exponent in octal notation
INSTANTIATE_TEST_SUITE_P(InvalidDouble,
                         JsonNumberDoubleInvalidTest,
                         Values(DoubleValue("-0."),
                                DoubleValue::Nonzeroed(";,"),
                                DoubleValue("0e1.2"),
                                DoubleValue("1.2e0x1"),
                                DoubleValue("0e"),
                                DoubleValue("0e+"),
                                DoubleValue("0e+ - 1")));

TEST(JsonNumberTest, RejectsValuesOutsideUint8Range)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test the limits, over-limit and under-limit of uint8 data-type, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");          // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");  // requirements

    ExpectOutOfRangeRejected<std::uint8_t>("-1", "256");
}

TEST(JsonNumberTest, RejectsValuesOutsideUint16Range)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test the limits, over-limit and under-limit of uint16 data-type, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");          // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");  // requirements

    ExpectOutOfRangeRejected<std::uint16_t>("-1", "65536");
}

TEST(JsonNumberTest, RejectsValuesOutsideUint32Range)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test the limits, over-limit and under-limit of uint32 data-type, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");          // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");  // requirements

    ExpectOutOfRangeRejected<std::uint32_t>("-1", "4294967296");
}

TEST(JsonNumberTest, RejectsValuesOutsideUint64Range)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test the limits, over-limit and under-limit of uint64 data-type, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");          // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");  // requirements

    ExpectOutOfRangeRejected<std::uint64_t>("-1", "18446744073709551616");
}

TEST(JsonNumberTest, RejectsValuesOutsideInt8Range)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test the limits, over-limit and under-limit of int8 data-type, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");          // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");  // requirements

    ExpectOutOfRangeRejected<std::int8_t>("-129", "128");
}

TEST(JsonNumberTest, RejectsValuesOutsideInt16Range)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test the limits, over-limit and under-limit of int16 data-type, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");          // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");  // requirements

    ExpectOutOfRangeRejected<std::int16_t>("-32769", "32768");
}

TEST(JsonNumberTest, RejectsValuesOutsideInt32Range)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test the limits, over-limit and under-limit of int32 data-type, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");          // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");  // requirements

    ExpectOutOfRangeRejected<std::int32_t>("-2147483649", "2147483648");
}

TEST(JsonNumberTest, RejectsValuesOutsideInt64Range)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test the limits, over-limit and under-limit of int64 data-type, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");          // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");  // requirements

    ExpectOutOfRangeRejected<std::int64_t>("-9223372036854775809", "9223372036854775808");
}

TEST(JsonNumberTest, RejectsValuesOutsideFloatRange)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test the limits, over-limit and under-limit of float data-type, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");          // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");  // requirements

    ExpectOutOfRangeRejected<float>("-3.402823476385288598117e+38", "3.402823476385288598117e+38");
}

TEST(JsonNumberTest, RejectsValuesOutsideDoubleRange)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test the limits, over-limit and under-limit of double data-type, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");          // requirements test
    RecordProperty("DerivationTechnique", "boundary-values");  // requirements

    ExpectOutOfRangeRejected<double>("-1.797693134862415708145e+308", "1.797693134862415708145e+308");
}

TEST(JsonNumberTest, RejectsIntegerConversionOfNumberWithDecimalPoint)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test interpreting number with decimal point as floating point only, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    // Tolerated behavior of vajson that interprets any number with decimal point as floating point only.
    EXPECT_EQ(ParseNumberAs<int64_t>("-1.0").has_value(), false);
}

TEST(JsonNumberTest, RejectsIntegerConversionOfNumberWithExponent)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Test interpreting number with exponent notation as floating point only, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    // Tolerated behavior of vajson that interprets any number with exponent notation as floating point only.
    EXPECT_EQ(ParseNumberAs<int64_t>("-1e2").has_value(), false);
    EXPECT_EQ(ParseNumberAs<int64_t>("-10e-1").has_value(), false);
}

TEST(JsonNumberTest, ConvertsIntegerLiteralToFloatingPoint)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Number without decimal point can be treated as floating point too, cf. RFC-8259 section 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements

    EXPECT_EQ(ParseNumberAs<float>("-18446744073709551615").value_or(-999), -18446744073709551615.0f);
    EXPECT_EQ(ParseNumberAs<double>("18446744073709551615").value_or(-999), 18446744073709551615.0);
}

TEST(JsonNumberTest, ConvertsValuesNearDoubleLimits)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description", "Near-limit finite doubles are accepted across architectures.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    EXPECT_TRUE(ParseNumberAs<double>("2.225073858507201383090e-308").has_value());
    EXPECT_TRUE(ParseNumberAs<double>("1.797693134862315708145e+308").has_value());
}

TEST(JsonNumberTest, RejectsFloatingPointOverflow)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description", "Overflowing floating-point values are rejected.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    EXPECT_FALSE(ParseNumberAs<double>("1e309").has_value());
    EXPECT_FALSE(ParseNumberAs<double>("-1e309").has_value());
    EXPECT_FALSE(ParseNumberAs<double>("1.7976931348623159e308").has_value());
    EXPECT_FALSE(ParseNumberAs<double>("-1.7976931348623159e308").has_value());
}

TEST(JsonNumberTest, PreservesSubnormalValuesAndUnderflowToSignedZero)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "The smallest subnormal doubles are preserved, and values below their rounding threshold become "
                   "zero with the original sign.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    for (const double sign : {1.0, -1.0})
    {
        const std::string prefix{sign < 0.0 ? "-" : ""};
        const auto subnormal{ParseNumberAs<double>(prefix + "4.9e-324")};
        ASSERT_TRUE(subnormal.has_value());
        EXPECT_EQ(subnormal.value(), sign * std::numeric_limits<double>::denorm_min());
        for (const std::string_view suffix : {"0.0", "2.4e-324", "1e-400"})
        {
            const auto zero{ParseNumberAs<double>(prefix + std::string{suffix})};
            ASSERT_TRUE(zero.has_value());
            EXPECT_EQ(zero.value(), 0.0);
            EXPECT_EQ(std::signbit(zero.value()), std::signbit(sign));
        }
    }
}

TEST(JsonNumberTest, ConvertsFloatingPointIndependentOfLocale)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization");
    RecordProperty("Description",
                   "Numbers with a '.' decimal point convert correctly while the numeric locale uses ',' instead.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "error-guessing");

    const std::string previous_locale{std::setlocale(LC_NUMERIC, nullptr)};
    if (std::setlocale(LC_NUMERIC, "de_DE.UTF-8") == nullptr)
    {
        GTEST_SKIP() << "Locale de_DE.UTF-8 is not installed.";
    }
    const std::optional<double> double_result{ParseNumberAs<double>("1.5")};
    const std::optional<float> float_result{ParseNumberAs<float>("-0.25e1")};
    static_cast<void>(std::setlocale(LC_NUMERIC, previous_locale.c_str()));

    EXPECT_EQ(double_result, 1.5);
    EXPECT_EQ(float_result, -2.5F);
}

TEST(JsonNumberTest, AcceptsNumbersMatchingTheGrammar)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__deserialization, comp_req__vajson__hex_integers");
    RecordProperty("Description",
                   "Check that numbers matching the RFC 8259 number grammar or the hexadecimal integer extension are "
                   "accepted.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    for (const StringView number : {"0"sv,
                                    "-0"sv,
                                    "10"sv,
                                    "0.5"sv,
                                    "-1.25"sv,
                                    "0e0"sv,
                                    "1E5"sv,
                                    "1e+5"sv,
                                    "-1.5e-3"sv,
                                    "0x0"sv,
                                    "0xdD"sv,
                                    "0XFF"sv,
                                    "-0x1"sv})
    {
        EXPECT_TRUE(JsonNumber::New(number).has_value()) << number;
    }
}

TEST(JsonNumberTest, RejectsNumbersOutsideTheGrammar)
{
    RecordProperty("PartiallyVerifies", "comp_req__vajson__number_grammar");
    RecordProperty("Description",
                   "Check that numbers matching neither the RFC 8259 number grammar nor the hexadecimal integer "
                   "extension are rejected as invalid JSON.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    for (const StringView number :
         {"01"sv,    "-01"sv, "00x1"sv, "+1"sv,  "-"sv,   ".5"sv,    "-.5"sv,   "1."sv,   "1.e5"sv, "1e"sv,  "1e+"sv,
          "1.5.2"sv, "--1"sv, "0x"sv,   "-0x"sv, "0xG"sv, "0x1p3"sv, "0x1.8"sv, "0x-1"sv, "-inf"sv, "1x10"sv})
    {
        const Result<JsonNumber> result{JsonNumber::New(number)};
        ASSERT_FALSE(result.has_value()) << number;
        EXPECT_EQ(result.error(), Error::kParsingError) << number;
    }
}

TEST(JsonNumberTest, ConvertsHexadecimalIntegersWithinTheTargetRange)
{
    RecordProperty("PartiallyVerifies", "comp_req__vajson__hex_integers");
    RecordProperty("Description",
                   "Check that hexadecimal integers convert to integer types at the range limits and are rejected "
                   "just outside them.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    EXPECT_EQ(ParseNumberAs<std::uint8_t>("0xff"), std::uint8_t{255});
    EXPECT_EQ(ParseNumberAs<std::uint8_t>("0XFF"), std::uint8_t{255});
    EXPECT_FALSE(ParseNumberAs<std::uint8_t>("0x100").has_value());
    EXPECT_FALSE(ParseNumberAs<std::uint8_t>("-0x1").has_value());
    EXPECT_EQ(ParseNumberAs<std::int8_t>("0x7f"), std::int8_t{127});
    EXPECT_FALSE(ParseNumberAs<std::int8_t>("0x80").has_value());
    EXPECT_EQ(ParseNumberAs<std::int8_t>("-0x80"), std::int8_t{-128});
    EXPECT_FALSE(ParseNumberAs<std::int8_t>("-0x81").has_value());
    EXPECT_EQ(ParseNumberAs<std::int8_t>("-0x0"), std::int8_t{0});
    EXPECT_EQ(ParseNumberAs<std::uint64_t>("0xFFFFFFFFFFFFFFFF"), std::numeric_limits<std::uint64_t>::max());
    EXPECT_FALSE(ParseNumberAs<std::uint64_t>("0x10000000000000000").has_value());
    EXPECT_EQ(ParseNumberAs<std::int64_t>("-0x8000000000000000"), std::numeric_limits<std::int64_t>::min());
    EXPECT_FALSE(ParseNumberAs<std::int64_t>("-0x8000000000000001").has_value());
}

TEST(JsonNumberTest, HexadecimalIntegersDoNotConvertToFloatingPoint)
{
    RecordProperty("PartiallyVerifies", "comp_req__vajson__hex_integers");
    RecordProperty("Description",
                   "Check that hexadecimal integers, including those exceeding 64 bits, are not converted to "
                   "floating-point types.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    EXPECT_FALSE(ParseNumberAs<double>("0x10").has_value());
    EXPECT_FALSE(ParseNumberAs<float>("-0x10").has_value());
    EXPECT_FALSE(ParseNumberAs<double>("0x1FFFFFFFFFFFFFFFF").has_value());
}

}  // namespace unit_test
}  // namespace vajson
}  // namespace json
}  // namespace score
