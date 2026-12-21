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
#include "score/json/json_parser.h"

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <new>
#include <string>
#include <string_view>
#include <vector>

namespace
{

/// @brief Tracks the heap memory requested through the global operator new.
class HeapTracker
{
  public:
    static auto Instance() noexcept -> HeapTracker&
    {
        static HeapTracker instance{};
        return instance;
    }

    auto OnAllocate(const std::size_t size) noexcept -> void
    {
        in_use_ += size;
        if (in_use_ > peak_)
        {
            peak_ = in_use_;
        }
    }

    auto OnDeallocate(const std::size_t size) noexcept -> void
    {
        in_use_ -= size;
    }

    /// @brief Sets the peak to the memory currently in use.
    auto ResetPeak() noexcept -> void
    {
        peak_ = in_use_;
    }

    auto InUse() const noexcept -> std::size_t
    {
        return in_use_;
    }

    auto Peak() const noexcept -> std::size_t
    {
        return peak_;
    }

  private:
    /// @brief Bytes currently allocated.
    std::size_t in_use_{0U};
    /// @brief Highest value of in_use_ since the last ResetPeak().
    std::size_t peak_{0U};
};

/// @brief Size of the header that stores the requested size, keeps the alignment of max_align_t.
constexpr std::size_t kHeaderSize{alignof(std::max_align_t)};

/// @brief Allocates a block that stores the requested size in front of the returned memory.
/// @return The memory, or nullptr if the allocation fails.
auto Allocate(const std::size_t size) noexcept -> void*
{
    void* const block{std::malloc(kHeaderSize + size)};
    if (block == nullptr)
    {
        return nullptr;
    }
    *static_cast<std::size_t*>(block) = size;
    HeapTracker::Instance().OnAllocate(size);
    return static_cast<char*>(block) + kHeaderSize;
}

auto AllocateOrAbort(const std::size_t size) noexcept -> void*
{
    void* const memory{Allocate(size)};
    if (memory == nullptr)
    {
        std::abort();
    }
    return memory;
}

auto Deallocate(void* const memory) noexcept -> void
{
    if (memory == nullptr)
    {
        return;
    }
    void* const block{static_cast<char*>(memory) - kHeaderSize};
    HeapTracker::Instance().OnDeallocate(*static_cast<std::size_t*>(block));
    std::free(block);
}

}  // namespace

// All non-aligned forms are replaced, so that every allocation is paired with the matching deallocation, also when a
// sanitizer runtime provides its own forms.
void* operator new(const std::size_t size)
{
    return AllocateOrAbort(size);
}

void* operator new[](const std::size_t size)
{
    return AllocateOrAbort(size);
}

void* operator new(const std::size_t size, const std::nothrow_t&) noexcept
{
    return Allocate(size);
}

void* operator new[](const std::size_t size, const std::nothrow_t&) noexcept
{
    return Allocate(size);
}

void operator delete(void* const memory) noexcept
{
    Deallocate(memory);
}

void operator delete[](void* const memory) noexcept
{
    Deallocate(memory);
}

void operator delete(void* const memory, std::size_t) noexcept
{
    Deallocate(memory);
}

void operator delete[](void* const memory, std::size_t) noexcept
{
    Deallocate(memory);
}

void operator delete(void* const memory, const std::nothrow_t&) noexcept
{
    Deallocate(memory);
}

void operator delete[](void* const memory, const std::nothrow_t&) noexcept
{
    Deallocate(memory);
}

namespace score::json
{
namespace
{

/// @brief Number of elements per document shape; the heap bound is linear in the number of values.
/// @details One element more than a power of two maximizes the transient memory of a growing array.
constexpr std::size_t kElementCount{(std::size_t{1U} << 14U) + 1U};

/// @brief Length of strings and keys that the standard library stores on the heap.
constexpr std::size_t kHeapStringSize{24U};

/// @brief Heap bound of a parse call, see comp_req__json__parse_heap_bound.
constexpr std::size_t kHeapBytesPerValue{256U};
constexpr std::size_t kHeapBytesPerInputByte{4U};
constexpr std::size_t kHeapBytesPerPathByte{128U};
constexpr std::size_t kHeapFixedBytes{std::size_t{128U} * 1024U};

auto HeapBound(const std::size_t value_count, const std::size_t input_size, const std::size_t path_size = 0U)
    -> std::size_t
{
    return (kHeapBytesPerValue * value_count) + (kHeapBytesPerInputByte * input_size) +
           (kHeapBytesPerPathByte * path_size) + kHeapFixedBytes;
}

/// @brief Returns an array with kElementCount elements, each produced by make_element.
auto MakeArray(const std::function<std::string(std::size_t)>& make_element) -> std::string
{
    std::string input{"["};
    for (std::size_t index{0U}; index < kElementCount; ++index)
    {
        input += (index == 0U) ? "" : ",";
        input += make_element(index);
    }
    return input + "]";
}

/// @brief Returns an object with kElementCount members, each produced by make_member.
auto MakeObject(const std::function<std::string(std::size_t)>& make_member) -> std::string
{
    std::string input{"{"};
    for (std::size_t index{0U}; index < kElementCount; ++index)
    {
        input += (index == 0U) ? "" : ",";
        input += make_member(index);
    }
    return input + "}";
}

auto MakeKey(const std::size_t index, const std::size_t width) -> std::string
{
    std::string key{std::to_string(index)};
    return "\"" + std::string(width - key.size(), 'k') + key + "\"";
}

/// @brief Returns the peak heap memory requested by parse in addition to the memory in use before the call.
auto MeasurePeak(const std::function<void()>& parse) -> std::size_t
{
    auto& tracker{HeapTracker::Instance()};
    const auto baseline{tracker.InUse()};
    tracker.ResetPeak();
    parse();
    return tracker.Peak() - baseline;
}

struct Shape
{
    std::string_view name;
    std::size_t value_count;
    std::string input;
};

class JsonParserHeapTest : public testing::Test
{
  protected:
    static auto Shapes() -> std::vector<Shape>
    {
        const auto scalar{[](std::size_t) {
            return std::string{"0"};
        }};
        const auto empty_object{[](std::size_t) {
            return std::string{"{}"};
        }};
        const auto empty_array{[](std::size_t) {
            return std::string{"[]"};
        }};
        // 24 characters exceed the small string optimization of libstdc++ (15) and libc++ (22).
        const auto short_heap_string{[](std::size_t index) {
            return MakeKey(index, kHeapStringSize);
        }};
        const auto object_member{[](std::size_t index) {
            return MakeKey(index, 8U) + ":{}";
        }};
        const auto array_member{[](std::size_t index) {
            return MakeKey(index, 8U) + ":[]";
        }};
        const auto heap_key_member{[](std::size_t index) {
            return MakeKey(index, kHeapStringSize) + ":0";
        }};
        const auto single_value_array{[](std::size_t) {
            return std::string{"[0]"};
        }};
        const auto floating_point{[](std::size_t) {
            return std::string{"-1.25e-3"};
        }};

        // The root and one value per element, or two values for single value arrays.
        constexpr std::size_t kValueCount{1U + kElementCount};
        constexpr std::size_t kLongStringSize{std::size_t{256U} * 1024U};
        return {
            {"scalars in array", kValueCount, MakeArray(scalar)},
            {"empty objects in array", kValueCount, MakeArray(empty_object)},
            {"empty arrays in array", kValueCount, MakeArray(empty_array)},
            {"heap strings in array", kValueCount, MakeArray(short_heap_string)},
            {"single value arrays in array", 1U + (2U * kElementCount), MakeArray(single_value_array)},
            {"empty objects as members", kValueCount, MakeObject(object_member)},
            {"empty arrays as members", kValueCount, MakeObject(array_member)},
            {"heap keys", kValueCount, MakeObject(heap_key_member)},
            {"long plain string", 2U, "[\"" + std::string(kLongStringSize, 'a') + "\"]"},
            {"long escaped string", 2U, "[\"" + std::string(kLongStringSize, 'a') + "\\n\"]"},
            {"long escaped key", 2U, "{\"" + std::string(kLongStringSize, 'a') + "\\n\":0}"},
            {"floating-point numbers in array", kValueCount, MakeArray(floating_point)},
            {"long mantissa", 2U, "[1." + std::string(kLongStringSize, '3') + "]"},
        };
    }
};

TEST_F(JsonParserHeapTest, FromBufferStaysWithinHeapBound)
{
    const JsonParser parser{};
    for (const auto& shape : Shapes())
    {
        bool parsed{false};
        const auto peak{MeasurePeak([&parser, &shape, &parsed]() {
            parsed = parser.FromBuffer(shape.input).has_value();
        })};
        EXPECT_TRUE(parsed) << shape.name;
        EXPECT_LE(peak, HeapBound(shape.value_count, shape.input.size())) << shape.name;
    }
}

TEST_F(JsonParserHeapTest, FromFileStaysWithinHeapBound)
{
    const JsonParser parser{};
    const auto file_path{testing::TempDir() + "heap_bound.json"};
    for (const auto& shape : Shapes())
    {
        std::ofstream file{file_path};
        file << shape.input;
        file.close();
        ASSERT_FALSE(file.fail());

        bool parsed{false};
        const auto peak{MeasurePeak([&parser, &file_path, &parsed]() {
            parsed = parser.FromFile(file_path).has_value();
        })};
        EXPECT_TRUE(parsed) << shape.name;
        EXPECT_LE(peak, HeapBound(shape.value_count, shape.input.size(), file_path.size())) << shape.name;
    }
}

TEST_F(JsonParserHeapTest, FromFileWithLongPathStaysWithinHeapBound)
{
    const auto directory{testing::TempDir()};
    {
        std::ofstream file{directory + "long_path.json"};
        file << "[]";
    }
    // Each "./" component allocates heap memory while the path is parsed, independent of the JSON data.
    // The path is as long as the platform allows; PATH_MAX includes the terminating null character.
    constexpr std::string_view kFileName{"long_path.json"};
    constexpr std::size_t kMaxPathLength{static_cast<std::size_t>(PATH_MAX) - 1U};
    std::string file_path{directory};
    while ((file_path.size() + 2U + kFileName.size()) <= kMaxPathLength)
    {
        file_path += "./";
    }
    file_path += kFileName;

    bool parsed{false};
    const auto peak{MeasurePeak([&file_path, &parsed]() {
        parsed = JsonParser{}.FromFile(file_path).has_value();
    })};
    EXPECT_TRUE(parsed);
    EXPECT_LE(peak, HeapBound(1U, 2U, file_path.size()));
}

}  // namespace
}  // namespace score::json
