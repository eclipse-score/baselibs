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
#include "score/json/any.h"

#include "gtest/gtest.h"

#include <cstdint>

namespace score
{
namespace json
{
namespace
{

TEST(AnyTest, DefaultConstructsNull)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Empty-constructed json objects have null value, cf. RFC-8259 section 3 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    // Given Any with no specific value
    Any unit{};

    // When trying to access the value
    const auto value = unit.As<Null>();

    // Then it is a score::json::Null
    EXPECT_TRUE(value.has_value());
}

TEST(AnyTest, ConstructsFromBool)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Bool-constructed json objects have bool value, cf. RFC-8259 section 3 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "1");

    // Given Any with a specific value
    Any unit{true};

    // When trying to access the value
    const auto value = unit.As<bool>();

    // Then it equals the previous stored one.
    EXPECT_EQ(value.value(), true);
}

TEST(AnyTest, ConstructsFromFloat)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Float-constructed json objects have float value, cf. RFC-8259 section 3, 6, and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    // Given Any with a specific value
    Any unit{4.2F};

    // When trying to access the value
    const auto value = unit.As<float>();

    // Then it equals the previous stored one.
    EXPECT_EQ(value.value(), 4.2F);
}

TEST(AnyTest, ConstructsFromFloatNumber)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "Float-number-constructed json objects have float value, cf. RFC-8259 section 3, 6, and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    // Given Any with a specific value
    Any unit{Number{4.2F}};

    // When trying to access the value
    const auto value = unit.As<float>();

    // Then it equals the previous stored one.
    EXPECT_EQ(value.value(), 4.2F);
}

TEST(AnyTest, ConstructsFromUint64)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Int64-constructed json objects have int64 value, cf. RFC-8259 section 3, 6, and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    // Given Any with a specific value
    Any unit{std::uint64_t{42}};

    // When trying to access the value
    const auto value = unit.As<std::uint64_t>();

    // Then it equals the previous stored one.
    EXPECT_EQ(value.value(), std::uint64_t{42});
}

TEST(AnyTest, ConstructsFromIntegralNumber)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "Integral-number-constructed json objects have int value, cf. RFC-8259 section 3, 6, and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    // Given Any with a specific value
    Any unit{Number{42UL}};

    // When trying to access the value
    const auto value = unit.As<uint64_t>();

    // Then it equals the previous stored one.
    EXPECT_EQ(value.value(), std::uint64_t{42});
}

TEST(AnyTest, ConstructsFromString)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "String-constructed json objects have string value, cf. RFC-8259 section 3, 7 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{std::string{"foo"}};

    const auto value = unit.As<std::string>();

    EXPECT_EQ(value.value().get(), std::string{"foo"});
}

TEST(AnyTest, ConstructsFromNull)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Null-constructed json objects have null value, cf. RFC-8259 section 3 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{Null{}};

    const auto value = unit.As<Null>();

    EXPECT_TRUE(value.has_value());
}

TEST(AnyTest, ConstructsFromObject)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Object-constructed json objects have object value, cf. RFC-8259 section 3, 4 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{Object{}};

    const auto value = unit.As<Object>();

    EXPECT_TRUE(value.has_value());
}

TEST(AnyTest, ConstructsFromList)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "List-constructed json objects have list value, cf. RFC-8259 section 3 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{List{}};

    const auto value = unit.As<List>();

    EXPECT_TRUE(value.has_value());
}

TEST(AnyTest, AssignsBool)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Bool-assigned json objects have bool value, cf. RFC-8259 section 3 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    // Given Any with no specific value
    Any unit{};

    // to which we assign a boolean
    unit = true;

    // When trying to access the value
    const auto value = unit.As<bool>();

    // Then it equals the assigned one.
    EXPECT_EQ(value.value(), true);
}

TEST(AnyTest, AssignsFloat)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Float-assigned json objects have float value, cf. RFC-8259 section 3, 6 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{};

    unit = 4.2F;

    const auto value = unit.As<float>();

    EXPECT_EQ(value.value(), 4.2F);
}

TEST(AnyTest, AssignsFloatNumber)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "Float-number-assigned json objects have float value, cf. RFC-8259 section 3, 6 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{};

    unit = Number{4.2F};

    const auto value = unit.As<float>();

    EXPECT_EQ(value.value(), 4.2F);
}

TEST(AnyTest, AssignsUint64)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Int64-assigned json objects have int64 value, cf. RFC-8259 section 3, 6 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{};

    unit = std::uint64_t{42};

    const auto value = unit.As<std::uint64_t>();

    EXPECT_EQ(value.value(), std::uint64_t{42});
}

TEST(AnyTest, AssignsUint64Number)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "Int64-number-assigned json objects have int64 value, cf. RFC-8259 section 3, 6 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{};

    unit = Number{42UL};

    const auto value = unit.As<std::uint64_t>();

    EXPECT_EQ(value.value(), std::uint64_t{42});
}

TEST(AnyTest, AssignsString)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "String-assigned json objects have string value, cf. RFC-8259 section 3, 7 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{};

    unit = std::string{"foo"};

    const auto value = unit.As<std::string>();

    EXPECT_EQ(value.value().get(), std::string{"foo"});
}

TEST(AnyTest, AssignsNull)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Null-assigned json objects have null value, cf. RFC-8259 section 3 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{true};

    unit = Null{};

    const auto value = unit.As<Null>();

    EXPECT_TRUE(value.has_value());
}

TEST(AnyTest, AssignsObject)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Object-assigned json objects have object value, cf. RFC-8259 section 3, 4 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{};

    unit = Object{};

    const auto value = unit.As<Object>();

    EXPECT_TRUE(value.has_value());
}

TEST(AnyTest, AssignsList)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "List-assigned json objects have list value, cf. RFC-8259 section 3 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");
    Any unit{};

    unit = List{};

    const auto value = unit.As<List>();

    EXPECT_TRUE(value.has_value());
}

template <typename... Types>
void ExpectWrongTypeForEach(const Any& unit)
{
    const auto expect_wrong_type{[](const auto& result) {
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), Error::kWrongType);
    }};
    (expect_wrong_type(unit.As<Types>()), ...);
}

TEST(AnyTest, AsNumberTypeReturnsWrongTypeForBool)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__type_compatibility");
    RecordProperty(
        "Description",
        "Check that requesting a boolean as any arithmetic type other than bool returns a wrong type error.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    for (const bool value : {false, true})
    {
        const Any unit{value};
        ExpectWrongTypeForEach<std::uint8_t,
                               std::uint16_t,
                               std::uint32_t,
                               std::uint64_t,
                               std::int8_t,
                               std::int16_t,
                               std::int32_t,
                               std::int64_t,
                               float,
                               double>(unit);
    }
}

TEST(AnyTest, AsBoolReturnsWrongTypeForNumber)
{
    RecordProperty("PartiallyVerifies", "comp_req__json__type_compatibility");
    RecordProperty("Description",
                   "Check that requesting a number as bool returns a wrong type error, also for the numbers 0 and 1.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    ExpectWrongTypeForEach<bool>(Any{std::uint8_t{0}});
    ExpectWrongTypeForEach<bool>(Any{std::uint8_t{1}});
    ExpectWrongTypeForEach<bool>(Any{0.0});
    ExpectWrongTypeForEach<bool>(Any{1.0});
}

TEST(AnyTest, AsStringReturnsWrongTypeForList)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "list json object can't be converted to string, cf. RFC-8259 section 3 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");

    // Given Any with a specific value
    Any unit{List{}};

    // When trying to get the value as a different type
    const auto value = unit.As<std::string>();

    // Then no value is returned, rather the respective error
    EXPECT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), Error::kWrongType);
}

TEST(AnyTest, AsListReturnsWrongTypeForBool)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "bool json object can't be converted to list, cf. RFC-8259 section 3 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");

    // Given Any with a specific value
    Any unit{bool{}};

    // When trying to get the value as a List
    const auto value = unit.As<List>();

    // Then no value is returned, rather the respective error
    EXPECT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), Error::kWrongType);
}

TEST(AnyTest, ConstAsBoolReturnsWrongTypeForList)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "const list json object can't be converted to const bool object, cf. RFC-8259 section 3 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");

    // Given Any with a specific value
    const Any unit{List{}};

    // When trying to get the value as a different type
    const auto value = unit.As<bool>();

    // Then no value is returned, rather the respective error
    EXPECT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), Error::kWrongType);
}

TEST(AnyTest, ConstAsListReturnsWrongTypeForBool)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "const bool json object can't be converted to const list object, cf. RFC-8259 "
                   "section 3 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");

    // Given Any with a specific value
    const Any unit{bool{}};

    // When trying to get the value as a List
    const auto value = unit.As<List>();

    // Then no value is returned, rather the respective error
    EXPECT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), Error::kWrongType);
}

TEST(AnyTest, AsStringViewReturnsString)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty("Description",
                   "String-constructed json objects can be accessed as string_view, cf. RFC-8259 section 3, 7 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");

    Any unit{std::string{"foo"}};

    const auto value = unit.As<std::string_view>();

    EXPECT_TRUE(value.value() == std::string_view{"foo"});
}

TEST(AnyTest, AsStringViewReturnsWrongTypeForList)
{
    RecordProperty("Verifies", "5310867");
    RecordProperty("ASIL", "B");
    RecordProperty(
        "Description",
        "non String-constructed json objects can not be accessed as string_view, cf. RFC-8259 section 3, 7 and 9");
    RecordProperty("TestType", "requirements-based");                // requirements test
    RecordProperty("DerivationTechnique", "requirements-analysis");  // requirements
    RecordProperty("Priority", "3");

    // Given Any with a specific value
    Any unit{List{}};

    // When trying to get the value as a different type
    const auto value = unit.As<std::string_view>();

    // Then no value is returned, rather the respective error
    EXPECT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), Error::kWrongType);
}

template <typename T1, typename T2>
void TestEqualOperator(T1 lhs, T2 rhs, bool result)
{
    EXPECT_EQ(json::Any(std::move(lhs)) == json::Any(std::move(rhs)), result);
}

TEST(AnyTest, EqualityComparesTypeAndValue)
{
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "Tests the equal comparator of Any.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("Verifies", "::score::json::Any::operator==");
    RecordProperty("DerivationTechnique", "equivalence-classes");  // boundary values
    RecordProperty("Priority", "3");
    {
        std::string content = "content";
        std::string wrong_content = "wrong_content";
        TestEqualOperator(content, content, true);
        TestEqualOperator(content, wrong_content, false);
        TestEqualOperator(content, Null{}, false);
    }
    {
        bool content = true;
        bool wrong_content = false;
        TestEqualOperator(content, content, true);
        TestEqualOperator(content, wrong_content, false);
        TestEqualOperator(content, Null{}, false);
    }
    {
        int8_t content = -42;
        int8_t wrong_content = -43;
        TestEqualOperator(content, content, true);
        TestEqualOperator(content, wrong_content, false);
        TestEqualOperator(content, Null{}, false);
    }
    {
        TestEqualOperator(Null{}, Null{}, true);
        TestEqualOperator(Null{}, 42, false);
    }
    {
        {
            Object content;
            content.insert(std::make_pair("X", 42));
            content.insert(std::make_pair("Y", 42));
            Object correct_content;
            correct_content.insert(std::make_pair("X", 42));
            correct_content.insert(std::make_pair("Y", 42));
            TestEqualOperator(std::move(content), std::move(correct_content), true);
        }
        {
            Object content;
            content.insert(std::make_pair("X", 42));
            content.insert(std::make_pair("Y", 42));
            Object wrong_content;
            wrong_content.insert(std::make_pair("X", 42));
            wrong_content.insert(std::make_pair("Y", 43));
            TestEqualOperator(std::move(content), std::move(wrong_content), false);
        }
        TestEqualOperator(Object{}, Null{}, false);
    }
    {
        List wrong_content = List{};
        wrong_content.emplace_back(Any{});
        TestEqualOperator(List{}, List{}, true);
        TestEqualOperator(List{}, std::move(wrong_content), false);
        TestEqualOperator(List{}, Null{}, false);
    }
}

TEST(AnyTest, CloneByValueCopiesBool)
{
    RecordProperty("Verifies", "::score::json::Any::CloneByValue");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "CloneByValue preserves boolean value equality");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");  // boundary values
    RecordProperty("Priority", "3");

    // Given an Any object holding a boolean
    Any unit{true};

    // When cloning the object
    Any cloned_unit = unit.CloneByValue();

    // Then the cloned Any must contain the same value
    EXPECT_EQ(unit, cloned_unit);
}

TEST(AnyTest, CloneByValueCopiesNumber)
{
    RecordProperty("Verifies", "::score::json::Any::CloneByValue");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "CloneByValue preserves numeric value equality");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");  // boundary values
    RecordProperty("Priority", "3");

    // Given an Any object holding a number
    Any unit{std::uint16_t{42U}};

    // When cloning the object
    Any cloned_unit = unit.CloneByValue();

    // Then the cloned Any must contain the same value
    EXPECT_EQ(unit, cloned_unit);
}

TEST(AnyTest, CloneByValueCopiesNull)
{
    RecordProperty("Verifies", "::score::json::Any::CloneByValue");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "CloneByValue preserves null value equality");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");  // boundary values
    RecordProperty("Priority", "3");

    // Given an Any object holding nothing
    Any unit{};

    // When cloning the object
    Any cloned_unit = unit.CloneByValue();

    // Then the cloned Any must contain the same value
    EXPECT_EQ(unit, cloned_unit);
}

TEST(AnyTest, CloneByValueCopiesString)
{
    RecordProperty("Verifies", "::score::json::Any::CloneByValue");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "CloneByValue preserves string value equality");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");  // boundary values
    RecordProperty("Priority", "2");

    // Given an Any object holding a string
    Any unit{std::string{"foo"}};

    // When cloning the object
    Any cloned_unit = unit.CloneByValue();

    // Then the cloned Any must contain the same value
    EXPECT_EQ(unit, cloned_unit);
}

TEST(AnyTest, CloneByValueCopiesObject)
{
    RecordProperty("Verifies", "::score::json::Any::CloneByValue");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "CloneByValue preserves object value equality");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");  // boundary values
    RecordProperty("Priority", "3");

    // Given an Any object holding a json::Object
    Object object;
    object["number_field"] = Any{42U};
    object["boolean_field"] = Any{true};
    Any unit{std::move(object)};

    // When cloning the object
    auto cloned_unit = unit.CloneByValue();

    // Then the cloned Any must contain the same value
    EXPECT_EQ(unit, cloned_unit);
}

TEST(AnyTest, CloneByValueCopiesList)
{
    RecordProperty("Verifies", "::score::json::Any::CloneByValue");
    RecordProperty("ASIL", "B");
    RecordProperty("Description", "CloneByValue preserves list value equality");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");  // boundary values
    RecordProperty("Priority", "3");

    // Given an Any object holding a List
    List list{};
    list.push_back(Any{42U});
    Any unit{List{std::move(list)}};

    // When cloning the object
    auto cloned_unit = unit.CloneByValue();

    // Then the cloned Any must contain the same value
    EXPECT_EQ(unit, cloned_unit);
}

}  // namespace
}  // namespace json
}  // namespace score
