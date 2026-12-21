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
#include "score/os/qnx/inout_impl.h"
#include <sys/mman.h>
#include <sys/neutrino.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

class InoutTestFixture : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        unit_ = std::make_unique<score::os::qnx::InOutQnx>();

        // Set I/O privileges for the calling thread
        ThreadCtl(_NTO_TCTL_IO, 0);

        address_ = ::mmap_device_io(1, 0x60);
    }

    std::unique_ptr<score::os::qnx::InOutQnx> unit_{};
    uintptr_t address_{};
};

TEST_F(InoutTestFixture, in8TestToReturnNoErrorIfpassValidAddress)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that in8 succeeds when reading an 8-bit value from a valid mapped I/O address.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->in8(address_);
    EXPECT_TRUE(val.has_value());
}

TEST_F(InoutTestFixture, in16ReturnsNoErrorIfPassValidAddress)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that in16 succeeds when reading a 16-bit value from a valid mapped I/O address.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->in16(address_);
    EXPECT_TRUE(val.has_value());
}

TEST_F(InoutTestFixture, in32ReturnNoErrorIfPassValidAddress)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that in32 succeeds when reading a 32-bit value from a valid mapped I/O address.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->in32(address_);
    EXPECT_TRUE(val.has_value());
}

TEST_F(InoutTestFixture, out8ReturnNoErrorIfPassValidAddress)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that out8 succeeds when writing an 8-bit value to a valid mapped I/O address.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->out8(address_, 0xAA);
    EXPECT_TRUE(val.has_value());
}

TEST_F(InoutTestFixture, out16ReturnNoErrorIfPassValidAddress)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that out16 succeeds when writing a 16-bit value to a valid mapped I/O address.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->out16(address_, 0xAA);
    EXPECT_TRUE(val.has_value());
}

TEST_F(InoutTestFixture, out32ReturnNoErrorIfPassValidAddress)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that out32 succeeds when writing a 32-bit value to a valid mapped I/O address.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->out32(address_, 0xAA);
    EXPECT_TRUE(val.has_value());
}
