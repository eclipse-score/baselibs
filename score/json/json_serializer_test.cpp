/********************************************************************************
 * Copyright (c) 2025 Contributors to the Eclipse Foundation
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
#include "score/json/json_serializer.h"

#include "score/json/json_literals.h"

#include <static_reflection_with_serialization/visitor/visit.h>
#include <static_reflection_with_serialization/visitor/visit_as_struct.h>

#include <gmock/gmock-matchers.h>
#include <gtest/gtest.h>

#include <charconv>
#include <cstdint>
#include <iomanip>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace completely::different
{

struct CustomSerializable
{
    std::vector<std::uint8_t> data{};

    [[nodiscard]] static ::score::Result<CustomSerializable> FromAny(::score::json::Any any)
    {
        if (auto str_result = any.As<std::string>())
        {
            const auto& str = str_result->get();
            std::vector<std::uint8_t> result(str.size() / 2, 0);
            for (std::size_t pos = 0; pos < str.size() / 2; ++pos)
            {
                const auto conversion_result = std::from_chars(&str[pos * 2], &str[(pos + 1) * 2], result[pos], 16);
                if (std::make_error_code(conversion_result.ec))
                {
                    return ::score::MakeUnexpected(::score::json::Error::kParsingError, "Expected hex string");
                }
            }
            return {{result}};
        }
        else
        {
            return ::score::MakeUnexpected(::score::json::Error::kParsingError, "Expected hex string");
        }
    }

    [[nodiscard]] ::score::json::Any ToAny() const
    {
        std::ostringstream ostr{};
        for (const auto byte : data)
        {
            ostr << std::hex << std::setw(2) << std::setfill('0') << static_cast<std::uint32_t>(byte);
        }
        return ::score::json::Any{std::move(ostr).str()};
    }
};

}  // namespace completely::different

namespace score::json::test
{

// This one cannot be inside the unnamed namespace as we do not use the SCORE_STRUCT_VISITABLE facility. This, however,
// makes clang-tidy complain since we now have unused declarations. Outside the unnamed namespace, the compiler cannot
// determine whether they're used and this silences clang-tidy.
struct VisitableTypeWithCustomSerialization
{
    std::uint32_t integer_val{};
    std::string string_val{};

    [[nodiscard]] Any ToAny() const
    {
        // Custom serialization function for VisitableTypeWithCustomSerialization
        Object obj;
        obj["foo"] = Any{integer_val};
        obj["bar"] = string_val;
        return Any{std::move(obj)};
    }
};

SCORE_STRUCT_VISITABLE(VisitableTypeWithCustomSerialization, integer_val, string_val)

/// Visitable struct that is deserialized by an explicit JsonSerializer specialization instead of field by field.
struct VisitableTypeWithExplicitSerializer
{
    std::uint32_t integer_val{};
};

SCORE_STRUCT_VISITABLE(VisitableTypeWithExplicitSerializer, integer_val)

}  // namespace score::json::test

namespace score::json
{

template <>
class JsonSerializer<test::VisitableTypeWithExplicitSerializer>
{
  public:
    [[nodiscard]] static Result<test::VisitableTypeWithExplicitSerializer> FromAny(const Any& any)
    {
        if (const auto value = any.As<std::uint32_t>(); value.has_value())
        {
            return test::VisitableTypeWithExplicitSerializer{*value};
        }
        return MakeUnexpected(Error::kInvalidValue, "Invalid format");
    }
};

}  // namespace score::json

namespace score::json::test
{

namespace
{

using score::json::literals::operator""_json;

struct NestedType
{
    std::uint8_t nested_int{};
    bool nested_bool{};
    std::vector<std::uint8_t> nested_array{};
};

SCORE_STRUCT_VISITABLE(NestedType, nested_int, nested_bool, nested_array)

struct TypeToSerialize
{
    std::uint32_t integer_val{};
    std::string string_val{};
    NestedType nested_val{};
};

SCORE_STRUCT_VISITABLE(TypeToSerialize, integer_val, string_val, nested_val)

TEST(JsonSerializerTest, SerializesVisitableStruct)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::ToJsonAny");
    RecordProperty("Description", "Test the serialization of a visitable structure and all its contents");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "1");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given an instance of a serializable struct
    TypeToSerialize unit{42, "Blubb", NestedType{43, true, {44, 45}}};

    // When serialized to JSON
    auto serialized = ToJsonAny(unit);

    // Then it contains all attributes from the struct, set to the values the instance had before serialization.
    auto obj_result = serialized.As<Object>();
    ASSERT_TRUE(obj_result.has_value());

    auto& obj = obj_result->get();
    ASSERT_EQ(obj.count("integer_val"), 1);
    auto num = obj.at("integer_val").As<std::uint32_t>();
    ASSERT_TRUE(num.has_value());
    EXPECT_EQ(*num, 42U);

    ASSERT_EQ(obj.count("string_val"), 1);
    auto str = obj.at("string_val").As<std::string>();
    ASSERT_TRUE(str.has_value());
    EXPECT_EQ(str->get(), "Blubb");

    ASSERT_EQ(obj.count("nested_val"), 1);
    auto nested_result = obj.at("nested_val").As<Object>();
    ASSERT_TRUE(nested_result.has_value());

    auto nested_int_result = nested_result->get().at("nested_int").As<std::uint32_t>();
    ASSERT_TRUE(nested_int_result.has_value());
    EXPECT_EQ(*nested_int_result, 43);

    auto nested_bool_result = nested_result->get().at("nested_bool").As<bool>();
    ASSERT_TRUE(nested_bool_result.has_value());
    EXPECT_EQ(nested_bool_result.value(), true);

    auto nested_array_result = nested_result->get().at("nested_array").As<List>();
    ASSERT_TRUE(nested_array_result.has_value());
    std::array<std::uint8_t, 2> expected_values{44, 45};
    auto expected_iter = expected_values.begin();
    for (auto& entry : nested_array_result->get())
    {
        auto val = entry.As<std::uint8_t>();
        ASSERT_TRUE(val.has_value());
        EXPECT_EQ(*expected_iter++, *val);
    }
}

TEST(JsonSerializerTest, DeserializesVisitableStruct)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("Description", "Test the deserialization of a visitable structure and all its contents");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "1");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given a JSON that matches the structure of a serializable struct
    auto source = R"(
{
    "integer_val": 42,
    "string_val": "Blubb",
    "nested_val": {
            "nested_int": 43,
            "nested_bool": true,
            "nested_array": [44,45]
    }
}
)"_json;

    // When deserializing the JSON into the struct
    auto unit{FromJsonAny<TypeToSerialize>(std::move(source))};

    // Then no error occurred and all attributes are set to the values from the JSON
    ASSERT_TRUE(unit.has_value());
    EXPECT_EQ(unit->integer_val, 42);
    EXPECT_EQ(unit->string_val, "Blubb");
    EXPECT_EQ(unit->nested_val.nested_int, 43);
    EXPECT_EQ(unit->nested_val.nested_bool, true);
    EXPECT_THAT(unit->nested_val.nested_array, ::testing::ElementsAre(44, 45));
}

TEST(JsonSerializerTest, ReturnsErrorForJsonNotMatchingStruct)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("Description",
                   "Check whether the deserialization of a JSON that does not match a visitable structure fails with "
                   "the correct error code");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "3");
    RecordProperty("DerivationTechnique", "error-guessing");

    // Given a JSON that does not match the structure of a serializable struct
    auto source = R"(
{
    "integer_val": 42,
    "string_val": ["Blubb"],
    "nested_val": {
            "nested_int": 43,
            "nested_bool": true,
            "nested_array": [44,45]
    }
}
)"_json;

    // When deserializing the JSON into the struct
    auto unit{FromJsonAny<TypeToSerialize>(std::move(source))};

    // Then an error occurs
    EXPECT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kWrongType);
}

struct TypeWithCustomSerializable
{
    ::completely::different::CustomSerializable custom_type;
};

SCORE_STRUCT_VISITABLE(TypeWithCustomSerializable, custom_type)

TEST(JsonSerializerTest, UsesUserProvidedDeserialization)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("Description",
                   "Test that the deserialization of a struct works that defines a custom deserialization scheme");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "1");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given a JSON that matches the structure of a serializable struct with a custom serializable type
    auto source = R"(
{
    "custom_type": "1337"
}
)"_json;

    // When deserializing the JSON into the struct
    auto result = FromJsonAny<TypeWithCustomSerializable>(std::move(source));

    // Then no error occurred and the custom type is set to the value from the JSON
    ASSERT_TRUE(result.has_value());
    EXPECT_THAT(result->custom_type.data, ::testing::ElementsAre(0x13, 0x37));
}

TEST(JsonSerializerTest, UsesUserProvidedSerialization)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::ToJsonAny");
    RecordProperty("Description",
                   "Test that the serialization of a struct works that defines a custom serialization scheme");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "1");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given an instance of a serializable struct with a custom serializable type
    TypeWithCustomSerializable source{{{0x01, 0x03, 0x05, 0x07, 0x11}}};

    // When serialized to JSON
    const auto result = ToJsonAny(std::move(source));

    // Then the custom type is serialized to the expected value
    auto obj = result.As<Object>();
    ASSERT_TRUE(obj.has_value());
    const auto& field = obj->get().at("custom_type");
    auto str = field.As<std::string>();
    ASSERT_TRUE(str.has_value());
    EXPECT_EQ(str->get(), "0103050711");
}

struct TypeWithOptionalValue
{
    std::uint32_t mandatory_val{};
    std::optional<std::uint32_t> never_ever_val{};
    std::optional<std::uint32_t> optional_val{};
};

SCORE_STRUCT_VISITABLE(TypeWithOptionalValue, mandatory_val, never_ever_val, optional_val)

TEST(JsonSerializerTest, DeserializesPresentOptionalField)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty(
        "Description",
        "Test the deserialization of a visitable structure that contains an optional attribute. In case this attribute "
        "has a value in the JSON, the deserialization should work in a transparent way");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "1");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given a JSON that matches the structure of a serializable struct with an optional field
    auto source = R"(
{
    "mandatory_val": 42,
    "optional_val": 43
}
)"_json;

    // When deserializing the JSON into the struct
    auto unit{FromJsonAny<TypeWithOptionalValue>(std::move(source))};

    // Then no error occurred and all attributes are set to the values from the JSON
    EXPECT_TRUE(unit.has_value());
    EXPECT_EQ(unit->mandatory_val, 42);
    ASSERT_TRUE(unit->optional_val.has_value());
    EXPECT_EQ(unit->optional_val.value(), 43);
}

TEST(JsonSerializerTest, DeserializesMissingOptionalFieldAsNullopt)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty(
        "Description",
        "Test the deserialization of a visitable structure with an optional attribute where "
        "there is no data in the JSON. In this case, deserialization should work and the attribute shall be set to "
        "nullopt");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "1");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given a JSON that matches the structure of a serializable struct with an optional field and the optional field
    // isn't set in the JSON
    auto source = R"(
{
    "mandatory_val": 42
}
)"_json;

    // When deserializing the JSON into the struct
    auto unit{FromJsonAny<TypeWithOptionalValue>(std::move(source))};

    // Then no error occurred and the optional field is empty
    EXPECT_TRUE(unit.has_value());
    EXPECT_FALSE(unit->optional_val);
    EXPECT_EQ(unit->mandatory_val, 42);
}

TEST(JsonSerializerTest, ReturnsErrorForMissingMandatoryField)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty(
        "Description",
        "Test the deserialization of a visitable structure with a mandatory field where the JSON does not have any "
        "data for it. In this case, deserialization should fail with the correct error code");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "3");
    RecordProperty("DerivationTechnique", "error-guessing");

    // Given a JSON that matches the structure of a serializable struct with a mandatory field and the mandatory field
    // is not set in the JSON
    auto source = R"(
{
    "optional_val": 43
}
)"_json;

    // When deserializing the JSON into the struct
    auto unit{FromJsonAny<TypeWithOptionalValue>(std::move(source))};

    // Then a KeyNotFound error occurs
    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kKeyNotFound);
}

TEST(JsonSerializerTest, OmitsEmptyOptionalFieldOnSerialization)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::ToJsonAny");
    RecordProperty(
        "Description",
        "Test the serialization of a visitable structure with an optional attribute. In case the optional attribute is "
        "set to nullopt, the respective JSON attribute shall not be set at all");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "2");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given an instance of a serializable struct with an optional field that is not set
    TypeWithOptionalValue source{42, std::nullopt, std::nullopt};

    // When serialized to JSON
    auto unit{ToJsonAny(source)};

    // Then the optional field is not present in the JSON
    auto object = unit.As<Object>();
    ASSERT_TRUE(object.has_value());
    EXPECT_EQ(0, object->get().count("optional_val"));
}

TEST(JsonSerializerTest, ReturnsErrorForStructFromNonObject)
{
    RecordProperty("TestType", "control-flow-analysis");  // data flow
    RecordProperty("Description",
                   "Verify that deserializing a struct does not work if the JSON is not an object but a number");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "3");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given a JSON that is not an object
    auto source = ToJsonAny(std::string(R"(42)"));

    // When trying to deserialize the JSON into a struct
    auto unit{FromJsonAny<TypeToSerialize>(std::move(source))};

    // Then deserialization will fail with a WrongType error
    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kWrongType);
}

TEST(JsonSerializerTest, ReturnsErrorForFloatInIntegerField)
{
    RecordProperty("TestType", "control-flow-analysis");  // data flow
    RecordProperty(
        "Description",
        "Verify that deserializing an attribute of an integer type fails if the JSON instead contains a float number");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "3");
    RecordProperty("DerivationTechnique", "error-guessing");

    // Given a JSON with a float number inside a field that expects an integer
    auto source = R"({
"integer_val": 42.3,
"string_val": "Blah",
"nested_val": {
    "nested_int": 43,
    "nested_bool": true,
    "nested_array": [44, 45]
    }
} )"_json;

    // When trying to deserialize the JSON into a struct
    auto unit{FromJsonAny<TypeToSerialize>(std::move(source))};

    // Then this fails, returning a WrongType error
    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kWrongType);
}

TEST(JsonSerializerTest, ReturnsOutOfRangeForNumberOutsideFieldType)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__out_of_range_error");
    RecordProperty("Description",
                   "Check that deserializing a number into a field whose type cannot hold it returns an out-of-range "
                   "error that names the field.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    auto source = R"({
"integer_val": 4294967296,
"string_val": "Blah",
"nested_val": {
    "nested_int": 43,
    "nested_bool": true,
    "nested_array": [44, 45]
    }
} )"_json;

    auto unit{FromJsonAny<TypeToSerialize>(std::move(source))};

    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kOutOfRange);
    EXPECT_EQ(unit.error().UserMessage(), "integer_val");
}

void ExpectWrongTypeInNestedTypeField(const std::string_view json, const std::string_view field)
{
    auto source{JsonParser{}.FromBuffer(json)};
    ASSERT_TRUE(source.has_value());

    const auto unit{FromJsonAny<NestedType>(std::move(source).value())};

    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kWrongType);
    EXPECT_EQ(unit.error().UserMessage(), field);
}

TEST(JsonSerializerTest, ReturnsWrongTypeForNumberInBoolField)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__type_compatibility");
    RecordProperty("Description",
                   "Check that deserializing a number into a bool field returns a wrong type error that names the "
                   "field, also for the numbers 0 and 1.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    ExpectWrongTypeInNestedTypeField(R"({"nested_int": 1, "nested_bool": 0, "nested_array": []})", "nested_bool");
    ExpectWrongTypeInNestedTypeField(R"({"nested_int": 1, "nested_bool": 1, "nested_array": []})", "nested_bool");
}

TEST(JsonSerializerTest, ReturnsWrongTypeForBoolInNumberField)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__type_compatibility");
    RecordProperty("Description",
                   "Check that deserializing a boolean into a number field returns a wrong type error that names the "
                   "field.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    ExpectWrongTypeInNestedTypeField(R"({"nested_int": false, "nested_bool": true, "nested_array": []})", "nested_int");
    ExpectWrongTypeInNestedTypeField(R"({"nested_int": true, "nested_bool": true, "nested_array": []})", "nested_int");
}

TEST(JsonSerializerTest, ReturnsErrorForStringInBoolField)
{
    RecordProperty("TestType", "control-flow-analysis");  // data flow
    RecordProperty("Description",
                   "Verify that deserializing an attribute of a bool type fails if the JSON instead contains a string");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "3");
    RecordProperty("DerivationTechnique", "error-guessing");

    // Given a JSON with a float number inside a field that expects an integer
    auto source = R"({
"integer_val": 42,
"string_val": "Blah",
"nested_val": {
    "nested_int": 43,
    "nested_bool": "string",
    "nested_array": [44, 45]
    }
} )"_json;

    // When trying to deserialize the JSON into a struct
    auto unit{FromJsonAny<TypeToSerialize>(std::move(source))};

    // Then this fails, returning a WrongType error
    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kWrongType);
}

TEST(JsonSerializerTest, ReturnsErrorForStringInIntegerField)
{
    RecordProperty("TestType", "control-flow-analysis");  // data flow
    RecordProperty("Description",
                   "Verify that deserializing an attribute of an integer type fails if the JSON instead contains a "
                   "string");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "3");
    RecordProperty("DerivationTechnique", "error-guessing");

    // Given a JSON with a string inside a field that expects an integer
    auto source = R"({
"integer_val": "Not a number!",
"string_val": "Blah",
"nested_val": {
    "nested_int": 43,
    "nested_bool": true,
    "nested_array": [44, 45]
    }
} )"_json;

    // When trying to deserialize the JSON into a struct
    auto unit{FromJsonAny<TypeToSerialize>(std::move(source))};

    // Then this fails, returning a WrongType error
    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kWrongType);
}

TEST(JsonSerializerTest, ReturnsErrorForVectorFromNonList)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("Description",
                   "Verify that deserializing a vector will fail if the JSON does not contain an array as the value "
                   "for a given key");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "3");
    RecordProperty("DerivationTechnique", "error-guessing");

    // Given a JSON that is not a list
    auto source = R"("Not a list")"_json;

    // When trying to deserialize the JSON into a vector
    auto unit{FromJsonAny<std::vector<std::uint8_t>>(std::move(source))};

    // Then this fails, returning a WrongType error
    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kWrongType);
}

TEST(JsonSerializerTest, ReturnsErrorForVectorFromMixedTypeList)
{
    RecordProperty("TestType", "control-flow-analysis");  // data flow
    RecordProperty("Description",
                   "Verify that deserializing a vector of numbers won't work in case the JSON list contains other "
                   "entries than integers");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "3");
    RecordProperty("DerivationTechnique", "error-guessing");

    // Given a JSON list that contains a string and a number
    auto source = R"(["Not a number", 42])"_json;

    // When trying to deserialize the JSON into a vector
    auto unit{FromJsonAny<std::vector<std::uint8_t>>(std::move(source))};

    // Then this fails, returning a WrongType error
    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kWrongType);
}

TEST(JsonSerializerTest, DeserializesListOfSameTypeIntoVector)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("Description",
                   "Verify that deserializing a vector of numbers works if the JSON list contains only integers");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "2");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given a JSON list that contains only numbers
    auto source = R"([42, 43, 44])"_json;

    // When trying to deserialize the JSON into a vector
    auto unit{FromJsonAny<std::vector<std::uint8_t>>(std::move(source))};

    // Then this works and the vector contains the numbers from the JSON
    ASSERT_TRUE(unit.has_value());
    EXPECT_THAT(*unit, ::testing::ElementsAre(42, 43, 44));
}

TEST(JsonSerializerTest, DeserializesMixedTypeListIntoVectorOfAny)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("Description",
                   "Verify that deserializing a vector of Any works even if the JSON list contains mixed types");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "2");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given a JSON list that contains a string and a number
    auto source = R"(["Not a number", 42])"_json;

    // When trying to deserialize the JSON into a vector of Any
    auto unit{FromJsonAny<std::vector<::score::json::Any>>(std::move(source))};

    // Then this works and the vector contains the Any objects from the JSON
    ASSERT_TRUE(unit.has_value());
    ASSERT_EQ(unit->size(), 2);
    auto str = unit->at(0).As<std::string>();
    ASSERT_TRUE(str.has_value());
    EXPECT_EQ(str->get(), "Not a number");
    auto num = unit->at(1).As<std::uint32_t>();
    ASSERT_TRUE(num.has_value());
    EXPECT_EQ(num.value(), 42);
}

TEST(JsonSerializerTest, SerializesOptionalFieldWithValue)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::ToJsonAny");
    RecordProperty("Description", "Verify that optional values are added as JSON object keys if they contain a value");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "2");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given an instance of a serializable struct with an optional field that is set
    TypeWithOptionalValue source{42, std::nullopt, 43};

    // When serialized to JSON
    auto unit{ToJsonAny(source)};

    // Then the optional field is present in the JSON
    auto object = unit.As<Object>();
    ASSERT_TRUE(object.has_value());
    EXPECT_EQ(1, object->get().count("optional_val"));
    auto val = object->get().at("optional_val").As<std::uint32_t>();
    ASSERT_TRUE(val.has_value());
    EXPECT_EQ(43, *val);
}

TEST(JsonSerializerTest, ReturnsErrorForOptionalWithMismatchingType)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("Description",
                   "Verify that deserializing an optional value fails if the enclosed type does not match");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "3");
    RecordProperty("DerivationTechnique", "error-guessing");

    // Given a JSON that contains a string where an optional integer is expected
    auto source = R"({"mandatory_val": 42, "optional_val": [43]})"_json;

    // When deserializing to a struct
    auto unit{FromJsonAny<TypeWithOptionalValue>(std::move(source))};

    // Then this fails, returning a WrongType error
    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kWrongType);
}

TEST(JsonSerializerTest, RoundTripsEmptyOptionalListEntry)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__null_to_empty_optional");
    RecordProperty("Description",
                   "Check that a list with an empty optional entry, which is serialized as null, deserializes back "
                   "to an empty optional entry.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // Given a list with an empty optional entry, which has no key to omit and is therefore serialized as null
    const std::vector<std::optional<std::uint32_t>> expected{1U, std::nullopt};
    auto serialized{ToJsonAny(std::vector<std::optional<std::uint32_t>>{expected})};
    const auto list = serialized.As<List>();
    ASSERT_TRUE(list.has_value());
    ASSERT_EQ(list->get().size(), 2U);
    ASSERT_TRUE(list->get().at(1).As<Null>().has_value());

    // When deserializing the serialized list
    const auto unit{FromJsonAny<std::vector<std::optional<std::uint32_t>>>(std::move(serialized))};

    // Then the null entry is an empty optional again
    ASSERT_TRUE(unit.has_value());
    EXPECT_EQ(unit.value(), expected);
}

TEST(JsonSerializerTest, DeserializesNullAsEmptyTopLevelOptional)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__null_to_empty_optional");
    RecordProperty("Description", "Check that a top-level null deserializes into an empty optional number.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // Given the JSON document null
    auto source = "null"_json;

    // When deserializing it into an optional number
    const auto unit{FromJsonAny<std::optional<std::uint32_t>>(std::move(source))};

    // Then no error occurred and the optional is empty
    ASSERT_TRUE(unit.has_value());
    EXPECT_FALSE(unit->has_value());
}

TEST(JsonSerializerTest, DeserializesNullOptionalFieldAsNullopt)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__null_to_empty_optional");
    RecordProperty("Description", "Check that an optional struct field whose JSON value is null deserializes empty.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // Given a JSON where the optional field is null
    auto source = R"({"mandatory_val": 42, "optional_val": null})"_json;

    // When deserializing the JSON into the struct
    const auto unit{FromJsonAny<TypeWithOptionalValue>(std::move(source))};

    // Then no error occurred and the optional field is empty, the same as for a missing key
    ASSERT_TRUE(unit.has_value());
    EXPECT_EQ(unit->mandatory_val, 42);
    EXPECT_FALSE(unit->optional_val.has_value());
}

TEST(JsonSerializerTest, DeserializesNullAsEmptyOptionalAny)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__null_to_empty_optional");
    RecordProperty("Description",
                   "Check that null deserializes into an empty optional also if the optional accepts any JSON value, "
                   "including null.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    // Given the JSON document null
    auto source = "null"_json;

    // When deserializing it into an optional that accepts any JSON value, including null
    const auto unit{FromJsonAny<std::optional<Any>>(std::move(source))};

    // Then the optional is empty instead of holding null
    ASSERT_TRUE(unit.has_value());
    EXPECT_FALSE(unit->has_value());
}

TEST(JsonSerializerTest, ReturnsErrorForNullInMandatoryField)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__type_compatibility");
    RecordProperty("Description",
                   "Check that null for a mandatory number field fails with a wrong-type error naming the field.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // Given a JSON where the mandatory number field is null
    auto source = R"({"mandatory_val": null})"_json;

    // When deserializing the JSON into the struct
    const auto unit{FromJsonAny<TypeWithOptionalValue>(std::move(source))};

    // Then this fails with a WrongType error naming the field
    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kWrongType);
    EXPECT_EQ(unit.error().UserMessage(), "mandatory_val");
}

TEST(JsonSerializerTest, SerializesConstantStruct)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::ToJsonAny");
    RecordProperty("Description", "Verify that constant objects can be serialized");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "2");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given a constant object
    const TypeToSerialize source{42, "Blubb", NestedType{43, false, {44, 45}}};

    // When serialized to JSON
    auto unit{ToJsonAny(source)};

    // Then the serialization worked and all the values correspond to the values of the constant object.
    auto object = unit.As<Object>();
    ASSERT_TRUE(object.has_value());
    EXPECT_EQ(3, object->get().size());
    const auto integer_val = object->get().at("integer_val").As<std::uint32_t>();
    ASSERT_TRUE(integer_val.has_value());
    EXPECT_EQ(42, integer_val.value());
    const auto string_val = object->get().at("string_val").As<std::string>();
    ASSERT_TRUE(string_val.has_value());
    EXPECT_EQ("Blubb", string_val->get());
    const auto nested_val = object->get().at("nested_val").As<Object>();
    ASSERT_TRUE(nested_val.has_value());
    const auto nested_int = nested_val->get().at("nested_int").As<std::uint32_t>();
    ASSERT_TRUE(nested_int.has_value());
    EXPECT_EQ(43, nested_int.value());
    const auto nested_bool = nested_val->get().at("nested_bool").As<bool>();
    ASSERT_TRUE(nested_bool.has_value());
    EXPECT_EQ(nested_bool, false);
    const auto nested_array = nested_val->get().at("nested_array").As<List>();
    ASSERT_TRUE(nested_array.has_value());
    EXPECT_EQ(2, nested_array->get().size());
    const auto first = nested_array->get().at(0).As<std::uint8_t>();
    ASSERT_TRUE(first.has_value());
    EXPECT_EQ(44, first.value());
    const auto second = nested_array->get().at(1).As<std::uint8_t>();
    ASSERT_TRUE(second.has_value());
    EXPECT_EQ(45, second.value());
}

TEST(JsonSerializerTest, PrefersCustomSerializationOverVisitable)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "JsonSerializer");
    RecordProperty("Description",
                   "This test verifies that the custom serialization function of a struct is used, even if the struct "
                   "is visitable using SCORE_STRUCT_VISITABLE.");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "2");
    RecordProperty("DerivationTechnique", "requirements-analysis");  // architecture

    // Given an instance of a visitable struct with a custom serialization function
    VisitableTypeWithCustomSerialization unit{1, "234"};
    // When serialized to JSON
    auto serialized = ToJsonAny(unit);
    // Then the custom serialization function is used and the JSON is built as the custom function defines it.
    ASSERT_TRUE(serialized.As<Object>().has_value());
    EXPECT_EQ(serialized.As<Object>()->get().count("foo"), 1);
}

TEST(JsonSerializerTest, TypeMismatchErrorContainsFieldName)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("Description",
                   "Verify that a type-mismatch deserialization error carries the name of the failing field in its "
                   "UserMessage");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "3");
    RecordProperty("DerivationTechnique", "error-guessing");

    // Given a JSON where string_val holds a number instead of a string
    auto source = R"({
"integer_val": 42,
"string_val": 999,
"nested_val": {
    "nested_int": 43,
    "nested_bool": true,
    "nested_array": [44, 45]
    }
} )"_json;

    // When deserializing into the struct
    auto unit{FromJsonAny<TypeToSerialize>(std::move(source))};

    // Then the error code is WrongType and the UserMessage names the offending field
    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kWrongType);
    EXPECT_EQ(unit.error().UserMessage(), "string_val");
}

TEST(JsonSerializerTest, MissingMandatoryFieldErrorContainsFieldName)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::FromJsonAny");
    RecordProperty("Description",
                   "Verify that a missing-mandatory-field deserialization error carries the name of the absent field "
                   "in its UserMessage");
    RecordProperty("ASIL", "QM");
    RecordProperty("Priority", "3");
    RecordProperty("DerivationTechnique", "error-guessing");

    // Given a JSON where mandatory integer_val is absent
    auto source = R"({"string_val": "hello"})"_json;

    // When deserializing into the struct
    auto unit{FromJsonAny<TypeToSerialize>(std::move(source))};

    // Then the error code is KeyNotFound and the UserMessage names the missing field
    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), Error::kKeyNotFound);
    EXPECT_EQ(unit.error().UserMessage(), "integer_val");
}

struct TypeWithNestedContainers
{
    NestedType nested_val{};
    std::vector<NestedType> nested_list{};
    std::optional<NestedType> nested_optional{};
    VisitableTypeWithExplicitSerializer explicit_val{};
};

SCORE_STRUCT_VISITABLE(TypeWithNestedContainers, nested_val, nested_list, nested_optional, explicit_val)

struct FailingFieldParam
{
    std::string_view name;
    std::string_view json;
    Error error;
    std::string_view field;
};

// Found by gtest via ADL to print GetParam() in failure messages.
void PrintTo(const FailingFieldParam& param, std::ostream* os)
{
    *os << param.json;
}

class JsonSerializerFailingFieldTest : public testing::TestWithParam<FailingFieldParam>
{
};

TEST_P(JsonSerializerFailingFieldTest, ErrorNamesInnermostFailingField)
{
    RecordProperty("FullyVerifies", "comp_req__json__deserialization_error_field");
    RecordProperty("Description",
                   "Check that a failing deserialization into nested structs, also inside vectors and optionals, "
                   "keeps the error code of the failure and names the innermost failing field.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    auto source{JsonParser{}.FromBuffer(GetParam().json)};
    ASSERT_TRUE(source.has_value());

    const auto unit{FromJsonAny<TypeWithNestedContainers>(std::move(source).value())};

    ASSERT_FALSE(unit.has_value());
    EXPECT_EQ(unit.error(), GetParam().error);
    EXPECT_EQ(unit.error().UserMessage(), GetParam().field);
}

INSTANTIATE_TEST_SUITE_P(
    NestedFields,
    JsonSerializerFailingFieldTest,
    testing::Values(
        FailingFieldParam{"NestedFieldOfWrongType",
                          R"({"nested_val": {"nested_int": 1, "nested_bool": "x", "nested_array": []}})",
                          Error::kWrongType,
                          "nested_bool"},
        FailingFieldParam{"NestedValueNotAnObject", R"({"nested_val": 1})", Error::kWrongType, "nested_val"},
        FailingFieldParam{"MissingFieldInListEntry",
                          R"({"nested_val": {"nested_int": 1, "nested_bool": true, "nested_array": []},
                              "nested_list": [{"nested_bool": true, "nested_array": []}]})",
                          Error::kKeyNotFound,
                          "nested_int"},
        FailingFieldParam{"ListValueNotAList",
                          R"({"nested_val": {"nested_int": 1, "nested_bool": true, "nested_array": []},
                              "nested_list": {}})",
                          Error::kWrongType,
                          "nested_list"},
        FailingFieldParam{"ListEntryNotAnObject",
                          R"({"nested_val": {"nested_int": 1, "nested_bool": true, "nested_array": []},
                              "nested_list": [1]})",
                          Error::kWrongType,
                          "nested_list"},
        FailingFieldParam{"NumberOutOfRangeInOptional",
                          R"({"nested_val": {"nested_int": 1, "nested_bool": true, "nested_array": []},
                              "nested_list": [],
                              "nested_optional": {"nested_int": 1, "nested_bool": true, "nested_array": [2, 256]}})",
                          Error::kOutOfRange,
                          "nested_array"},
        FailingFieldParam{"OptionalValueNotAnObject",
                          R"({"nested_val": {"nested_int": 1, "nested_bool": true, "nested_array": []},
                              "nested_list": [],
                              "nested_optional": "x"})",
                          Error::kWrongType,
                          "nested_optional"},
        FailingFieldParam{"ExplicitSerializerError",
                          R"({"nested_val": {"nested_int": 1, "nested_bool": true, "nested_array": []},
                              "nested_list": [],
                              "explicit_val": "x"})",
                          Error::kInvalidValue,
                          "explicit_val"}),
    [](const testing::TestParamInfo<FailingFieldParam>& param_info) {
        return std::string{param_info.param.name};
    });

}  // namespace
}  // namespace score::json::test
