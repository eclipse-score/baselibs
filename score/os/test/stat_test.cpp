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

#include "score/os/stat_impl.h"

#include "gtest/gtest.h"
#include <fcntl.h>

namespace score
{
namespace os
{
namespace test
{

TEST(StatImpl, StatRegularFile)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that stat with resolve_symlinks enabled succeeds on a regular file and reports S_ISREG.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto filename{"stat_file"};
    const auto fd = ::open(filename, O_CREAT | O_RDWR, 0644);
    EXPECT_NE(fd, -1);
    struct StatBuffer buf;
    bool resolve_symlinks = true;

    const auto result = score::os::Stat::instance().stat(filename, buf, resolve_symlinks);

    EXPECT_TRUE(result.has_value());
    EXPECT_TRUE(S_ISREG(buf.st_mode));
    ::close(fd);
}

TEST(StatImpl, StatSymbolicLink)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty(
        "Description",
        "Check that stat with resolve_symlinks disabled succeeds on a regular file and reports it is not a symlink.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto filename{"stat_file"};
    const auto fd = ::open(filename, O_CREAT | O_RDWR, 0644);
    EXPECT_NE(fd, -1);
    struct StatBuffer buf;
    bool resolve_symlinks = false;
    const auto result = score::os::Stat::instance().stat(filename, buf, resolve_symlinks);

    EXPECT_TRUE(result.has_value());
    EXPECT_FALSE(S_ISLNK(buf.st_mode));
    ::close(fd);
}

TEST(StatImpl, StatNonExistentFile)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that stat on a nonexistent path fails with ENOENT.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const char* non_existent_file = "nonexistent/file";
    struct StatBuffer buf;
    bool resolve_symlinks = true;

    const auto result = score::os::Stat::instance().stat(non_existent_file, buf, resolve_symlinks);

    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::Code::kNoSuchFileOrDirectory);
}

TEST(StatImpl, fstatSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that fstat on an open regular file descriptor succeeds and reports S_ISREG.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto filename{"stat_file"};
    const auto fd = ::open(filename, O_CREAT | O_RDONLY, 0644);
    EXPECT_NE(fd, -1);
    struct StatBuffer buf;
    const auto result = score::os::Stat::instance().fstat(fd, buf);
    EXPECT_TRUE(result.has_value());
    EXPECT_TRUE(S_ISREG(buf.st_mode));
    ::close(fd);
}

TEST(StatImpl, fstatFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that fstat with an invalid file descriptor returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto fd = -1;
    struct StatBuffer buf;
    EXPECT_FALSE(score::os::Stat::instance().fstat(fd, buf).has_value());
}

TEST(StatImpl, MkdirFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that mkdir fails for an invalid parent path and stat confirms the path does not exist.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const char* directory = "/hd/src";
    Stat::Mode mode = Stat::Mode::kUnknown;

    const auto result = score::os::Stat::instance().mkdir(directory, mode);
    EXPECT_FALSE(result.has_value());

    struct StatBuffer buf;
    auto stat = score::os::Stat::instance().stat(directory, buf, true);
    EXPECT_FALSE(stat.has_value());
}

TEST(StatImpl, MkdirSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that mkdir creates a directory with the given mode and stat reports S_ISDIR.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const char* directory = "directory";
    Stat::Mode mode = Stat::Mode::kReadWriteExecUser;

    const auto result = score::os::Stat::instance().mkdir(directory, mode);
    EXPECT_TRUE(result.has_value());

    struct StatBuffer buf;
    auto stat = score::os::Stat::instance().stat(directory, buf, true);
    EXPECT_TRUE(stat.has_value());
    EXPECT_TRUE(S_ISDIR(buf.st_mode));
}

TEST(StatImpl, ChmodSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that chmod updates file permissions observable via POSIX stat.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto filename{"stat_test_file"};
    const auto fd = ::open(filename, O_CREAT | O_WRONLY, 0644);
    EXPECT_NE(fd, -1);
    Stat::Mode mode = Stat::Mode::kReadWriteExecUser;

    const auto result = score::os::Stat::instance().chmod(filename, mode);
    EXPECT_TRUE(result.has_value());

    struct stat file_info;
    ::stat(filename, &file_info);
    EXPECT_TRUE(file_info.st_mode & S_IRWXU);
    ::close(fd);
}

TEST(StatImpl, ChmodFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that chmod on an empty path returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    constexpr auto filename{""};
    Stat::Mode mode = Stat::Mode::kUnknown;

    const auto result = score::os::Stat::instance().chmod(filename, mode);
    EXPECT_FALSE(result.has_value());
}

TEST(StatImpl, FchmodSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that fchmod updates permissions on an open file descriptor observable via POSIX stat.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto filename{"stat_test_file"};
    const auto fd = ::open(filename, O_CREAT | O_WRONLY, 0644);
    EXPECT_NE(fd, -1);

    const auto result = score::os::Stat::instance().fchmod(fd, Stat::Mode::kReadWriteExecUser);
    EXPECT_TRUE(result.has_value());

    struct stat file_info;
    ::stat(filename, &file_info);
    EXPECT_TRUE(file_info.st_mode & S_IRWXU);

    ::close(fd);
}

TEST(StatImpl, FchmodFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that fchmod with an invalid file descriptor returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto fd = -1;

    const auto result = score::os::Stat::instance().fchmod(fd, Stat::Mode::kReadWriteExecUser);
    EXPECT_FALSE(result.has_value());
}

TEST(StatImpl, FchmodatSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that fchmodat updates file permissions relative to AT_FDCWD and succeeds.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const char* file_name = "my_directory";
    int fd = open(file_name, O_CREAT, S_IRWXU | S_IRWXG | S_IRWXO);
    EXPECT_NE(fd, -1);
    bool resolve_symlinks = true;

    const auto result =
        score::os::Stat::instance().fchmodat(AT_FDCWD, file_name, Stat::Mode::kReadUser, resolve_symlinks);
    EXPECT_TRUE(result.has_value());
    ::close(fd);
}

TEST(StatImpl, FchmodatErrorNoFollowSymlinks)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty(
        "Description",
        "Check that fchmodat with a non-directory descriptor and resolve_symlinks disabled returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto filename{"stat_test_file"};
    const auto fd = ::open(filename, O_CREAT | O_RDWR, 0644);
    EXPECT_NE(fd, -1);
    bool resolve_symlinks = false;

    const auto result =
        score::os::Stat::instance().fchmodat(fd, filename, Stat::Mode::kReadWriteExecUser, resolve_symlinks);
    EXPECT_FALSE(result.has_value());
    ::close(fd);
}

TEST(StatImpl, DefaultObjectAllocationIsNotNull)
{
    const auto result = score::os::Stat::Default();
    EXPECT_NE(result, nullptr);
}

TEST(StatImpl, PMRDefaultShallReturnImplInstance)
{
    score::cpp::pmr::memory_resource* memory_resource = score::cpp::pmr::get_default_resource();
    const auto instance = score::os::Stat::Default(memory_resource);
    ASSERT_TRUE(instance != nullptr);
    EXPECT_NO_THROW(std::ignore = dynamic_cast<score::os::StatImpl*>(instance.get()));
}

}  // namespace test
}  // namespace os
}  // namespace score
