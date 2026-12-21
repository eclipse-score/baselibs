# JSON

- [JSON](#json)
  - [Usage](#usage)
    - [Bazel target](#bazel-target)
    - [Loading a JSON document from a file](#loading-a-json-document-from-a-file)
    - [Maximum nesting depth](#maximum-nesting-depth)
    - [Maximum number of values](#maximum-number-of-values)
    - [Accessing elements from a JSON object](#accessing-elements-from-a-json-object)
    - [Accessing elements from a JSON list](#accessing-elements-from-a-json-list)
    - [Accessing numbers from a JSON document](#accessing-numbers-from-a-json-document)
    - [Accessing strings from a JSON document](#accessing-strings-from-a-json-document)
    - [Simplified usage](#simplified-usage)
      - [Calling convention: pass the object by `std::cref`](#calling-convention-pass-the-object-by-stdcref)
      - [Accessing a nested attribute](#accessing-a-nested-attribute)
      - [Optional attributes: default on missing key, fail on wrong type](#optional-attributes-default-on-missing-key-fail-on-wrong-type)
    - [Declarative parsing of JSON data](#declarative-parsing-of-json-data)
  - [Design](#design)
  - [Constraints](#constraints)
    - [Number grammar](#number-grammar)
  - [Requirements](#requirements)
  - [Assumptions of Use](#assumptions-of-use)

This JSON library is designed as an abstraction layer over the underlying JSON implementation. At the moment it
uses vaJson from Vector for parsing, which is ASIL D certified. Serialization is built on the vaJson writer.

This library requires to be ASIL B certified, so it can be used in other ASIL B
certified components.

Mid-Term goal is that all JSON usages within the platform are based on this
abstraction and use-cases that are not yet covered are extended.

## Usage

### Bazel target

This library offers the Bazel target `//score/json`, which is ASIL B certified. It uses the vaJson parser from
Vector, the only parser this library supports.

Additionally, there is [another](#declarative-parsing-of-json-data) Bazel target, `//score/json:json_serializer`, which is **not** ASIL B certified.

Public targets expose the JSON API and data model, while parser and writer implementation dependencies remain private.
Neither the parser nor the writer implementation depends on the other.
The `mock` target uses only the parser and writer interfaces.

For tests, the test-only target `//score/json:json_literals` provides the `_json` string literal.
It parses a string literal into a `json::Any`; on a parsing error, it prints the reason and terminates.
Import it with `using score::json::literals::operator""_json;`.

### Loading a JSON document from a file

```c++
#include "score/json/json_parser.h"

score::json::JsonParser json_parser_obj;
auto const root = json_parser_obj.FromFile("score/json/examples/example.json");
if (!root.has_value())
{
    score::mw::log::LogError() << "Failed to load json: " << root.error();
    return root.error();
}
```

### Maximum nesting depth

`JsonParser` limits nesting to a fixed maximum depth of 64.
The limit is not configurable.

Depth counts arrays and objects on a root-to-value path, including the root container.
A scalar root has depth 0, `[]` and `{}` have depth 1, and `[[0]]` has depth 2.
Sibling containers, keys, scalar leaves and brackets inside strings do not add depth.
The limit is inclusive; a document nested 64 levels deep is accepted and one nested 65 levels deep is rejected.
`FromBuffer` and `FromFile` return `Error::kParsingError` when a container would exceed the limit.
Each call has an independent depth budget, including after a rejected document.
The `_json` literal uses the same limit and terminates on excessive depth, like any other parse error.

The limit is a conservative policy value, not a platform-qualified stack bound.
Integrators must validate it against their thread stack, platform and toolchain, including partial-tree cleanup, destruction, cloning, comparison and serialization.
This limit does not constrain manually constructed or later-mutated trees, document length, container width, key/string sizes, heap consumption or processing time.

### Maximum number of values

`JsonParser` limits a document to a fixed maximum of 1048576 values.
The limit is not configurable.

Every value counts, including the root, arrays, objects, strings, numbers, booleans and `null`; object member names do not count.
The limit is inclusive; a document with 1048576 values is accepted and one with 1048577 values is rejected.
`FromBuffer` and `FromFile` return `Error::kParsingError` when a value would exceed the limit.
The `_json` literal uses the same limit and terminates on too many values, like any other parse error.

The limit bounds the heap memory a parse call holds at any time to 256 bytes per value, plus 4 bytes per byte of input, plus 128 bytes per byte of the file path for `FromFile`, plus 128 KiB.
This includes the returned tree and, for `FromFile`, the file content, but not the overhead of the heap allocator or the caller's buffer.
For `FromFile`, the bound assumes that the file does not change while it is read.
Integrators must provide this heap budget for each concurrent parse call; a parse call terminates the process if an allocation fails.

### Accessing elements from a JSON object

In `score::json`, a JSON object is represented by a `std::map`, so its members are ordered by key.
Thus you can use a JSON object like you would use a `std::map`.

Here is an excerpt from the [example code](./examples/json_object.cpp) for JSON objects:

```c++
// Access the root element of the document as an object/dictionary type.
const auto& obj_result = root.value().As<score::json::Object>();
if (!obj_result.has_value())
{
    score::mw::log::LogError() << "Error: root element is not an object.";
    return -1;
}
const auto& obj = obj_result.value().get();

// Iterating over a dictionary elements with key and value
for (const auto& element : obj)
{
    if (element.second.As<std::string>().has_value())
    {
        score::mw::log::LogInfo() << element.first.GetAsStringView()                          // key
                                  << ": " << element.second.As<std::string>().value().get();  // value
    }
}

// JSON objects can be used just like a std::map.
const auto foo = obj.find("key");
if (foo == obj.end())
{
    score::mw::log::LogInfo() << "Failed to find 'key' in object.";
    return -1;
}
const auto foo_value = foo->second.As<bool>();
if (foo_value.has_value())
{
    score::mw::log::LogInfo() << "key: " << foo_value.value();
}
```

### Accessing elements from a JSON list

In `score::json`, a JSON list is represented by a `std::vector`. However, note
that a JSON list may contain elements with heterogeneous types. Here is an
excerpt from the [example code](./examples/json_list.cpp) for JSON lists:

```c++
// Check if the root object contains a List under key "my_array".
const auto my_array_iter = obj.find("my_array");
if (my_array_iter == obj.end())
{
    score::mw::log::LogError() << "Error: could not find my_array.";
    return -1;
}

// Check that my_array is in fact a JSON list/array.
const auto my_array_result = my_array_iter->second.As<score::json::List>();
if (!my_array_result.has_value())
{
    score::mw::log::LogError() << "Error: my_array is not a list.";
    return -1;
}

// Iterate over my_array
for (const auto& element : my_array_result.value().get())
{
    const auto integer = element.As<std::int64_t>();
    if (integer.has_value())
    {
        score::mw::log::LogInfo() << integer.value();
    }

    const auto& message = element.As<std::string>();
    if (message.has_value())
    {
        score::mw::log::LogInfo() << message.value().get();
    }

    const auto null = element.As<score::json::Null>();
    if (null.has_value())
    {
        score::mw::log::LogInfo() << "Null";
    }

    const auto pi = element.As<float>();
    if (pi.has_value())
    {
        score::mw::log::LogInfo() << pi.value();
    }
}
```

### Accessing numbers from a JSON document

`score::json` supports the following arithmetic types:

- Boolean: `bool`
- Unsigned: `uint8_t`, `uint16_t`, `uint32_t`, `uint64_t`
- Signed: `int8_t`, `int16_t`, `int32_t`, `int64_t`
- Floating point: `float`, `double`

If the value lies outside the range of the requested type, a `kOutOfRange` error is returned.
If the value lies within the range but cannot be converted, e.g. a fractional value requested as an integer type, a `kWrongType` error is returned.
The result depends on the value, on whether the number is an integer or a floating-point value and on the requested type, but not on the type the number was created from.
For example, a number created from `std::int32_t{5}` can be read as `std::uint8_t`, and `5000000000` can be read as `double`.
An integer is converted to a floating-point type only if the type represents it exactly, so `16777217` cannot be read as `float`.
A floating-point value is rounded when requested as `float`, so `16777217.0` is read as `16777216.0F`.
To access the value, use the `As<T>()` method, where `T` is one of the types above, on instances of `score::json::Any` and `score::json::Number`:

```c++
const auto integer = element.As<std::int64_t>();
if (integer.has_value())
{
    score::mw::log::LogError() << integer.value();
}
```

A number stores a non-negative integer as `std::uint64_t`, a negative integer as `std::int64_t` and any other value as `double`.
A number is an integer if it is created from an integer type, or parsed from a JSON number without fraction and exponent that fits into one of these integer types.
`score::json::Number::Visit()` passes the stored value to a visitor that accepts these three types.
A number created from `float` holds the equal `double` and is written with all digits of that `double`, for example `0.1F` as `0.10000000149011612`.
A floating-point value without fractional part can be written as an integer, for example `16777217.0` as `16777217`, and is then parsed as an integer, which cannot be read as `float`.

Two numbers are equal if they have the same mathematical value, regardless of their stored types.
For example, `5`, `5U` and `5.0` are equal, but `1e-20` and `2e-20` are not.
NaN is not equal to any number, including itself.
Equality compares only the values.
It does not mean that both numbers convert to the same result: `16777217` and `16777217.0` are equal, but only `16777217.0` can be read as `float`.

`score::json::ArithmeticType` and the `score::json::Number` constructor taking it are deprecated.
Construct a `score::json::Number` directly from the arithmetic value instead.

Please see tests and design for more detailed usage.

### Accessing strings from a JSON document

There are two ways to get a string from an instance of `Any`. The first is to
get it as `std::reference_wrapper<const std::string>` and then use `get()` is to
access the underlying string:

```c++
const auto str = element.As<std::string>();
if (str.has_value())
{
    score::mw::log::LogError() << str.value().get();
}
```

The alternative is getting it directly as `std::string_view`:

```c++
const auto str = element.As<std::string_view>();
if (str.has_value())
{
    score::mw::log::LogError() << str.value();
}
```

**Note** that the lifetime of any returned `reference_wrapper` and `string_view` is bound by the lifetime of the JSON `root` object, that is returned e.g. by `JsonParser::FromFile()`.
We have to put the content to another owner if we want to access the value after the destruction of the `root` instance.

### Simplified usage

Finding attributes of an object requires a sequence of repetitive steps.
Specially when dealing with nested objects, the boilerplate code resulting from
the successive searches and conversions can get in the way of readability.

Thus an optional layer of syntax-sugar is provided by `score::json::GetAttribute`
(declared in `score/json/object.h`, which is pulled in by
`score/json/json_parser.h`), that aims to avoid the repetitive code.

#### Calling convention: pass the object by `std::cref`

`GetAttribute<T>` accepts only `std::reference_wrapper<const json::Object>` or
`Result<std::reference_wrapper<const json::Object>>`. There is deliberately no
overload taking a raw `const json::Object&`: the reference wrapper prevents
binding a temporary object to the accessor and thus prevents dangling references,
because the returned `Result` may itself hold a reference into the object.

Therefore, wrapping an object with `std::cref` is the intended calling
convention:

```c++
const auto width = GetAttribute<std::uint64_t>(std::cref(size_object), "width");
```

The `Result` overload exists so that a call can be chained directly on the result
of a previous call without unwrapping it. `As<json::Object>()` already returns
`Result<std::reference_wrapper<const json::Object>>`, so its result can also be
passed as-is:

```c++
const auto root_object = root.value().As<json::Object>();
const auto widget = GetAttribute<json::Object>(root_object, "widget");
```

#### Accessing a nested attribute

Suppose one wants to retrieve the property `widget.geometry.size.width` from a
JSON with a structure similar to:

```json
{
  ...
  "widget": {
    "color": "blue",
    "geometry": {
      "shape": "rectangle",
      "size": {
        "height": 10,
        "width": 20,
        "unit": "px"
      },
      ...
    },
    ...
  }
  ...
}
```

Using the syntax-sugar layer, one could accomplish it as:

```c++
Result<std::uint64_t> GetWidgetWidth(const json::Object& main_object)
{
    const auto widget = GetAttribute<json::Object>(std::cref(main_object), "widget");
    const auto geometry = GetAttribute<json::Object>(widget, "geometry");
    const auto size = GetAttribute<json::Object>(geometry, "size");
    return GetAttribute<std::uint64_t>(size, "width");
}
```

Only the first call needs `std::cref`. Every intermediate `Result` is forwarded
directly, and an error of any step is propagated to the final result, so the
error only needs to be checked once at the end.

#### Optional attributes: default on missing key, fail on wrong type

A common pattern when parsing configuration is: use a default value if the key
is absent, but report an error if the key is present with an unexpected type.

One would need to check for `json::Error::kKeyNotFound` explicitly and let all
other errors propagate:

```c++
/// Returns `default_value` if "timeout_ms" is absent, an error if it is present but not an integer.
Result<std::uint64_t> GetTimeoutMs(const json::Object& config, const std::uint64_t default_value)
{
    const auto timeout = GetAttribute<std::uint64_t>(std::cref(config), "timeout_ms");
    if ((!timeout.has_value()) && (timeout.error() == json::Error::kKeyNotFound))
    {
        return default_value;
    }
    return timeout;
}
```

The same pattern works for optional nested objects, where `kKeyNotFound` means
"section not configured" and `kWrongType` means "section is malformed".

See the [unit tests](./object_test.cpp) for details.

### Error codes

Every failure is reported as a `score::json::Error`.
Where available, the user message of the error names the reason.

| Error code      | Reported when |
|-----------------|---------------|
| `kParsingError` | The input is not valid JSON, or it holds data the data model cannot represent, e.g. duplicate member names. |
| `kIoError`      | A JSON file cannot be opened, read, written, or committed. |
| `kWrongType`    | A value is requested as a type it does not have or cannot be converted to, e.g. a fractional number as an integer type. |
| `kOutOfRange`   | A number is requested as a type whose range does not include it. |
| `kKeyNotFound`  | An object has no member with the requested name. |
| `kInvalidValue` | A value has the expected type, but its content is not accepted, e.g. NaN, infinity or a string that is not valid UTF-8 cannot be written as JSON. |

`kInvalidFilePath` and `kUnknownError` are not reported by this library.

### Declarative parsing of JSON data

An alternative to navigating the tree of json objects is to declare C++ structs
that resemble the scheme of the JSON data and converting the top-level `json::Any`
into the declared type hierarchy and vice versa. This can be done using the
functions `FromJsonAny` and `ToJsonAny` from the `json` namespace.

The serialization and deserialization of the data is achieved through static
reflection. Therefore, serializing data will lead to a compilation error in
case the data structure is not serializable to JSON. Converting from JSON,
however, might lead to runtime errors because the JSON data might not match the
declared data structure. Therefore, `FromJsonAny` returns a `Result<T>`,
indicating whether deserialization was successful. Please also note that, for
deserialization, `json::Any` is handed over by-value, so that its data can
be moved-from where possible.

The following example demonstrates the usage of the declarative JSON parser:

```c++
#include <static_reflection_with_serialization/visitor/visit_as_struct.h>

#include "score/json/json_literals.h"
#include "score/json/json_serializer.h"

using score::json::literals::operator""_json;

struct Size
{
    std::uint64_t width{};
    std::uint64_t height{};
    std::string unit{};
};

SCORE_STRUCT_VISITABLE(Size, width, height, unit)

void SerializeToJsonAny()
{
    Size size{10, 20, "px"};
    auto json_any = score::json::ToJsonAny(size);
    // json_any is now a json::Any object with the following structure:
    // {
    //     "width": 10,
    //     "height": 20,
    //     "unit": "px"
    // }
}

void DeserializeFromJson()
{
    // The _json literal is test-only; production code parses with JsonParser instead.
    auto json = R"({
        "width": 10,
        "height": 20,
        "unit": "px"
    })"_json;

    auto size = score::json::FromJsonAny<Size>(std::move(json));
    if (size.has_value())
    {
        // size.value() is now a Size object with the following values:
        // width = 10
        // height = 20
        // unit = "px"
    }
    else
    {
        // size.error() contains the reason why deserialization failed
    }
}
```

One reason why deserialization fails is because of missing fields in the JSON.
If a field is optional, and you want to tolerate missing fields, you may wrap
the field type into an `std::optional` to indicate that deserialization should
not fail if the field is missing. If there is no data for that field, its value
will be `std::nullopt`.

A JSON `null` deserializes to `std::nullopt` for any `std::optional`, also for list entries and top-level values.
`null` for a non-optional type other than `Any` fails with `kWrongType`.
On serialization, an empty `std::optional` struct field is omitted, and any other empty `std::optional` is written as `null`.

If deserialization fails, the error code tells the cause, e.g. `kKeyNotFound`, `kWrongType` or `kOutOfRange`.
The user message of the error names the innermost field that failed, also inside nested structs, vectors and optionals.
For example, deserializing `{"width": 10, "height": -1, "unit": "px"}` into `Size` returns `kOutOfRange` with the user message `height`.

Currently, the following data types can be serialized to and from JSON:

* std::string
* bool
* Any arithmetic type (int, float, double, etc.)
* std::vector of any JSON-serializable type
* Any visitable struct that consists of JSON-serializable types
* std::optional of any JSON-serializable type

## Design

[Detailed design](detailed_design/README.md)

## Constraints

We have a couple of constraints with this library. We avoid implementing these
since they would require high amount of work. Please be aware and note:

- No support for duplicate member names in an object (parsing fails)
- No support for online schema validation (we expect that this is done offline)
- Only support for JSON Standard [RFC-8259](https://datatracker.ietf.org/doc/html/rfc8259), plus the number extension described in [Number grammar](#number-grammar)
- Strings and object member names must be well-formed UTF-8 according to [RFC 3629](https://www.rfc-editor.org/rfc/rfc3629); parsing and writing fail for other bytes, e.g. Latin-1 text or binary data

### Number grammar

The parser accepts the number grammar of [RFC 8259, section 6](https://datatracker.ietf.org/doc/html/rfc8259#section-6), extended by hexadecimal integers:

```text
number  = [ "-" ] ( hex-int / ( int [ frac ] [ exp ] ) )
hex-int = "0" ( "x" / "X" ) 1*HEXDIG      ; extension, not part of RFC 8259
int     = "0" / ( digit1-9 *DIGIT )
frac    = "." 1*DIGIT
exp     = ( "e" / "E" ) [ "-" / "+" ] 1*DIGIT
```

Any other number literal is rejected with a parse error, e.g. `01`, `+1`, `.5`, `1.`, `1.e5`, `1e`, `0x`, `0x1p3`, `0x1.8`.

Hexadecimal numbers such as `0xdd` or `-0X10` are integers only.
Their value must fit into `std::int64_t` or `std::uint64_t`, otherwise parsing fails.
Hex digits may be lowercase or uppercase.

The writer always emits decimal numbers, so hexadecimal notation is not preserved when a parsed document is written back.
Use decimal numbers for documents that must be interoperable with other RFC 8259 parsers.

## Requirements

For the most up to date information on Requirements please follow the provided links to CodeBeamer.

Adaptive Platform SW Safety Requirements
- [The users of the vaJson Library SHALL guarantee the integrity of the data used to initialize the `score::json::internal::parser::JsonData` buffer.](broken_link_c/issue/6576406)

[SW Component Requirements](broken_link_c/tracker/566325?workingSetId=-1&layout_name=document&subtreeRoot=5310849)
- The JSON-Library shall support at least the functional set of RFC-8259.
- The JSON-Library shall not change or manipulate the data that is read from a filesystem.

vaJson Requirements (taken from the safety manual)
- vaJson shall provide a service to check the well-formedness of JSON data.
- vaJson shall provide a service to parse JSON data according to RFC8259.
- vaJson shall provide a service to listen to events for every parsed JSON item.

## Assumptions of Use

For the most up to date information on AoUs please follow the provided links to CodeBeamer or have a look into the respective safety manual.

[AoUs for this library](broken_link_c/tracker/938306?view_id=-2&layout_name=document&subtreeRoot=16556079)
- Avoid using real number values if rounding errors have safety impact
- Filesystem Integrity Responsibility Lies with the User

This library provides the functionality to read and write JSON files/data from and to the filesystem however this functionality is considered ASIL QM as this library itself does not do any filesystem integrity checks. The responsibility of filesystem integrity lies within the user (see AoU).

[AoUs for vaJson (taken from the safety manual)](broken_link_c/tracker/940190?view_id=-11&layout_name=document&subtreeRoot=6204897)
- The user of MICROSAR Adaptive Safe shall ensure the integrity of the character
buffer used to initialize vaJson where safety requirements are assumed.
- The user of MICROSAR Adaptive Safe shall ensure the integrity of the file when
initializing vaJson from a path to the file where safety requirements are assumed.
