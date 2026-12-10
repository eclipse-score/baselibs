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
#include "score/mw/log/detail/text_recorder/text_recorder.h"

#include "score/mw/log/detail/backend_mock.h"
#include "score/mw/log/log_stream_factory.h"
#include "score/mw/log/runtime.h"

#include "gtest/gtest.h"

#include <chrono>

namespace score
{
namespace mw
{
namespace log
{
namespace
{

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

class LogEntryTimestampTest : public ::testing::Test
{
  public:
    void SetUp() override
    {
        config_.SetDefaultConsoleLogLevel(LogLevel::kError);
        ON_CALL(*backend_, ReserveSlot()).WillByDefault(Return(slot_));
        ON_CALL(*backend_, GetLogRecord(slot_)).WillByDefault(ReturnRef(log_record_));
        recorder_ = std::make_unique<detail::TextRecorder>(config_, std::move(backend_), true);
        detail::Runtime::SetRecorder(recorder_.get());
    }

    void TearDown() override
    {
        detail::Runtime::SetRecorder(nullptr);
    }

  protected:
    std::unique_ptr<NiceMock<detail::BackendMock>> backend_ = std::make_unique<NiceMock<detail::BackendMock>>();
    detail::Configuration config_{};
    std::unique_ptr<detail::TextRecorder> recorder_;
    SlotHandle slot_{};
    detail::LogRecord log_record_{};
};

TEST_F(LogEntryTimestampTest, LogStreamShallAttachNonZeroSteadyTimestamp)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__timestamp_local");
    RecordProperty("ASIL", "QM");
    RecordProperty("Description",
                   "Verifies that creating a LogStream attaches a non-zero steady timestamp to the log entry.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    {
        detail::LogStreamFactory::GetStream(LogLevel::kError, "CTX") << "test message";
    }

    const auto& log_entry = log_record_.GetLogEntry();
    EXPECT_NE(log_entry.timestamp_steady_nsec, 0U)
        << "LogEntry shall have a non-zero steady timestamp after logging via LogStream.";
}

TEST_F(LogEntryTimestampTest, LogStreamShallAttachNonZeroSystemTimestamp)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__timestamp_local");
    RecordProperty("ASIL", "QM");
    RecordProperty("Description",
                   "Verifies that creating a LogStream attaches a non-zero system timestamp to the log entry.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    {
        detail::LogStreamFactory::GetStream(LogLevel::kError, "CTX") << "test message";
    }

    const auto& log_entry = log_record_.GetLogEntry();
    EXPECT_NE(log_entry.timestamp_system_nsec, 0U)
        << "LogEntry shall have a non-zero system timestamp after logging via LogStream.";
}

TEST_F(LogEntryTimestampTest, LogStreamTimestampShallReflectCreationTime)
{
    RecordProperty("PartiallyVerifies", "comp_req__log__timestamp_local");
    RecordProperty("ASIL", "QM");
    RecordProperty("Description",
                   "Verifies that the timestamp attached via LogStream is captured at creation time, not later.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    const auto before = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch())
            .count());

    {
        detail::LogStreamFactory::GetStream(LogLevel::kError, "CTX") << "test message";
    }

    const auto after = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch())
            .count());

    const auto& log_entry = log_record_.GetLogEntry();
    EXPECT_GE(log_entry.timestamp_steady_nsec, before)
        << "Steady timestamp shall not precede the time before LogStream creation.";
    EXPECT_LE(log_entry.timestamp_steady_nsec, after)
        << "Steady timestamp shall not exceed the time after LogStream destruction.";
}

}  // namespace
}  // namespace log
}  // namespace mw
}  // namespace score
