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
#include "score/mw/log/logging.h"

#include "gtest/gtest.h"

#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <new>

namespace
{

std::atomic<std::size_t> allocation_count{0U};

}  // namespace

// Replacing the global operators affects the whole binary, so this test must not share a binary with other tests.
// Sanitizers provide their own nothrow variant, so it is replaced too, to match the replaced operator delete.
void* operator new(std::size_t size, const std::nothrow_t&) noexcept
{
    ++allocation_count;
    return std::malloc(size);
}

void* operator new(std::size_t size)
{
    void* const memory{::operator new(size, std::nothrow)};
    if (memory == nullptr)
    {
        std::abort();
    }
    return memory;
}

void operator delete(void* memory) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    std::free(memory);
}

namespace score::mw::log
{
namespace
{

std::size_t CountAllocationsOfOneRecord()
{
    const std::size_t count_before{allocation_count.load()};
    LogError() << "record";
    return allocation_count.load() - count_before;
}

TEST(LoggingAllocation, DoesNotAllocateAfterFirstRecord)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__local_allocation_strategy2");
    RecordProperty("Description",
                   "Check that logging to the console allocates heap memory for the first record, which includes the "
                   "initialization, but not for any later record.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // Given an initialized logging framework
    ASSERT_GT(CountAllocationsOfOneRecord(), 0U);

    constexpr int kNumberOfRecords{5};
    for (int record{0}; record < kNumberOfRecords; ++record)
    {
        // When logging another record
        const std::size_t allocations{CountAllocationsOfOneRecord()};

        // Then no heap memory is allocated
        EXPECT_EQ(allocations, 0U) << "record " << record;
    }
}

}  // namespace
}  // namespace score::mw::log
