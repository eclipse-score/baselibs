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
#include "gtest/gtest.h"

#include "third_party/shm_android/shm_android.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <limits.h>

#include <cerrno>
#include <string>

namespace
{

TEST(ShmAndroidTest, EmptyNameUnlinkReportsEnoent)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that unlinking an empty shared memory name fails with ENOENT.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    errno = 0;
    EXPECT_EQ(shm_unlink(""), -1);
    EXPECT_EQ(errno, ENOENT);
}

TEST(ShmAndroidTest, DotAndDotDotNamesAreRejected)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that the special directory names '.' and '..' are not accepted as shared memory names.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    errno = 0;
    EXPECT_EQ(shm_open("/.", O_RDONLY, 0), -1);
    EXPECT_EQ(errno, EINVAL);
    errno = 0;
    EXPECT_EQ(shm_open("/..", O_RDONLY, 0), -1);
    EXPECT_EQ(errno, EINVAL);
}

TEST(ShmAndroidTest, NameWithSlashIsRejected)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that a shared memory name containing a '/' after the leading slash is rejected.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    errno = 0;
    EXPECT_EQ(shm_open("/a/b", O_CREAT | O_RDWR, 0600), -1);
    EXPECT_EQ(errno, EINVAL);
}

TEST(ShmAndroidTest, LongestComponentNameCanBeCreatedAndUnlinked)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that a shared memory name of NAME_MAX characters can be created and unlinked.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const std::string name = "/" + std::string(NAME_MAX, 'a');
    const int fd = shm_open(name.c_str(), O_CREAT | O_RDWR | O_TRUNC, 0600);
    ASSERT_GE(fd, 0);
    close(fd);
    EXPECT_EQ(shm_unlink(name.c_str()), 0);
}

TEST(ShmAndroidTest, MappingRemainsValidAfterUnlink)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that an existing mapping stays usable after the object name is unlinked, and that a second "
                   "unlink reports ENOENT.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const char* const name = "/score_shm_android_unlink_test";
    const std::size_t size = 4096;

    const int fd = shm_open(name, O_CREAT | O_RDWR | O_TRUNC, 0600);
    ASSERT_GE(fd, 0);
    ASSERT_EQ(ftruncate(fd, static_cast<off_t>(size)), 0);
    void* const mapping = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    ASSERT_NE(mapping, MAP_FAILED);
    close(fd);

    ASSERT_EQ(shm_unlink(name), 0);

    static_cast<char*>(mapping)[0] = 'x';
    EXPECT_EQ(static_cast<char*>(mapping)[0], 'x');
    munmap(mapping, size);

    errno = 0;
    EXPECT_EQ(shm_unlink(name), -1);
    EXPECT_EQ(errno, ENOENT);
}

}  // namespace
