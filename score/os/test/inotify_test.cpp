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
#include "score/os/inotify.h"
#include "score/os/errno.h"

#include <fcntl.h>
#include <sys/inotify.h>
#include <unistd.h>

#include <gtest/gtest.h>

namespace score
{
namespace os
{
namespace test
{

struct InotifyTest : ::testing::Test
{
    void SetUp() override
    {
        char tmp_dir_template[] = "dirent_test.XXXXXX";
        char* result = ::mkdtemp(tmp_dir_template);
        ASSERT_NE(result, nullptr);
        temp_dir_ = result;

        fd = score::os::Inotify::instance().inotify_init();
        EXPECT_TRUE(fd.has_value());
    };

    void TearDown() override
    {
        if (fd.has_value())
        {
            ::close(fd.value());
        }
        ASSERT_EQ(::rmdir(temp_dir_.c_str()), 0);
    }

    std::string temp_dir_;
    score::cpp::expected<int, score::os::Error> fd;
};

TEST_F(InotifyTest, InotifyInstanceHasCloseOnExecSet)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__inotify_close_on_exec");
    RecordProperty(
        "Description",
        "An inotify instance has close-on-exec set, so it is not inherited by processes created via execve()");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // Given an inotify instance created with inotify_init() in SetUp()
    ASSERT_TRUE(fd.has_value());

    // When reading its descriptor flags
    const int flags{::fcntl(fd.value(), F_GETFD)};

    // Then it has close-on-exec set
    ASSERT_NE(flags, -1);
    EXPECT_NE(flags & FD_CLOEXEC, 0);
}

TEST_F(InotifyTest, InotifyInit1WithNoFlagsCreatesInheritableBlockingInstance)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__inotify_creation_flags");
    RecordProperty("Description", "inotify_init1 without flags leaves close-on-exec and non-blocking unset");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // When creating an instance without flags
    const auto instance{score::os::Inotify::instance().inotify_init1(score::os::Inotify::InitFlag::kNone)};

    // Then neither close-on-exec nor non-blocking is set
    ASSERT_TRUE(instance.has_value());
    const int fd_flags{::fcntl(instance.value(), F_GETFD)};
    const int status_flags{::fcntl(instance.value(), F_GETFL)};
    ::close(instance.value());
    ASSERT_NE(fd_flags, -1);
    ASSERT_NE(status_flags, -1);
    EXPECT_EQ(fd_flags & FD_CLOEXEC, 0);
    EXPECT_EQ(status_flags & O_NONBLOCK, 0);
}

TEST_F(InotifyTest, InotifyInit1WithCloseOnExecAndNonBlockingSetsBothFlags)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__inotify_creation_flags");
    RecordProperty("Description", "inotify_init1 applies the requested close-on-exec and non-blocking flags");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // When creating an instance with close-on-exec and non-blocking
    const auto instance{score::os::Inotify::instance().inotify_init1(score::os::Inotify::InitFlag::kCloseOnExec |
                                                                     score::os::Inotify::InitFlag::kNonBlocking)};

    // Then both flags are set
    ASSERT_TRUE(instance.has_value());
    const int fd_flags{::fcntl(instance.value(), F_GETFD)};
    const int status_flags{::fcntl(instance.value(), F_GETFL)};
    ::close(instance.value());
    ASSERT_NE(fd_flags, -1);
    ASSERT_NE(status_flags, -1);
    EXPECT_NE(fd_flags & FD_CLOEXEC, 0);
    EXPECT_NE(status_flags & O_NONBLOCK, 0);
}

TEST_F(InotifyTest, InotifyInit1WithUnknownFlagReturnsInvalidArgument)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__inotify_unsupported_flags");
    RecordProperty("Description", "inotify_init1 rejects a flag other than kCloseOnExec and kNonBlocking with EINVAL");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // Given a flag value that is not a combination of the supported flags
    constexpr auto kUnknownFlag{static_cast<score::os::Inotify::InitFlag>(4U)};

    // When creating an instance with it
    const auto instance{score::os::Inotify::instance().inotify_init1(kUnknownFlag)};

    // Then no instance is created and the error is EINVAL
    ASSERT_FALSE(instance.has_value());
    EXPECT_EQ(instance.error(), score::os::Error::createFromErrno(EINVAL));
}

TEST_F(InotifyTest, AddWatchSuccessfull)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that adding an inotify watch on an existing directory succeeds and returns a descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto wd = score::os::Inotify::instance().inotify_add_watch(
        fd.value(), temp_dir_.c_str(), score::os::Inotify::EventMask::kAccess);
    ASSERT_TRUE(wd.has_value());
}

TEST_F(InotifyTest, AddWatchFailsIfDirectoryDoesNotExist)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that adding an inotify watch on a nonexistent path fails with ENOENT.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto wd =
        score::os::Inotify::instance().inotify_add_watch(fd.value(), "/blah", score::os::Inotify::EventMask::kInCreate);
    ASSERT_FALSE(wd.has_value());
    EXPECT_EQ(wd.error(), score::os::Error::Code::kNoSuchFileOrDirectory);
}

TEST_F(InotifyTest, AddWatchFailsWithoutInit)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that adding an inotify watch on a non-inotify file descriptor returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto wd = score::os::Inotify::instance().inotify_add_watch(
        0, temp_dir_.c_str(), score::os::Inotify::EventMask::kInCreate);
    ASSERT_FALSE(wd.has_value());
    // Error is not specified and thus OS specific
}

TEST_F(InotifyTest, AddWatchFailsWithEBADF)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that adding an inotify watch with an invalid negative file descriptor returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto wd = score::os::Inotify::instance().inotify_add_watch(
        -1, temp_dir_.c_str(), score::os::Inotify::EventMask::kInCreate);
    ASSERT_FALSE(wd.has_value());
    // Error is not specified and thus OS specific
}

TEST_F(InotifyTest, RemoveWatchSuccessfull)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that removing a previously added inotify watch descriptor succeeds.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto wd = score::os::Inotify::instance().inotify_add_watch(
        fd.value(), temp_dir_.c_str(), score::os::Inotify::EventMask::kInMovedTo);
    ASSERT_TRUE(wd.has_value());
    const auto ret = score::os::Inotify::instance().inotify_rm_watch(fd.value(), wd.value());
    ASSERT_TRUE(ret.has_value());
}

TEST_F(InotifyTest, RemoveWatchFailsWithoutInit)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that removing a watch on a non-inotify file descriptor returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto ret = score::os::Inotify::instance().inotify_rm_watch(1, 1);
    ASSERT_FALSE(ret.has_value());
    // Error is not specified and thus OS specific
}

TEST_F(InotifyTest, RemoveWatchFailsWithEBADF)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that removing a watch with an invalid file descriptor fails with EBADF.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto ret = score::os::Inotify::instance().inotify_rm_watch(-1, 0);
    ASSERT_FALSE(ret.has_value());
    EXPECT_EQ(ret.error(), score::os::Error::Code::kBadFileDescriptor);
}

TEST_F(InotifyTest, RemoveWatchFailsWithInvalidArguments)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that removing a watch with invalid file and watch descriptors returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto ret = score::os::Inotify::instance().inotify_rm_watch(0, 0);
    ASSERT_FALSE(ret.has_value());
    // Error is not specified and thus OS specific
}

}  // namespace test
}  // namespace os
}  // namespace score
