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
#include "score/os/unistd.h"
#include "score/os/utils/signal_impl.h"

#include <score/callback.hpp>
#include <score/memory.hpp>

#include "gtest/gtest.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <limits>
#include <thread>
#include <tuple>

#if defined(__QNX__)
#include <sys/procmgr.h>
#endif

namespace score::os::test
{

namespace
{
constexpr int kInvalidFd = -1;

/// \brief File guard, handles opening specified file in constructor and releasing opened file
class OpenFileGuard
{
  public:
    OpenFileGuard(const std::string& path, const int open_flags, const int access) : path_{path}
    {
        fd_ = ::open(path.c_str(), open_flags, access);

        struct stat buffer{};
        stat_ = stat(path.c_str(), &buffer);  // file exists == 0
    }

    ~OpenFileGuard()
    {
        Release();
    }

    void Release()
    {
        ::close(fd_);
        ::unlink(path_.c_str());
    }

    int Fd() const noexcept
    {
        return fd_;
    }
    int Stat() const noexcept
    {
        return stat_;
    };
    std::string Path() const
    {
        return path_;
    }

  private:
    const std::string path_;
    int stat_;
    int fd_;
};

/// \brief Runs \p test in a child process created by \c fork()
/// \param test Callback, includes test body. Should return bool value: true - if test succeeded, false - test doesn't
///             match expectations
void ForkAndExpectTrue(score::cpp::callback<bool()> test)
{
    constexpr auto kForkFailed = -1;   // in case ::fork() returns failure
    constexpr auto kChildProcess = 0;  // ::fork() succeeds and takeover the control to child process

    const auto pid = ::fork();
    switch (pid)
    {
        case kForkFailed:
            GTEST_FAIL() << "Error when forking process. Could not run test.";
        case kChildProcess:
        {
            ::exit(test());
        }
        default:  // parent process
        {
            int status{};
            ::waitpid(pid, &status, 0);                              // wait for child completion
            ASSERT_TRUE(WIFEXITED(status));                          // check whether child process exit normally
            EXPECT_EQ(WEXITSTATUS(status), static_cast<int>(true));  // check exit code of child process
        }
    }
}

// Checks file descriptor
bool IsValidFd(std::int32_t fd)
{
    return fcntl(fd, F_GETFD) != -1 || errno != EBADF;
}

class UnistdFixture : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        unit_ = score::cpp::pmr::make_unique<score::os::internal::UnistdImpl>(score::cpp::pmr::get_default_resource());
    }

    score::cpp::pmr::unique_ptr<score::os::Unistd> unit_{};
};

TEST_F(UnistdFixture, CloseFileDescriptor)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that close closes an open file descriptor so it is no longer valid.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given some file
    constexpr auto path = "close_test_file";
    const auto fd = ::open(path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);

    struct stat buffer{};
    ASSERT_EQ(stat(path, &buffer), 0);  // file exists
    ASSERT_TRUE(IsValidFd(fd));

    // When closing the file descriptor
    unit_->close(fd);

    // Then the file descriptor gets invalidated
    ASSERT_FALSE(IsValidFd(fd));
}

TEST_F(UnistdFixture, UnlinkRemovesFile)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that unlink removes an existing file from the filesystem.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given some file without a reference count
    constexpr auto path = "unlink_test_file";
    const auto fd = ::open(path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);
    struct stat buffer{};
    ASSERT_EQ(stat(path, &buffer), 0);  // file exists
    close(fd);

    // When calling unlink
    unit_->unlink(path);

    // Then the file gets removed
    ASSERT_EQ(stat(path, &buffer), -1);  // file does not exist
}

TEST_F(UnistdFixture, UnlinkReturnsErrorIfNonExistingPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that unlink on a non-existent path fails with ENOENT.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given some non-existing file
    constexpr auto path = "/tmp/some_non_existing_file";

    const auto val = unit_->unlink(path);
    const auto expected = score::os::Error::createFromErrno(ENOENT);  // score::os::Error::Code::kNoSuchFileOrDirectory

    EXPECT_EQ(val.error(), expected);
}

TEST_F(UnistdFixture, PipeOpensWithoutError)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that pipe creates a pipe descriptor pair and returns a successful result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    int32_t fds[2] = {};
    const auto val = unit_->pipe(&fds[0]);
    if (val.has_value())
    {
        ::close(fds[0]);
        ::close(fds[1]);
    }
    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, PipeCreatesDescriptorsWithCloseOnExec)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that pipe creates both ends with close-on-exec set.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given two descriptors for the pipe ends
    int32_t fds[2] = {-1, -1};

    // When creating a pipe
    ASSERT_TRUE(unit_->pipe(&fds[0]).has_value());

    // Then both ends have close-on-exec set
    const int read_end_flags{::fcntl(fds[0], F_GETFD)};
    const int write_end_flags{::fcntl(fds[1], F_GETFD)};
    ::close(fds[0]);
    ::close(fds[1]);
    ASSERT_NE(read_end_flags, -1);
    ASSERT_NE(write_end_flags, -1);
    EXPECT_NE(read_end_flags & FD_CLOEXEC, 0);
    EXPECT_NE(write_end_flags & FD_CLOEXEC, 0);
}

TEST_F(UnistdFixture, Pipe2WithNoFlagsCreatesInheritableBlockingDescriptors)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that pipe2 without flags creates both ends without close-on-exec and without non-blocking.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given two descriptors for the pipe ends
    int32_t fds[2] = {-1, -1};

    // When creating a pipe without flags
    ASSERT_TRUE(unit_->pipe2(&fds[0], Unistd::PipeFlag::kNone).has_value());

    // Then neither close-on-exec nor non-blocking is set on both ends
    const int read_end_fd_flags{::fcntl(fds[0], F_GETFD)};
    const int write_end_fd_flags{::fcntl(fds[1], F_GETFD)};
    const int read_end_status_flags{::fcntl(fds[0], F_GETFL)};
    const int write_end_status_flags{::fcntl(fds[1], F_GETFL)};
    ::close(fds[0]);
    ::close(fds[1]);
    ASSERT_NE(read_end_fd_flags, -1);
    ASSERT_NE(write_end_fd_flags, -1);
    ASSERT_NE(read_end_status_flags, -1);
    ASSERT_NE(write_end_status_flags, -1);
    EXPECT_EQ(read_end_fd_flags & FD_CLOEXEC, 0);
    EXPECT_EQ(write_end_fd_flags & FD_CLOEXEC, 0);
    EXPECT_EQ(read_end_status_flags & O_NONBLOCK, 0);
    EXPECT_EQ(write_end_status_flags & O_NONBLOCK, 0);
}

TEST_F(UnistdFixture, Pipe2WithCloseOnExecAndNonBlockingSetsBothFlagsOnBothEnds)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that pipe2 with close-on-exec and non-blocking sets both flags on both ends.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given two descriptors for the pipe ends
    int32_t fds[2] = {-1, -1};

    // When creating a pipe with close-on-exec and non-blocking
    ASSERT_TRUE(unit_->pipe2(&fds[0], Unistd::PipeFlag::kCloseOnExec | Unistd::PipeFlag::kNonBlocking).has_value());

    // Then both flags are set on both ends
    const int read_end_fd_flags{::fcntl(fds[0], F_GETFD)};
    const int write_end_fd_flags{::fcntl(fds[1], F_GETFD)};
    const int read_end_status_flags{::fcntl(fds[0], F_GETFL)};
    const int write_end_status_flags{::fcntl(fds[1], F_GETFL)};
    ::close(fds[0]);
    ::close(fds[1]);
    ASSERT_NE(read_end_fd_flags, -1);
    ASSERT_NE(write_end_fd_flags, -1);
    ASSERT_NE(read_end_status_flags, -1);
    ASSERT_NE(write_end_status_flags, -1);
    EXPECT_NE(read_end_fd_flags & FD_CLOEXEC, 0);
    EXPECT_NE(write_end_fd_flags & FD_CLOEXEC, 0);
    EXPECT_NE(read_end_status_flags & O_NONBLOCK, 0);
    EXPECT_NE(write_end_status_flags & O_NONBLOCK, 0);
}

TEST_F(UnistdFixture, Pipe2WithUnknownFlagReturnsInvalidArgument)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that pipe2 with an unsupported flag returns EINVAL and creates no pipe.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    // Given a flag value that is not a combination of the supported flags
    constexpr auto kUnknownFlag{static_cast<Unistd::PipeFlag>(4U)};
    int32_t fds[2] = {-1, -1};

    // When creating a pipe with it
    const auto result{unit_->pipe2(&fds[0], kUnknownFlag)};

    // Then no pipe is created and the error is EINVAL
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::createFromErrno(EINVAL));
    EXPECT_EQ(fds[0], -1);
    EXPECT_EQ(fds[1], -1);
}

TEST_F(UnistdFixture, DupReturnsErrorIfPassInvalidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that dup with an invalid file descriptor returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->dup(kInvalidFd);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, DupReturnsNoErrorIfPassValidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that dup duplicates a valid file descriptor and returns a new higher descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    std::int32_t fds = 1;
    const auto val = unit_->dup(fds);
    EXPECT_TRUE(val.has_value());
    EXPECT_GT(val.value(), fds);
}

TEST_F(UnistdFixture, Dup2ReturnsErrorIfPassInvalidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that dup2 with invalid file descriptors returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->dup2(kInvalidFd, kInvalidFd);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, ReadReturnsErrorIfPassInvalidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that read with an invalid file descriptor returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr size_t buf_size = 32;
    char buf[buf_size] = {};

    const auto val = unit_->read(kInvalidFd, static_cast<void*>(buf), buf_size);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, PReadReturnsErrorIfPassInvalidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that pread with an invalid file descriptor returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr size_t buf_size = 32;
    char buf[buf_size] = {};

    const auto val = unit_->pread(kInvalidFd, static_cast<void*>(buf), buf_size, 0);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, PReadReturnsNonErrorIfPassValidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that pread on a valid file descriptor returns a successful result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr size_t buf_size = 32;
    char buf[buf_size] = {};
    constexpr auto path = "pread_test_file";

    const OpenFileGuard file_guard{path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR};
    ASSERT_EQ(file_guard.Stat(), 0);  // file exists

    const auto val = unit_->pread(file_guard.Fd(), static_cast<void*>(buf), buf_size, 0);

    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, WriteReturnsErrorIfPassInvalidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that write with an invalid file descriptor returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr size_t buf_size = 32;
    char buf[buf_size] = {};

    const auto val = unit_->write(kInvalidFd, static_cast<void*>(buf), buf_size);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, PWriteReturnsNonErrorIfPassPassValidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that pwrite on a valid file descriptor returns a successful result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr size_t buf_size = 32;
    char buf[buf_size] = {};
    constexpr auto path = "pwrite_test_file";

    const OpenFileGuard file_guard{path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR};
    ASSERT_EQ(file_guard.Stat(), 0);  // file exists

    const auto val = unit_->pwrite(file_guard.Fd(), static_cast<void*>(buf), buf_size, 0);

    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, PWriteReturnsErrorIfPassInvalidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that pwrite with an invalid file descriptor returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr size_t buf_size = 32;
    char buf[buf_size] = {};
    const auto val = unit_->pwrite(kInvalidFd, static_cast<void*>(buf), buf_size, 0);

    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, LSeekReturnsErrorIfPassInvalidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that lseek with an invalid file descriptor returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->lseek(kInvalidFd, 0, 0);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, LSeekReturnsNonErrorIfPassValidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that lseek on a valid file descriptor returns a successful result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto path = "lseek_test_file";

    const OpenFileGuard file_guard{path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR};
    ASSERT_EQ(file_guard.Stat(), 0);  // file exists

    const auto val = unit_->lseek(file_guard.Fd(), 0, 0);

    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, FTruncateReturnsErrorIfPassInvalidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that ftruncate with an invalid file descriptor returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->ftruncate(-1, 0);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, FTruncateNonErrorIfPassValidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that ftruncate on a valid file descriptor returns a successful result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto path = "ftruncate_test_file";
    const OpenFileGuard file_guard{path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR};
    ASSERT_EQ(file_guard.Stat(), 0);  // file exists

    const auto val = unit_->ftruncate(file_guard.Fd(), 0);

    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, GetUiIdMatchSystemGetuid)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that getuid returns the same real user ID as POSIX getuid.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    EXPECT_EQ(unit_->getuid(), ::getuid());
}

TEST_F(UnistdFixture, GetGidMatchSystemGetGid)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that getgid returns the same real group ID as POSIX getgid.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    EXPECT_EQ(unit_->getgid(), ::getgid());
}

TEST_F(UnistdFixture, GetPidMatchSystemGetPid)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that getpid returns the same process ID as POSIX getpid.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    EXPECT_EQ(unit_->getpid(), ::getpid());
}

TEST_F(UnistdFixture, GetPpidMatchSystemGetPpid)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that getppid returns the same parent process ID as POSIX getppid.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    EXPECT_EQ(unit_->getppid(), ::getppid());
}

TEST_F(UnistdFixture, SetuidNotChangesUidIfPassInvalidId)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that setuid with an unauthorized user ID returns an error and leaves the UID unchanged.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ForkAndExpectTrue([this]() noexcept {
#if defined(__QNX__)
        ::setuid(1);
#endif
        uid_t expected_uid{::getuid()};
        const auto val = unit_->setuid(0);
        return !val.has_value() && (::getuid() == expected_uid);
    });
}

TEST_F(UnistdFixture, SetGidNotChangesGidIfPassInvalidId)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that setgid with an unauthorized group ID returns an error and leaves the GID unchanged.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ForkAndExpectTrue([this]() noexcept {
        const gid_t expected_gid{::getgid()};
#if defined(__QNX__)
        const auto remove_setgid_capability = PROCMGR_AID_SETGID | PROCMGR_AOP_DENY | PROCMGR_ADN_ROOT;
        const auto cap_result = procmgr_ability(0, remove_setgid_capability, PROCMGR_AID_EOL);
        EXPECT_EQ(cap_result, 0);
#endif
        const auto val = unit_->setgid(expected_gid + 1);
        return !val.has_value() && (::getgid() == expected_gid);
    });
}

TEST_F(UnistdFixture, ReadLinkReturnsErrorIfPassEmptyPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that readlink with an empty path returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    char buf[4096] = {};
    const auto val = unit_->readlink("", &buf[0], sizeof(buf));

    EXPECT_FALSE(val.has_value());
}

// Test case for the readlink function
TEST_F(UnistdFixture, ReadLinkReturnsNoErrorIfPassValidPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that readlink resolves a valid symbolic link and writes its target path into the buffer.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const char* target = "/etc/passwd";
    const char* symlinkPath = "test_symlink";

    // Create a symbolic link
    int result = symlink(target, symlinkPath);
    ASSERT_EQ(result, 0) << "Failed to create symlink: " << strerror(errno);

    // Read the symbolic link
    char buffer[4096];
    const auto val = unit_->readlink(symlinkPath, buffer, sizeof(buffer) - 1);
    EXPECT_TRUE(val.has_value());

    // Null-terminate the string
    buffer[val.value()] = '\0';

    // Verify the target of the symbolic link
    EXPECT_STREQ(buffer, target);

    // Clean up
    unlink(symlinkPath);
}

TEST_F(UnistdFixture, FSyncReturnsErrorIfPassInvalidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that fsync with an invalid file descriptor returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->fsync(-1);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, FSyncReturnsNonErrorIfPassValidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that fsync on a valid file descriptor returns a successful result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto path = "fsync_test_file";
    const OpenFileGuard file_guard{path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR};
    ASSERT_EQ(file_guard.Stat(), 0);  // file exists

    const auto val = unit_->fsync(file_guard.Fd());

    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, FDataSyncReturnsNonErrorIfPassInvalidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that fdatasync with an invalid file descriptor returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->fdatasync(-1);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, FDataSyncReturnsNonErrorIfPassValidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that fdatasync on a valid file descriptor returns a successful result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto path = "fdata_sync_test_file";
    const OpenFileGuard file_guard{path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR};
    ASSERT_EQ(file_guard.Stat(), 0);  // file exists

    const auto val = unit_->fdatasync(file_guard.Fd());

    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, NanosleepReturnsNonErrorIfPassValidSleepParam)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that nanosleep with a valid timespec duration returns a successful result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    timespec req{0, 10};
    const auto val = unit_->nanosleep(&req, nullptr);

    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, NanosleepReturnsErrorIfPassInvalidSleepParam)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that nanosleep with a negative nanosecond value returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    timespec req{0, -10};
    const auto val = unit_->nanosleep(&req, nullptr);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, SysconfReturnsErrorIfPassInvalidParam)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that sysconf with an invalid configuration name returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->sysconf(kInvalidFd);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, SysconfReturnsNonErrorIfPassValidParam)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that sysconf with _SC_ARG_MAX returns a successful result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->sysconf(_SC_ARG_MAX);
    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, LinkReturnsErrorIfPassEmptyPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that link with empty source and target paths returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const auto val = unit_->link("", "");
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, LinkReturnsNonErrorIfPassValidPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that link creates a hard link for an existing file and succeeds.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto path = "link_test_file";
    constexpr auto path_link = "link_test_file_link";
    const OpenFileGuard file_guard{path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR};
    ASSERT_EQ(file_guard.Stat(), 0);  // file exists

    const auto val = unit_->link(path, path_link);
    ASSERT_TRUE(val.has_value());
    ::unlink(path_link);
}

TEST_F(UnistdFixture, SymlinkReturnsErrorIfPassEmptyPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that symlink with empty target and link paths returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const auto val = unit_->symlink("", "");
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, SymlinkReturnsNonErrorIfPassValidPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that symlink creates a symbolic link to an existing file and succeeds.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto path_link = "symlink_test_file_link";
    // create file
    const OpenFileGuard file_guard{"symlink_test_file", O_RDWR | O_CREAT, S_IRUSR | S_IWUSR};
    ASSERT_EQ(file_guard.Stat(), 0);

    const auto val = unit_->symlink(file_guard.Path().c_str(), path_link);
    ASSERT_TRUE(val.has_value());
    ::unlink(path_link);
}

TEST_F(UnistdFixture, ChdirReturnsErrorIfPassEmptyPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that chdir with an empty path returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const auto val = unit_->chdir("");
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, ChdirReturnsNonErrorIfPassValidPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that chdir with the current directory path succeeds.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->chdir(".");
    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, ChownReturnsErrorIfPassInvalidParams)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that chown with an empty path returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const auto val = unit_->chown("", 0, 0);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, ChownReturnsNonErrorIfPassValidParams)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that chown on an existing file with the current process UID and GID succeeds.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const OpenFileGuard file_guard{"chown_test_file", O_RDWR | O_CREAT, S_IRUSR | S_IWUSR};
    ASSERT_EQ(file_guard.Stat(), 0);

    const auto uid = ::getuid();
    const auto gid = ::getgid();

    const auto val = unit_->chown(file_guard.Path().c_str(), uid, gid);
    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, GetcwdReturnsErrorIfPassNullBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that getcwd with a zero buffer size returns an error result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    char buffer{};
    const auto val = unit_->getcwd(&buffer, 0);
    EXPECT_FALSE(val.has_value());
}

TEST_F(UnistdFixture, GetcwdReturnsNonErrorIfPassAllocatedBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that getcwd with an adequately sized buffer returns a successful result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    char buf[4096] = {};
    const auto val = unit_->getcwd(buf, sizeof(buf));
    EXPECT_TRUE(val.has_value());
}

TEST_F(UnistdFixture, AccessMatchesReadWriteAccessForExistingFile)
{
    RecordProperty("PartiallyVerifies",
                   "comp_req__osal__asil_b_operation_delegation, comp_req__osal__asil_b_error_reporting");
    RecordProperty(
        "Description",
        "Check that access succeeds for granted existence/read/write modes on a 0600 file and fails for execute mode.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given some file
    constexpr auto path = "access_test_file";
    const OpenFileGuard file_guard{path, O_RDWR | O_CREAT, 0600};
    ASSERT_EQ(file_guard.Stat(), 0);  // file exists

    ASSERT_TRUE(IsValidFd(file_guard.Fd()));

    // access with F_OK should succeed
    EXPECT_TRUE(unit_->access(path, score::os::Unistd::AccessMode::kExists).has_value());
    // access with R_OK should succeed
    EXPECT_TRUE(unit_->access(path, score::os::Unistd::AccessMode::kRead).has_value());
    // access with W_OK should succeed
    EXPECT_TRUE(unit_->access(path, score::os::Unistd::AccessMode::kWrite).has_value());
    // access with R_OK and W_OK should succeed
    EXPECT_TRUE(
        unit_->access(path, score::os::Unistd::AccessMode::kRead | score::os::Unistd::AccessMode::kWrite).has_value());
    // access with X_OK should fail
    EXPECT_FALSE(unit_->access(path, score::os::Unistd::AccessMode::kExec).has_value());
}

TEST_F(UnistdFixture, AccessReturnsErrorIfPassNonExistingFile)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that access fails for existence, read, write, and execute modes on a non-existent file.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given some non existing file
    constexpr auto path = "non_existing_file";

    struct stat buffer{};
    ASSERT_NE(stat(path, &buffer), 0);  // file does not exist

    // access with F_OK should fail
    EXPECT_FALSE(unit_->access(path, score::os::Unistd::AccessMode::kExists).has_value());
    // access with R_OK should fail
    EXPECT_FALSE(unit_->access(path, score::os::Unistd::AccessMode::kRead).has_value());
    // access with W_OK should fail
    EXPECT_FALSE(unit_->access(path, score::os::Unistd::AccessMode::kWrite).has_value());
    // access with X_OK should fail
    EXPECT_FALSE(unit_->access(path, score::os::Unistd::AccessMode::kExec).has_value());
}

TEST_F(UnistdFixture, AccessReturnsNonErrorForExistingFileWithReadWriteAccess)
{
    RecordProperty("PartiallyVerifies",
                   "comp_req__osal__asil_b_operation_delegation, comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that access succeeds for kExists, kRead, kWrite, and kRead|kWrite on a 0600 file and fails "
                   "for kExec.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given some file
    constexpr auto path = "unistd_access_file";
    const OpenFileGuard file_guard{path, O_RDWR | O_CREAT, 0600};

    ASSERT_EQ(file_guard.Stat(), 0);  // file exists
    ASSERT_TRUE(IsValidFd(file_guard.Fd()));

    // access with kExists should succeed
    EXPECT_TRUE(unit_->access(path, score::os::Unistd::AccessMode::kExists).has_value());
    // access with kRead should succeed
    EXPECT_TRUE(unit_->access(path, score::os::Unistd::AccessMode::kRead).has_value());
    // access with kWrite should succeed
    EXPECT_TRUE(unit_->access(path, score::os::Unistd::AccessMode::kWrite).has_value());
    // access with kRead|kWrite should succeed
    EXPECT_TRUE(
        unit_->access(path, score::os::Unistd::AccessMode::kRead | score::os::Unistd::AccessMode::kWrite).has_value());
    // access with kExec should fail
    EXPECT_FALSE(unit_->access(path, score::os::Unistd::AccessMode::kExec).has_value());
}

TEST_F(UnistdFixture, UnistdAccessReturnsErrorIfPassNonExistingFile)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that access fails for kExists, kRead, kWrite, and kExec on a non-existent file.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given some non existing file
    constexpr auto path = "non_existent_file";

    struct stat buffer{};
    ASSERT_NE(stat(path, &buffer), 0);  // file does not exist

    // access with kExists should fail
    EXPECT_FALSE(unit_->access(path, score::os::Unistd::AccessMode::kExists).has_value());
    // access with kRead should fail
    EXPECT_FALSE(unit_->access(path, score::os::Unistd::AccessMode::kRead).has_value());
    // access with kWrite should fail
    EXPECT_FALSE(unit_->access(path, score::os::Unistd::AccessMode::kWrite).has_value());
    // access with kExec should fail
    EXPECT_FALSE(unit_->access(path, score::os::Unistd::AccessMode::kExec).has_value());
}

TEST_F(UnistdFixture, UnistdGettidReturnsPositiveTid)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that gettid returns a positive thread identifier for the calling thread.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    EXPECT_GT(unit_->gettid(), 0);
}

TEST_F(UnistdFixture, UnistdAlarmSetsAndReportsPendingAlarm)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that alarm schedules a timeout and cancelling it with 0 returns the remaining seconds.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const std::uint32_t seconds = 10;
    EXPECT_EQ(unit_->alarm(seconds), 0);
    const auto result = unit_->alarm(0);
    // The value returned may be rounded down to the nearest second
    EXPECT_TRUE((result == seconds - 1) || (result == seconds));
}

TEST_F(UnistdFixture, UnistdAlarmTriggersInExpectedTime)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that alarm delivers SIGALRM after the requested one-second interval.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const std::uint32_t seconds = 1;
    static bool triggered = false;

    score::os::SignalImpl sig{};
    struct sigaction sig_handler;
    struct sigaction old_sigaction;
    sig_handler.sa_handler = [](int) {
        triggered = true;
    };
    // Need to fully initialize otherwise memchecker complains
    sig_handler.sa_flags = 0;
    sigset_t sig_set{};
    sig_handler.sa_mask = sig_set;
    old_sigaction.sa_mask = sig_set;
    old_sigaction.sa_flags = 0;
    old_sigaction.sa_handler = SIG_DFL;

    auto val = sig.SigAction(SIGALRM, sig_handler, old_sigaction);
    EXPECT_TRUE(val.has_value());

    EXPECT_EQ(unit_->alarm(seconds), 0);
    std::this_thread::sleep_for(std::chrono::seconds{seconds} + std::chrono::milliseconds{100});
    EXPECT_TRUE(triggered);

    triggered = false;
}

TEST(Unistd, DefaultShallReturnImplInstance)
{
    const auto default_instance = score::os::Unistd::Default();
    ASSERT_TRUE(default_instance != nullptr);
    EXPECT_NO_THROW(std::ignore = dynamic_cast<score::os::internal::UnistdImpl*>(default_instance.get()));
}

TEST_F(UnistdFixture, CloseReturnsErrIfPassInvalidParam)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that close with an invalid file descriptor fails with kBadFileDescriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto val = unit_->close(kInvalidFd);
    EXPECT_FALSE(val.has_value());
    EXPECT_EQ(val.error(), score::os::Error::Code::kBadFileDescriptor);
}

TEST_F(UnistdFixture, Dup2ReturnsNoErrorIfPassValidParam)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that dup2 duplicates one valid pipe descriptor onto another and returns it.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    std::int32_t fds[2] = {1, 2};
    const auto val_1 = unit_->pipe(&fds[0]);
    const auto val_2 = unit_->dup2(fds[0], fds[1]);
    if (val_1.has_value())
    {
        ::close(fds[0]);
        ::close(fds[1]);
    }
    EXPECT_TRUE(val_2.has_value());
    EXPECT_EQ(val_2.value(), fds[1]);
}

TEST_F(UnistdFixture, ReadReturnsNoErrorIfPassValidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that read reads written bytes from a valid file descriptor and returns the byte count.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // first write something to the file

    constexpr auto path = "read_test_file";
    const auto fd_write = ::open(path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);

    struct stat write_buffer{};
    ASSERT_EQ(stat(path, &write_buffer), 0);  // file exists

    constexpr size_t buf_size = 32;
    char buf[buf_size] = {};
    strcpy(buf, "writing to file");

    const auto write_val = ::write(fd_write, buf, buf_size);
    EXPECT_EQ(write_val, buf_size);
    ::close(fd_write);

    // Now open the same file to read the content written earlier
    const auto fd_read = ::open(path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);
    struct stat read_buffer{};
    ASSERT_EQ(stat(path, &read_buffer), 0);  // file exists

    char read_value[buf_size] = {};
    const auto val = unit_->read(fd_read, read_value, buf_size);

    ::close(fd_read);
    ::unlink(path);
    EXPECT_TRUE(val.has_value());
    EXPECT_EQ(val.value(), buf_size);
    EXPECT_EQ(strcmp(read_value, buf), 0);
}

TEST_F(UnistdFixture, WriteReturnNoErrorIfPassValidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that write writes bytes to a valid file descriptor and returns the written byte count.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto path = "write_test_file";
    const auto fd_write = ::open(path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);

    struct stat write_buffer{};
    ASSERT_EQ(stat(path, &write_buffer), 0);

    constexpr size_t buf_size = 32;
    char write_val[buf_size] = {};
    strcpy(write_val, "writing to file");

    const auto val = unit_->write(fd_write, write_val, buf_size);
    EXPECT_TRUE(val.has_value());
    EXPECT_EQ(val.value(), buf_size);

    ::close(fd_write);

    const auto fd_read = ::open(path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);

    char read_value[buf_size] = {};
    ::read(fd_read, read_value, buf_size);
    ::close(fd_read);
    ::unlink(path);
    EXPECT_EQ(strcmp(read_value, write_val), 0);
}

TEST_F(UnistdFixture, SetuidReturnsErrorIfPassInvalidUid)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that setuid with an invalid UID fails with kInvalidArgument and leaves the UID unchanged.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const uid_t uid_before_set = unit_->getuid();
    const uid_t invalid_id = static_cast<uid_t>(-1);
    const auto val = unit_->setuid(invalid_id);
    EXPECT_FALSE(val.has_value());
    EXPECT_EQ(val.error(), score::os::Error::Code::kInvalidArgument);
    const uid_t uid_after_set = unit_->getuid();
    EXPECT_EQ(uid_after_set, uid_before_set);
}

TEST_F(UnistdFixture, SetuidReturnsNoErrorIfPassValidID)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that setuid with a valid UID succeeds and updates the process user ID.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

#if defined __QNX__
    ForkAndExpectTrue([this]() noexcept {
        ::setuid(0);
        uid_t uid_before_set = ::getuid();
        uid_t expected_uid{10};
        const auto val = unit_->setuid(expected_uid);
        uid_t uid_after_set = ::getuid();
        return val.has_value() && (uid_after_set == expected_uid) && (uid_before_set != uid_after_set);
    });
#endif
}

TEST_F(UnistdFixture, WriteReturnNoErrorAndSyncIfPassValidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that write and sync succeed on a valid file descriptor and persist the written data.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto path = "write_test_file";
    const auto fd_write = ::open(path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);

    struct stat write_buffer{};
    ASSERT_EQ(stat(path, &write_buffer), 0);

    constexpr size_t buf_size = 32;
    char write_val[buf_size] = {};
    strcpy(write_val, "writing to file");

    const auto val = unit_->write(fd_write, write_val, buf_size);
    EXPECT_TRUE(val.has_value());
    EXPECT_EQ(val.value(), buf_size);
    auto result = unit_->sync();
    EXPECT_EQ(result, score::cpp::expected_blank<score::os::Error>{});
    ::close(fd_write);

    const auto fd_read = ::open(path, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);

    char read_value[buf_size] = {};
    ::read(fd_read, read_value, buf_size);
    ::close(fd_read);
    ::unlink(path);
    EXPECT_EQ(strcmp(read_value, write_val), 0);
}

TEST(Unistd, PMRDefaultShallReturnImplInstance)
{
    score::cpp::pmr::memory_resource* memory_resource = score::cpp::pmr::get_default_resource();
    const auto default_instance = score::os::Unistd::Default(memory_resource);
    ASSERT_TRUE(default_instance != nullptr);
    EXPECT_NO_THROW(std::ignore = dynamic_cast<score::os::internal::UnistdImpl*>(default_instance.get()));
}

TEST_F(UnistdFixture, GetpwnamReturnsNoErrorIfPassValidUser)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that getpwnam_r looks up the root user and populates the passwd entry with UID 0.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto kUserName = "root";
    constexpr std::uint32_t kMaxBufferSize = 16384U;
    passwd pwd;
    passwd* result = nullptr;
    std::vector<char> buffer(kMaxBufferSize);
    constexpr auto kUserUid = 0;

    const auto val = unit_->getpwnam_r(kUserName, &pwd, buffer.data(), buffer.size(), &result);
    EXPECT_TRUE(val.has_value());
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result->pw_uid, kUserUid);
}

TEST_F(UnistdFixture, GetpwnamReturnsErrorIfBufferIsToSmall)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that getpwnam_r with a 1-byte buffer fails and leaves the result pointer null.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    constexpr auto kUserName = "root";
    constexpr std::uint32_t kMaxBufferSize = 1U;
    passwd pwd;
    passwd* result = nullptr;
    std::vector<char> buffer(kMaxBufferSize);

    const auto val = unit_->getpwnam_r(kUserName, &pwd, buffer.data(), buffer.size(), &result);
    EXPECT_FALSE(val.has_value());
    EXPECT_EQ(result, nullptr);
}

TEST_F(UnistdFixture, GetpwnamReturnsErrorIfPassInvalidUser)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that getpwnam_r for a non-existent user succeeds with a null result pointer.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto kUserName = "not_existing_user";
    constexpr std::uint32_t kMaxBufferSize = 16384U;
    passwd pwd;
    passwd* result = nullptr;
    std::vector<char> buffer(kMaxBufferSize);

    const auto val = unit_->getpwnam_r(kUserName, &pwd, buffer.data(), buffer.size(), &result);
    EXPECT_TRUE(val.has_value());
    EXPECT_EQ(result, nullptr);
}

TEST_F(UnistdFixture, ForkReturnsZeroToChildAndChildPidToParent)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that fork creates a child that sees the value 0 and a parent that gets the pid of the "
                   "child.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr int kChildExitCode{42};

    // When forking
    const auto result = unit_->fork();
    ASSERT_TRUE(result.has_value());

    // Then the child gets 0 and leaves without running any test code
    if (result.value() == 0)
    {
        ::_exit(kChildExitCode);
    }

    // And the parent gets the pid of that child
    EXPECT_GT(result.value(), 0);
    int status{};
    ASSERT_EQ(::waitpid(result.value(), &status, 0), result.value());
    ASSERT_TRUE(WIFEXITED(status));
    EXPECT_EQ(WEXITSTATUS(status), kChildExitCode);
}

TEST_F(UnistdFixture, ExecveReturnsErrorIfPassNonExistingPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that execve returns ENOENT and keeps the process running for a missing file.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    char program_name[] = "executable";
    std::array<char*, 2> argv{program_name, nullptr};  // QNX rejects an empty argv with EINVAL
    std::array<char*, 1> envp{nullptr};

    const auto result = unit_->execve("/non/existing/executable", argv.data(), envp.data());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::createFromErrno(ENOENT));
}

#if defined(__linux__)
TEST_F(UnistdFixture, ExecveReplacesProcessImageOfForkedChild)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that a forked child that calls execve runs the new program, observed by its exit code.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr int kProgramExitCode{7};
    char shell[] = "/bin/sh";
    char option[] = "-c";
    char command[] = "exit 7";
    std::array<char*, 4> argv{shell, option, command, nullptr};
    std::array<char*, 1> envp{nullptr};

    const auto fork_result = unit_->fork();
    ASSERT_TRUE(fork_result.has_value());
    if (fork_result.value() == 0)
    {
        std::ignore = unit_->execve(shell, argv.data(), envp.data());
        ::_exit(127);  // only reached if execve failed
    }

    int status{};
    ASSERT_EQ(::waitpid(fork_result.value(), &status, 0), fork_result.value());
    ASSERT_TRUE(WIFEXITED(status));
    EXPECT_EQ(WEXITSTATUS(status), kProgramExitCode);
}
#endif

TEST_F(UnistdFixture, SetpgidReturnsErrorIfPassNegativeGroupId)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that setpgid with a negative process group id returns EINVAL.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const auto result = unit_->setpgid(0, -1);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::createFromErrno(EINVAL));
}

TEST_F(UnistdFixture, SetpgidMakesCallingProcessLeaderOfNewGroup)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that setpgid(0, 0) in a forked child makes the child the leader of a new process group.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ForkAndExpectTrue([this]() noexcept {
        const auto result = unit_->setpgid(0, 0);
        return result.has_value() && (::getpgrp() == ::getpid());
    });
}

TEST_F(UnistdFixture, SetgroupsReturnsErrorIfPassTooLargeSize)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that setgroups with a size that does not fit the OS interface returns EINVAL.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const auto result = unit_->setgroups(std::numeric_limits<std::size_t>::max(), nullptr);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::createFromErrno(EINVAL));

    // A size above 32 bits would be truncated by the OS interface and could silently clear the groups
    if constexpr (sizeof(std::size_t) > sizeof(std::uint32_t))
    {
        constexpr std::size_t kSizeOverflowingInt{static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max()) +
                                                  1U};
        const auto truncated_result = unit_->setgroups(kSizeOverflowingInt, nullptr);

        ASSERT_FALSE(truncated_result.has_value());
        EXPECT_EQ(truncated_result.error(), Error::createFromErrno(EINVAL));
    }
}

TEST_F(UnistdFixture, SetgroupsReturnsErrorIfCallerIsNotPrivileged)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that setgroups without the privilege to change group ids returns EPERM.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    ForkAndExpectTrue([this]() noexcept {
#if defined(__QNX__)
        const auto remove_setgid_capability = PROCMGR_AID_SETGID | PROCMGR_AOP_DENY | PROCMGR_ADN_ROOT;
        const auto cap_result = procmgr_ability(0, remove_setgid_capability, PROCMGR_AID_EOL);
        if (cap_result != 0)
        {
            return false;  // without the removed ability the EPERM below would not prove anything
        }
#else
        if (::geteuid() == 0)
        {
            std::ignore = ::setuid(1);  // drops the privileges of root
        }
#endif
        // A group list that differs from the current one, since QNX only checks the ability if the groups change
        const int current_group_count = ::getgroups(0, nullptr);
        if (current_group_count < 0)
        {
            return false;
        }
        const std::array<gid_t, 1> groups{::getgid() + 1};
        const std::size_t size = (current_group_count > 0) ? 0U : groups.size();
        const auto result = unit_->setgroups(size, groups.data());
        return !result.has_value() && (result.error() == Error::createFromErrno(EPERM));
    });
}

TEST_F(UnistdFixture, SetgroupsSetsAndClearsSupplementaryGroups)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that setgroups applies the given group list and that a size of 0 removes all groups.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    if (::geteuid() != 0)
    {
        GTEST_SKIP() << "Changing the supplementary groups requires a privileged process.";
    }

    // The child changes only its own groups, so the process of the test keeps its groups
    ForkAndExpectTrue([this]() noexcept {
        const std::array<gid_t, 2> groups{1001, 1002};
        if (!unit_->setgroups(groups.size(), groups.data()).has_value())
        {
            return false;
        }
        std::array<gid_t, 8> current_groups{};
        const int count = ::getgroups(static_cast<int>(current_groups.size()), current_groups.data());
        if (count != static_cast<int>(groups.size()))
        {
            return false;
        }
        const auto end = current_groups.begin() + count;
        if ((std::find(current_groups.begin(), end, groups[0]) == end) ||
            (std::find(current_groups.begin(), end, groups[1]) == end))
        {
            return false;
        }

        if (!unit_->setgroups(0U, nullptr).has_value())
        {
            return false;
        }
        return ::getgroups(0, nullptr) == 0;
    });
}

}  // namespace
}  // namespace score::os::test
