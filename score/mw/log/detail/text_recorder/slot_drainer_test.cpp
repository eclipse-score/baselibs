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
#include "score/mw/log/detail/text_recorder/slot_drainer.h"

#include "score/mw/log/detail/error.h"
#include "score/mw/log/detail/text_recorder/mock/message_builder_mock.h"
#include "score/os/mocklib/unistdmock.h"

#include "gtest/gtest.h"

#include <score/expected.hpp>

namespace score
{
namespace mw
{
namespace log
{
namespace detail
{
namespace
{

using ::testing::_;
using ::testing::Exactly;
using ::testing::Return;

using SpanData = score::cpp::span<const std::uint8_t>;
using OptionalSpan = score::cpp::optional<SpanData>;

constexpr std::uint32_t kLimitSlotsInOneCycle{32};

class SlotDrainerFixture : public ::testing::Test
{
  public:
    void SetUp() override
    {
        unistd_ptr_ = score::cpp::pmr::make_unique<score::os::UnistdMock>(score::cpp::pmr::get_default_resource());
        unistd_mock_ = unistd_ptr_.get();

        allocator_ = std::make_unique<CircularAllocator<LogRecord>>(pool_size_);

        message_builder_mock_ = std::make_unique<mock::MessageBuilderMock>();

        raw_message_builder_mock_ = message_builder_mock_.get();
        message_builder_ = std::move(message_builder_mock_);
    }
    void TearDown() override {}

  private:
    const std::uint8_t pool_size_ = 8;  //  arbitrary size of circular allocator

  protected:
    const std::uint8_t data_table_[64] = {};  //  some memory used in test

    score::cpp::pmr::unique_ptr<::score::os::UnistdMock> unistd_ptr_{};
    ::score::os::UnistdMock* unistd_mock_{};
    std::unique_ptr<IMessageBuilder> message_builder_ = nullptr;
    std::shared_ptr<CircularAllocator<LogRecord>> allocator_ = nullptr;
    std::int32_t file_descriptor_ = 23;  //  random number file descriptor
    std::unique_ptr<mock::MessageBuilderMock> message_builder_mock_ = nullptr;
    mock::MessageBuilderMock* raw_message_builder_mock_ = nullptr;
};

TEST_F(SlotDrainerFixture, TestOneWriteFileFailurePath)
{
    RecordProperty("Description", "Writes will fail with IO error in case of failure path.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");  // equivalence classes

    //  Given write file error
    SlotDrainer unit(
        std::move(message_builder_), allocator_, file_descriptor_, std::move(unistd_ptr_), kLimitSlotsInOneCycle);

    EXPECT_CALL(*raw_message_builder_mock_, GetNextSpan)
        .WillOnce(Return(OptionalSpan{}))  //  first unitialized
        .WillOnce(Return(
            score::cpp::span<const std::uint8_t>(data_table_, sizeof(data_table_))));  //  actual data to be written

    EXPECT_CALL(*raw_message_builder_mock_, SetNextMessage(_)).Times(Exactly(1));

    EXPECT_CALL(*unistd_mock_, write(file_descriptor_, _, _))
        .WillRepeatedly(Return(score::cpp::unexpected<score::os::Error>(score::os::Error::createFromErrno(EIO))));

    const auto slot = allocator_->AcquireSlotToWrite();
    EXPECT_TRUE(slot.has_value());

    //  Cast is not harmful because CircullarAllocator object size is within range of uint8_t
    unit.PushBack(SlotHandle{static_cast<SlotIndex>(slot.value())});
    unit.Flush();
}

TEST_F(SlotDrainerFixture, IncompleteWriteFileShouldMakeFlushSpansReturnWouldBlock)
{
    RecordProperty("Description", "If write not completed, the Flush API would wait till flushing is complete.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");  // equivalence classes

    //  Given write file error
    SlotDrainer unit(
        std::move(message_builder_), allocator_, file_descriptor_, std::move(unistd_ptr_), kLimitSlotsInOneCycle);

    EXPECT_CALL(*raw_message_builder_mock_, GetNextSpan)
        .WillOnce(Return(OptionalSpan{}))  //  first unitialized
        .WillOnce(Return(
            score::cpp::span<const std::uint8_t>(data_table_, sizeof(data_table_))));  //  actual data to be written

    EXPECT_CALL(*raw_message_builder_mock_, SetNextMessage(_)).Times(Exactly(1));

    EXPECT_CALL(*unistd_mock_, write(file_descriptor_, _, _))
        .WillOnce([](int, const void*, size_t) {
            return 1;
        })
        .WillOnce([](int, const void*, size_t) {
            return 1;
        });

    const auto slot = allocator_->AcquireSlotToWrite();
    EXPECT_TRUE(slot.has_value());

    //  Cast is not harmful because CircullarAllocator object size is within range of uint8_t
    unit.PushBack(SlotHandle{static_cast<SlotIndex>(slot.value())});
    unit.Flush();
}

TEST_F(SlotDrainerFixture, SlotBeingFlushedShallBeReleasedEvenIfQueueIsRefilledMeanwhile)
{
    RecordProperty("ASIL", "B");
    RecordProperty("PartiallyVerifies", "comp_req__log__local_allocation_strategy2");
    RecordProperty("Description",
                   "The slot which is partially written shall be released after it is flushed, independent of later "
                   "queued slots.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "error-guessing");

    constexpr std::size_t kQueueCapacity = 1024UL;
    constexpr SlotIndex kUnusedSlot = 7U;

    SlotDrainer unit(
        std::move(message_builder_), allocator_, file_descriptor_, std::move(unistd_ptr_), kLimitSlotsInOneCycle);

    EXPECT_CALL(*raw_message_builder_mock_, GetNextSpan)
        .WillOnce(Return(OptionalSpan{}))
        .WillOnce(Return(SpanData(data_table_, sizeof(data_table_))))
        .WillRepeatedly(Return(OptionalSpan{}));
    EXPECT_CALL(*raw_message_builder_mock_, SetNextMessage(_)).Times(::testing::AnyNumber());

    bool first_write = true;
    EXPECT_CALL(*unistd_mock_, write(file_descriptor_, _, _))
        .WillRepeatedly([&first_write](int, const void*, size_t size) {
            const auto written = first_write ? size_t{1} : size;
            first_write = false;
            return static_cast<ssize_t>(written);
        });

    const auto slot = allocator_->AcquireSlotToWrite();
    ASSERT_TRUE(slot.has_value());
    unit.PushBack(SlotHandle{static_cast<SlotIndex>(slot.value())});
    unit.Flush();
    ASSERT_EQ(allocator_->GetUsedCount(), 1UL);

    for (std::size_t i = 0; i < kQueueCapacity; i++)
    {
        unit.PushBack(SlotHandle{kUnusedSlot});
    }
    unit.Flush();

    EXPECT_EQ(allocator_->GetUsedCount(), 0UL);
}

TEST_F(SlotDrainerFixture, TestOneSlotOneSpan)
{
    RecordProperty("Description", "Writes shall succeed in case of proper arguments.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");  // equivalence classes

    //  Given one slot flushed
    SlotDrainer unit(
        std::move(message_builder_), allocator_, file_descriptor_, std::move(unistd_ptr_), kLimitSlotsInOneCycle);

    //  Expect sequence of calls to check if any spans from possible previous slots are remaining:
    EXPECT_CALL(*raw_message_builder_mock_, GetNextSpan)
        .WillOnce(Return(OptionalSpan{}))  //  first unitialized
        .WillOnce(Return(
            score::cpp::span<const std::uint8_t>(data_table_, sizeof(data_table_))))  //  actual data to be written
        .WillOnce(Return(OptionalSpan{}))                                             //  spans depleted in a slot
        .WillOnce(Return(OptionalSpan{}));                                            //  spans depleted in a slot

    EXPECT_CALL(*raw_message_builder_mock_, SetNextMessage(_)).Times(Exactly(1));

    EXPECT_CALL(*unistd_mock_, write(file_descriptor_, data_table_, sizeof(data_table_)))
        .WillOnce([](int, const void*, size_t) {
            return sizeof(data_table_);
        });

    const auto slot = allocator_->AcquireSlotToWrite();
    EXPECT_TRUE(slot.has_value());

    //  Cast is not harmful because CircullarAllocator object size is within range of uint8_t
    unit.PushBack(SlotHandle{static_cast<SlotIndex>(slot.value())});
    unit.Flush();
}

TEST_F(SlotDrainerFixture, TestTooManySlotsForSingleCallShallNotBeAbleToFlushAllSlots)
{
    RecordProperty("Description",
                   "Fails to flush all slots in case of exceeding the limit of slots to be processed per one call.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");  // equivalence classes

    constexpr std::size_t kLimitNumberOfSlotsProcessedInOneCall = 2UL;
    constexpr std::size_t kNumberOfSlotsQueued = 3UL;
    constexpr std::size_t kNumberOfUnflushedSlots = 2UL;

    //  Given SlotDrainer set to limit number of slots processed in one call to:
    SlotDrainer unit(std::move(message_builder_),
                     allocator_,
                     file_descriptor_,
                     std::move(unistd_ptr_),
                     kLimitNumberOfSlotsProcessedInOneCall);

    //  Given 3 slots queued due to 'would block' returns:
    EXPECT_CALL(*raw_message_builder_mock_, GetNextSpan)
        .WillOnce(Return(OptionalSpan{}))  //  first unitialized
        .WillRepeatedly(Return(OptionalSpan{}));

    for (std::size_t i = 0; i < kNumberOfSlotsQueued; i++)
    {
        const auto slot = allocator_->AcquireSlotToWrite();
        EXPECT_TRUE(slot.has_value());
        unit.PushBack(SlotHandle{static_cast<SlotIndex>(slot.value())});
    }

    const auto slot = allocator_->AcquireSlotToWrite();
    unit.PushBack(SlotHandle{static_cast<SlotIndex>(slot.value())});
    unit.Flush();

    //  Expectation is that one slot is left unflushed:
    EXPECT_EQ(allocator_->GetUsedCount(), kNumberOfUnflushedSlots);
}

TEST_F(SlotDrainerFixture, CurrentSlotShallNotReferToFreedQueueElement)
{
    RecordProperty("PartiallyVerifies",
                   "comp_req__log__local_allocation_strategy2, comp_req__log__console_backend");
    RecordProperty("Description",
                   "After a partial flush, PushBack into the freed queue cell must not corrupt "
                   "the slot that is still pending. The correct slot shall be released.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    SlotDrainer unit(
        std::move(message_builder_), allocator_, file_descriptor_, std::move(unistd_ptr_), kLimitSlotsInOneCycle);

    // Acquire two slots: A and B.
    const auto slot_a_raw = allocator_->AcquireSlotToWrite();
    ASSERT_TRUE(slot_a_raw.has_value());
    const SlotHandle slot_a{static_cast<SlotIndex>(slot_a_raw.value())};

    const auto slot_b_raw = allocator_->AcquireSlotToWrite();
    ASSERT_TRUE(slot_b_raw.has_value());
    const SlotHandle slot_b{static_cast<SlotIndex>(slot_b_raw.value())};

    ASSERT_NE(slot_a.GetSlotOfSelectedRecorder(), slot_b.GetSlotOfSelectedRecorder());

    // Step 1: PushBack slot A and Flush. The first FlushIntoFile returns kWouldBlock
    // so slot A stays as current_slot_ (partially processed).
    EXPECT_CALL(*raw_message_builder_mock_, GetNextSpan)
        .WillOnce(Return(OptionalSpan{}))  // initial: no leftover spans
        .WillOnce(Return(score::cpp::span<const std::uint8_t>(data_table_, sizeof(data_table_))))  // span for slot A
        .WillRepeatedly(Return(OptionalSpan{}));  // subsequent calls: no more spans

    EXPECT_CALL(*raw_message_builder_mock_, SetNextMessage(_)).Times(testing::AnyNumber());

    // First write returns partial (would block), second and subsequent writes succeed.
    EXPECT_CALL(*unistd_mock_, write(file_descriptor_, _, _))
        .WillOnce([](int, const void*, size_t) -> score::cpp::expected<ssize_t, score::os::Error> {
            return ssize_t{1};  // partial write — triggers kPartiallyProcessed
        })
        .WillOnce([](int, const void*, size_t) -> score::cpp::expected<ssize_t, score::os::Error> {
            return ssize_t{1};  // still partial — Flush returns, slot A pending
        });

    unit.PushBack(slot_a);
    unit.Flush();  // Slot A partially flushed, stays as current_slot_.

    // Step 2: PushBack slot B into the queue. If the bug is present, this overwrites
    // the queue cell that current_slot_ still references.
    unit.PushBack(slot_b);

    // Step 3: Flush again. The drainer should finish slot A and release it,
    // then process slot B and release it.
    EXPECT_CALL(*unistd_mock_, write(file_descriptor_, _, _))
        .WillRepeatedly([](int, const void*, size_t count) -> score::cpp::expected<ssize_t, score::os::Error> {
            return static_cast<ssize_t>(count);  // all writes succeed now
        });

    unit.Flush();

    // Both slots should be released. If the bug is present, slot A leaks
    // (never released) and slot B is released twice or prematurely.
    EXPECT_EQ(allocator_->GetUsedCount(), 0U)
        << "Both slot A and slot B should be released after two Flush calls.";
}

TEST_F(SlotDrainerFixture, SlotLimitShallNotProcessOneMoreThanConfigured)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__local_allocation_strategy2");
    RecordProperty("Description",
                   "With limit_slots_in_one_cycle = N, at most N slots shall be processed "
                   "per Flush call, not N+1.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    constexpr std::size_t kLimit = 2UL;
    constexpr std::size_t kSlotsQueued = 4UL;

    SlotDrainer unit(
        std::move(message_builder_), allocator_, file_descriptor_, std::move(unistd_ptr_), kLimit);

    EXPECT_CALL(*raw_message_builder_mock_, GetNextSpan)
        .WillOnce(Return(OptionalSpan{}))  // initial: no leftover spans
        .WillRepeatedly(Return(OptionalSpan{}));  // all slots have empty spans (instant flush)

    EXPECT_CALL(*raw_message_builder_mock_, SetNextMessage(_)).Times(testing::AnyNumber());

    for (std::size_t i = 0; i < kSlotsQueued; i++)
    {
        const auto slot = allocator_->AcquireSlotToWrite();
        ASSERT_TRUE(slot.has_value());
        unit.PushBack(SlotHandle{static_cast<SlotIndex>(slot.value())});
    }

    unit.Flush();

    // With limit = 2, exactly 2 slots should be processed and released.
    // The remaining 2 should still be in the queue (acquired but not released).
    // If the off-by-one bug is present, 3 slots are processed instead of 2.
    const auto remaining = allocator_->GetUsedCount();
    EXPECT_EQ(remaining, kSlotsQueued - kLimit)
        << "Expected " << (kSlotsQueued - kLimit) << " slots remaining, but got " << remaining
        << ". The slot limit may be off by one.";
}

}  // namespace
}  // namespace detail
}  // namespace log
}  // namespace mw
}  // namespace score
