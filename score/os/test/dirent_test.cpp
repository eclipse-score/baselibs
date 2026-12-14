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
#include "score/os/dirent_impl.h"
#include <gtest/gtest.h>

namespace score
{
namespace os
{
namespace
{
class DirentTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        char tmp_dir_template[] = "dirent_test.XXXXXX";
        char* result = ::mkdtemp(tmp_dir_template);
        ASSERT_NE(result, nullptr);
        temp_dir_ = result;
    }

    void TearDown() override
    {
        ASSERT_EQ(::rmdir(temp_dir_.c_str()), 0);
    }

    std::string temp_dir_;
    struct dirent** namelist_;
    ::score::os::DirentImpl unit{};
};

TEST_F(DirentTest, ScanPositiveTest)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that scanning an existing directory succeeds and populates the entry list.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    auto result = unit.scandir(temp_dir_.c_str(), &namelist_, nullptr, nullptr);
    EXPECT_TRUE(result.has_value());
    int n = result.value();
    while (n > 0)
    {
        n--;
        ::free(namelist_[n]);
    }
    ::free(namelist_);
}

TEST_F(DirentTest, ScanNegativeTest)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that scanning a nonexistent directory path returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    auto proc_path = "invalid/path";
    auto result = unit.scandir(proc_path, &namelist_, nullptr, nullptr);
    EXPECT_FALSE(result.has_value());
}

TEST_F(DirentTest, OpenDirSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that opening an existing directory returns a valid directory stream.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    auto result = unit.opendir(temp_dir_.c_str());
    EXPECT_TRUE(result.has_value());
    DIR* dir_ptr = result.value();

    ::closedir(dir_ptr);
}

TEST_F(DirentTest, OpenDirFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that opening a nonexistent directory path returns an error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    auto result = unit.opendir("invalid/path");
    EXPECT_FALSE(result.has_value());
}

TEST_F(DirentTest, ReadDirSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that reading an open directory yields an existing subdirectory entry.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    DIR* dir_ptr = ::opendir(temp_dir_.c_str());
    ASSERT_NE(dir_ptr, nullptr);
    ::closedir(dir_ptr);

    std::string sub_dir1 = temp_dir_ + "/subdir1";
    ASSERT_EQ(::mkdir(sub_dir1.c_str(), S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH), 0);

    score::cpp::expected<struct dirent*, score::os::Error> dirent_result;
    dir_ptr = ::opendir(temp_dir_.c_str());
    ASSERT_NE(dir_ptr, nullptr);

    while ((dirent_result = unit.readdir(dir_ptr)).has_value())
    {
        auto entry = dirent_result.value();
        if (strcmp(entry->d_name, "subdir1") == 0)
        {
            break;
        }
    }

    EXPECT_TRUE(dirent_result.has_value());
    ::rmdir(sub_dir1.c_str());
    ::closedir(dir_ptr);
}

TEST_F(DirentTest, ReadDirEnd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that reading past the last directory entry returns a null pointer without error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    DIR* dir_ptr = ::opendir(temp_dir_.c_str());
    ASSERT_NE(dir_ptr, nullptr);

    auto dirent_result = unit.readdir(dir_ptr);
    while (dirent_result.has_value() && (dirent_result.value() != nullptr))
    {
        dirent_result = unit.readdir(dir_ptr);
    }

    EXPECT_TRUE(dirent_result.has_value());
    EXPECT_EQ(dirent_result.value(), nullptr);

    ::closedir(dir_ptr);
}

TEST_F(DirentTest, CloseDirSuccess)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that closing an open directory stream succeeds.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    DIR* dir_ptr = ::opendir(temp_dir_.c_str());
    ASSERT_NE(dir_ptr, nullptr);

    auto result = unit.closedir(dir_ptr);
    EXPECT_TRUE(result.has_value());
}

TEST(Dirent, get_instance)
{
    EXPECT_NO_FATAL_FAILURE(Dirent::instance());
}

}  // namespace
}  // namespace os
}  // namespace score
