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
#include "score/filesystem/filestream/file_buf.h"
#include "score/filesystem/error.h"
#include "score/filesystem/filestream/file_stream.h"
#include "score/os/mocklib/stdiomock.h"
#include "score/os/mocklib/unistdmock.h"

#include <gtest/gtest.h>

using testing::_;
using testing::Return;
using testing::StrEq;

namespace score::filesystem::details
{
class FileBufTest : public ::testing::Test
{
  protected:
    StdioFileBuf filebuf{0, std::ios::in};
};

class AtomicFileBufTest : public ::testing::Test
{
  protected:
    AtomicFileBuf atomic_filebuf{0, std::ios::in, "from_path", "to_path"};
    os::MockGuard<os::UnistdMock> unistd_;
    os::MockGuard<os::StdioMock> stdio_;
};

TEST_F(FileBufTest, TestFailureOnClose)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__file_io");
    RecordProperty(
        "Description",
        "Check that Close on an open file buffer returns kCloseFailed when the underlying close call fails.");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    EXPECT_CALL(filebuf, is_open()).WillOnce(Return(true));
    EXPECT_CALL(filebuf, close()).WillOnce(Return(nullptr));

    auto result = filebuf.Close();
    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kCloseFailed);
}

TEST_F(FileBufTest, TestClosingAlreadyClosedFile)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__file_io");
    RecordProperty("Description",
                   "Check that Close on a file buffer that is not open succeeds without calling the underlying close.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    EXPECT_CALL(filebuf, is_open()).WillOnce(Return(false));
    EXPECT_CALL(filebuf, close()).Times(0);

    auto result = filebuf.Close();
    EXPECT_TRUE(result.has_value());
}

TEST_F(AtomicFileBufTest, TestFailureOnSync)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__atomic_file_update");
    RecordProperty("Description",
                   "Check that Close on an open atomic file buffer returns kFsyncFailed when the buffer sync fails and "
                   "that the temporary file is unlinked.");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    EXPECT_CALL(atomic_filebuf, is_open()).WillRepeatedly(testing::Return(true));
    EXPECT_CALL(atomic_filebuf, sync()).WillOnce(testing::Return(-1));
    EXPECT_CALL(*unistd_, unlink(StrEq("from_path")))
        .WillRepeatedly(Return(score::cpp::expected_blank<score::os::Error>{}));

    auto result = atomic_filebuf.Close();
    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kFsyncFailed);
}

TEST_F(AtomicFileBufTest, TestFailureOnFsync)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__atomic_file_update");
    RecordProperty("Description",
                   "Check that Close on an atomic file buffer returns kFsyncFailed without closing the buffer when "
                   "fsync reports an error.");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    EXPECT_CALL(atomic_filebuf, is_open()).WillRepeatedly(Return(true));
    EXPECT_CALL(atomic_filebuf, sync()).WillOnce(Return(0));
    EXPECT_CALL(*unistd_, fsync(_))
        .WillOnce(Return(score::cpp::make_unexpected(score::os::Error::createUnspecifiedError())));
    EXPECT_CALL(atomic_filebuf, close()).Times(0);
    EXPECT_CALL(*unistd_, unlink(StrEq("from_path")))
        .WillRepeatedly(Return(score::cpp::expected_blank<score::os::Error>{}));

    auto result = atomic_filebuf.Close();
    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kFsyncFailed);
}

TEST_F(AtomicFileBufTest, TestFailureOnClose)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__atomic_file_update");
    RecordProperty("Description",
                   "Check that Close on an atomic file buffer returns kCloseFailed when sync and fsync succeed but "
                   "closing the underlying buffer fails.");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    EXPECT_CALL(atomic_filebuf, is_open()).WillRepeatedly(Return(true));
    EXPECT_CALL(atomic_filebuf, sync()).WillOnce(Return(0));
    EXPECT_CALL(*unistd_, fsync(_)).WillOnce(Return(score::cpp::expected_blank<score::os::Error>{}));
    EXPECT_CALL(atomic_filebuf, close()).WillOnce(Return(nullptr));
    EXPECT_CALL(*unistd_, unlink(StrEq("from_path")))
        .WillRepeatedly(Return(score::cpp::expected_blank<score::os::Error>{}));

    auto result = atomic_filebuf.Close();
    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kCloseFailed);
}
TEST_F(AtomicFileBufTest, TestFailureOnRename)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__atomic_file_update");
    RecordProperty("Description",
                   "Check that Close on an atomic file buffer returns kCouldNotRenameFile when sync, fsync and close "
                   "succeed but renaming the temporary file fails.");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    EXPECT_CALL(atomic_filebuf, is_open()).WillRepeatedly(Return(true));
    EXPECT_CALL(atomic_filebuf, sync()).WillOnce(Return(0));
    EXPECT_CALL(*unistd_, fsync(_)).WillOnce(Return(score::cpp::expected_blank<score::os::Error>{}));
    EXPECT_CALL(atomic_filebuf, close()).WillOnce(Return(&atomic_filebuf));
    EXPECT_CALL(*stdio_, rename(_, _))
        .WillOnce(Return(score::cpp::make_unexpected(score::os::Error::createUnspecifiedError())));
    EXPECT_CALL(*unistd_, unlink(StrEq("from_path")))
        .WillRepeatedly(Return(score::cpp::expected_blank<score::os::Error>{}));

    auto result = atomic_filebuf.Close();
    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kCouldNotRenameFile);
}

TEST_F(FileBufTest, DiscardClosesFile)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__file_io");
    RecordProperty("Description", "Check that discarding a plain file buffer closes it.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    EXPECT_CALL(filebuf, is_open()).WillOnce(Return(true));
    EXPECT_CALL(filebuf, close()).WillOnce(Return(&filebuf));

    EXPECT_TRUE(filebuf.Discard().has_value());
}

TEST_F(AtomicFileBufTest, DiscardRemovesTemporaryFileWithoutRename)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__atomic_file_update");
    RecordProperty("Description",
                   "Check that discarding an atomic update removes the temporary file and does not rename it.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    EXPECT_CALL(atomic_filebuf, is_open()).WillOnce(Return(true)).WillRepeatedly(Return(false));
    EXPECT_CALL(atomic_filebuf, sync()).Times(0);
    EXPECT_CALL(*unistd_, fsync(_)).Times(0);
    EXPECT_CALL(*stdio_, rename(_, _)).Times(0);
    EXPECT_CALL(*unistd_, unlink(StrEq("from_path"))).WillOnce(Return(score::cpp::expected_blank<score::os::Error>{}));
    EXPECT_CALL(atomic_filebuf, close()).WillOnce(Return(&atomic_filebuf));

    EXPECT_TRUE(atomic_filebuf.Discard().has_value());
}

TEST_F(AtomicFileBufTest, DiscardReportsCloseFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__atomic_file_update");
    RecordProperty("Description", "Check that discarding an atomic update reports a failure to close the file.");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "error-guessing");

    EXPECT_CALL(atomic_filebuf, is_open()).WillRepeatedly(Return(true));
    EXPECT_CALL(*stdio_, rename(_, _)).Times(0);
    EXPECT_CALL(*unistd_, unlink(StrEq("from_path")))
        .WillRepeatedly(Return(score::cpp::expected_blank<score::os::Error>{}));
    EXPECT_CALL(atomic_filebuf, close()).WillOnce(Return(nullptr));

    auto result = atomic_filebuf.Discard();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kCloseFailed);
}

TEST_F(AtomicFileBufTest, DiscardOnClosedFileDoesNothing)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__atomic_file_update");
    RecordProperty("Description", "Check that discarding an already closed atomic update has no effect.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");

    EXPECT_CALL(atomic_filebuf, is_open()).WillRepeatedly(Return(false));
    EXPECT_CALL(*unistd_, unlink(_)).Times(0);
    EXPECT_CALL(atomic_filebuf, close()).Times(0);

    EXPECT_TRUE(atomic_filebuf.Discard().has_value());
}

TEST(FileStreamTest, TestNullBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__file_io");
    RecordProperty("Description", "Check that Close on a FileStream constructed with a null buffer succeeds.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    FileStream unit{nullptr};
    EXPECT_TRUE(unit.Close().has_value());
}

class AtomicFileBufTempFileCleanupTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        temp_file_ = "/tmp/atomic_filebuf_test_temp_file";
        {
            std::ofstream file(temp_file_);
            file << "temporary data";
        }
        ASSERT_EQ(::access(temp_file_.c_str(), F_OK), 0) << "Temp file should exist before test";
    }

    void TearDown() override
    {
        // Clean up in case the test fails and the file is still there
        ::unlink(temp_file_.c_str());
    }

    std::string temp_file_;
};

TEST_F(AtomicFileBufTempFileCleanupTest, CloseFailureRemovesTempFileFromDisk)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__atomic_file_update");
    RecordProperty(
        "Description",
        "Check that a failing sync during Close returns kFsyncFailed and removes the temporary file from disk.");
    RecordProperty("TestType", "fault-injection");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    AtomicFileBuf buf{0, std::ios::in, temp_file_, "to_path"};

    EXPECT_CALL(buf, is_open()).WillRepeatedly(Return(true));
    EXPECT_CALL(buf, sync()).WillOnce(Return(-1));

    auto result = buf.Close();
    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ErrorCode::kFsyncFailed);
    EXPECT_NE(::access(temp_file_.c_str(), F_OK), 0) << "Temp file should be removed after close failure";
}

TEST_F(AtomicFileBufTempFileCleanupTest, DestructorRemovesTempFileWhenCloseNeverCalled)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__atomic_file_update");
    RecordProperty(
        "Description",
        "Check that destroying an open atomic file buffer without calling Close removes the temporary file from disk.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    {
        AtomicFileBuf buf{0, std::ios::in, temp_file_, "to_path"};
        EXPECT_CALL(buf, is_open()).WillRepeatedly(Return(true));
        // buf goes out of scope without Close() being called
    }
    EXPECT_NE(::access(temp_file_.c_str(), F_OK), 0) << "Temp file should be removed by destructor";
}

TEST_F(AtomicFileBufTempFileCleanupTest, DestructorDoesNothingAfterSuccessfulClose)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__atomic_file_update");
    RecordProperty("Description",
                   "Check that destroying an atomic file buffer that is no longer open leaves the existing temporary "
                   "file untouched.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    {
        AtomicFileBuf buf{0, std::ios::in, temp_file_, "to_path"};
        EXPECT_CALL(buf, is_open()).WillRepeatedly(Return(false));
        // is_open() returns false, simulating a successfully closed stream
    }
    EXPECT_EQ(::access(temp_file_.c_str(), F_OK), 0) << "Temp file should still exist after no-op destructor";
}

}  // namespace score::filesystem::details
