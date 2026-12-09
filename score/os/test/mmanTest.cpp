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
#include "score/os/mman.h"

#include "gtest/gtest.h"

#include <fcntl.h>
#include <sys/stat.h>

namespace score
{
namespace os
{
namespace test
{

TEST(mmap, MapAndUnmap)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that mmap maps file contents with multiple protection flags and munmap unmaps the region.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    constexpr auto filename{"mmap_file"};
    constexpr auto offset{0};
    std::vector<Mman::Protection> type_flag_vector = {
        Mman::Protection::kRead, Mman::Protection::kExec, Mman::Protection::kNoCache};
    for (const auto& tflag : type_flag_vector)
    {
        const auto fd = ::open(filename, O_CREAT | O_RDWR, 0644);
        EXPECT_NE(fd, -1);

        const auto data{"1234567890"};
        const auto bytes_written = ::write(fd, data, strlen(data));
        EXPECT_NE(bytes_written, -1);
        const auto size{static_cast<std::uint64_t>(bytes_written)};

        const auto result = score::os::Mman::instance().mmap(
            nullptr, size, tflag | Mman::Protection::kWrite, Mman::Map::kShared, fd, offset);

        EXPECT_TRUE(result.has_value());
        EXPECT_STREQ(static_cast<char*>(result.value()), data);
        EXPECT_TRUE(score::os::Mman::instance().munmap(result.value(), size).has_value());
        close(fd);
        unlink(filename);
    }
}

TEST(mmap, MapFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that mmap with zero length and an invalid file descriptor returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    constexpr auto offset{0};
    constexpr auto size{0};
    const std::int32_t fd = -1;
    const auto result =
        score::os::Mman::instance().mmap(nullptr,
                                         size,
                                         score::os::Mman::Protection::kRead,
                                         score::os::Mman::Map::kPrivate | Mman::Map::kPhys | Mman::Map::kFixed,
                                         fd,
                                         offset);

    EXPECT_FALSE(result.has_value());
}

TEST(mmap, UnmapFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that munmap with an unaligned address and zero length fails with EINVAL.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    void* invalid_address = reinterpret_cast<void*>(0xDEADBEEF);
    std::size_t size{0};
    const auto unmap_ret = score::os::Mman::instance().munmap(invalid_address, size);
    EXPECT_FALSE(unmap_ret.has_value());
    EXPECT_EQ(unmap_ret.error(), Error::Code::kInvalidArgument);
}

TEST(mmap, OpenAndCloseSharedMemory)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that shm_open creates a shared memory object and shm_unlink removes it.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const char* name = "/test_mmap";
    Fcntl::Open oflag = Fcntl::Open::kCreate | Fcntl::Open::kReadWrite;
    Stat::Mode mode = Stat::Mode::kReadWriteExecUser;

    auto fd = score::os::Mman::instance().shm_open(name, oflag, mode);
    ASSERT_TRUE(fd.has_value());

    ASSERT_EQ(close(fd.value()), 0);
    ASSERT_TRUE(score::os::Mman::instance().shm_unlink(name).has_value());
}

TEST(mmap, ShmOpenNonExistingFile)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that shm_open with an empty name returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const char* name = "";
    Fcntl::Open oflag = Fcntl::Open::kCreate | Fcntl::Open::kReadOnly | Fcntl::Open::kExclusive;
    Stat::Mode mode = Stat::Mode::kNone;

    auto result = score::os::Mman::instance().shm_open(name, oflag, mode);
    EXPECT_FALSE(result.has_value());
}

TEST(mmap, UnlinkNonExistentSharedMemory)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that shm_unlink with an empty name fails with ENOENT.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    auto result = score::os::Mman::instance().shm_unlink("");
    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Error::Code::kNoSuchFileOrDirectory);
}

#if defined(__EXT_POSIX1_200112)
TEST(mmap, OpenInvalidTypedMemory)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that posix_typed_mem_open with an empty name fails across all typed memory flags.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const char* name = "";
    Fcntl::Open oflag = Fcntl::Open::kReadWrite;
    std::vector<Mman::PosixTypedMem> type_flag_vector = {
        Mman::PosixTypedMem::kAllocate, Mman::PosixTypedMem::kAllocateContig, Mman::PosixTypedMem::kMapAllocatable};
    for (const auto& tflag : type_flag_vector)
    {
        auto open_result = score::os::Mman::instance().posix_typed_mem_open(name, oflag, tflag);
        EXPECT_FALSE(open_result.has_value());
    }
}

TEST(mmap, GetInfoInvalidFD)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that posix_typed_mem_get_info with an invalid file descriptor fails with EBADF.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const std::int32_t invalid_fd = -1;
    struct posix_typed_mem_info info;

    auto info_result = score::os::Mman::instance().posix_typed_mem_get_info(invalid_fd, &info);

    EXPECT_FALSE(info_result.has_value());
    EXPECT_EQ(info_result.error(), Error::Code::kBadFileDescriptor);
}

TEST(mmap, OpenTypedMemory)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that posix_typed_mem_open opens a valid typed memory object and yields a usable descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const char* name = "/memory";
    Fcntl::Open oflag = Fcntl::Open::kReadOnly;
    Mman::PosixTypedMem tflag = Mman::PosixTypedMem::kAllocateContig;

    auto open_result = score::os::Mman::instance().posix_typed_mem_open(name, oflag, tflag);
    ASSERT_TRUE(open_result.has_value());

    auto fd = open_result.value();
    struct posix_typed_mem_info info;
    info.posix_tmi_length = 0;
    ASSERT_EQ(::posix_typed_mem_get_info(fd, &info), 0);
    EXPECT_GT(info.posix_tmi_length, 0);

    ASSERT_EQ(close(fd), 0);
}

TEST(mmap, InfoTypedMemory)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty(
        "Description",
        "Check that posix_typed_mem_get_info retrieves positive memory length for a valid typed memory descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const char* name = "/memory";

    auto fd = ::posix_typed_mem_open(name, O_RDONLY, POSIX_TYPED_MEM_ALLOCATE);
    ASSERT_NE(fd, -1);

    struct posix_typed_mem_info info;
    info.posix_tmi_length = 0;

    auto info_result = score::os::Mman::instance().posix_typed_mem_get_info(fd, &info);
    EXPECT_TRUE(info_result.has_value());

    EXPECT_GT(info.posix_tmi_length, 0);
    ASSERT_EQ(close(fd), 0);
}
#endif

TEST(mmap, DefaultShallReturnImplInstance)
{
    const auto default_instance = score::os::Mman::Default();
    ASSERT_TRUE(default_instance != nullptr);
    EXPECT_NO_THROW(std::ignore = dynamic_cast<score::os::internal::MmanImpl*>(default_instance.get()));
}

TEST(MmanTest, PMRDefaultShallReturnImplInstance)
{
    score::cpp::pmr::memory_resource* memory_resource = score::cpp::pmr::get_default_resource();
    const auto instance = score::os::Mman::Default(memory_resource);
    ASSERT_TRUE(instance != nullptr);
    EXPECT_NO_THROW(std::ignore = dynamic_cast<score::os::internal::MmanImpl*>(instance.get()));
}

}  // namespace test
}  // namespace os
}  // namespace score
