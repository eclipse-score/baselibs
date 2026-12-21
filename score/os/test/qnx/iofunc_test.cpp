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
#include "score/os/mocklib/qnx/mock_iofunc.h"

#include <sys/iomsg.h>

#include <future>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <sys/dcmd_all.h>
#include <stdio.h>

namespace
{

constexpr std::uint32_t kFuncNConnect{0U};
constexpr std::uint32_t kFuncNIo{0U};
constexpr std::uint32_t kAttrMode{0U};
constexpr resmgr_connect_funcs_t* kNoConnect{nullptr};
constexpr resmgr_io_funcs_t* kNoIo{nullptr};
constexpr iofunc_attr_t* kNoAttr{nullptr};
constexpr struct _client_info* kNoInfo{nullptr};
constexpr resmgr_context_t* kNoContext{nullptr};
constexpr io_write_t* kNoMsg{nullptr};
constexpr iofunc_mount_t* kNoMountPoint{nullptr};
constexpr io_read_t* kNoReadMsg{nullptr};
constexpr io_devctl_t* kNoDevctlMsg{nullptr};
constexpr iofunc_ocb_t* kNoOcb{nullptr};
constexpr std::int32_t* kNoNonBlock{nullptr};

constexpr std::size_t kNoSize{0};
constexpr std::uint16_t kPrivateMessageTypeFirst{_IO_MAX + 1};
constexpr std::uint16_t kPrivateMessageTypeLast{kPrivateMessageTypeFirst};
constexpr std::uint16_t kPrivateMessageTerminate{kPrivateMessageTypeFirst};

constexpr auto test_path = "/test/iofunc_unit_test_path";

/// This \c instance() call is necessary for providing coverage of the instance method, we can remove it when we remove
/// the instance function from the class
TEST(IoFuncTest, InstanceCall)
{
    // check whether instance() returns injection
    score::os::IoFuncQnx mock{};
    score::os::IoFunc::set_testing_instance(mock);
    const auto& mocked_unit = score::os::IoFunc::instance();
    EXPECT_EQ(&mocked_unit, &mock);

    // restore instance and should return non-mock object - implementation object
    score::os::IoFunc::restore_instance();
    const auto& impl_unit = score::os::IoFunc::instance();
    EXPECT_NE(&impl_unit, &mock);
}

// Mock test
struct IoFuncMockTest : ::testing::Test
{
    void SetUp() override
    {
        unit_ = &iofuncmock;
    };

    score::os::MockIoFunc iofuncmock;
    score::os::IoFunc* unit_{};
};

TEST_F(IoFuncMockTest, iofunc_attr_init)
{
    EXPECT_CALL(iofuncmock, iofunc_attr_init);
    unit_->iofunc_attr_init(kNoAttr, kAttrMode, kNoAttr, kNoInfo);
}

TEST_F(IoFuncMockTest, iofunc_func_init)
{
    EXPECT_CALL(iofuncmock, iofunc_func_init);
    unit_->iofunc_func_init(kFuncNConnect, kNoConnect, kFuncNIo, kNoIo);
}

TEST_F(IoFuncMockTest, iofunc_mount_init)
{
    EXPECT_CALL(iofuncmock, iofunc_mount_init);
    unit_->iofunc_mount_init(kNoMountPoint, kNoSize);
}

TEST_F(IoFuncMockTest, iofunc_close_ocb_default)
{
    EXPECT_CALL(iofuncmock, iofunc_close_ocb_default);
    unit_->iofunc_close_ocb_default(kNoContext, nullptr, kNoOcb);
}

TEST_F(IoFuncMockTest, iofunc_devctl_default)
{
    EXPECT_CALL(iofuncmock, iofunc_devctl_default);
    unit_->iofunc_devctl_default(kNoContext, kNoDevctlMsg, kNoOcb);
}

TEST_F(IoFuncMockTest, iofunc_write_verify)
{
    EXPECT_CALL(iofuncmock, iofunc_write_verify);
    unit_->iofunc_write_verify(kNoContext, kNoMsg, kNoOcb, kNoNonBlock);
}

TEST_F(IoFuncMockTest, iofunc_read_verify)
{
    EXPECT_CALL(iofuncmock, iofunc_read_verify);
    unit_->iofunc_read_verify(kNoContext, kNoReadMsg, kNoOcb, kNoNonBlock);
}

TEST_F(IoFuncMockTest, iofunc_lseek_default)
{
    EXPECT_CALL(iofuncmock, iofunc_lseek_default);
    unit_->iofunc_lseek_default(nullptr, nullptr, nullptr);
}

TEST_F(IoFuncMockTest, iofunc_close_dup_default)
{
    EXPECT_CALL(iofuncmock, iofunc_close_dup_default);
    unit_->iofunc_close_dup_default(nullptr, nullptr, nullptr);
}

TEST_F(IoFuncMockTest, iofunc_lock_ocb_default)
{
    EXPECT_CALL(iofuncmock, iofunc_lock_ocb_default);
    unit_->iofunc_lock_ocb_default(nullptr, nullptr, nullptr);
}

TEST_F(IoFuncMockTest, iofunc_unlock_ocb_default)
{
    EXPECT_CALL(iofuncmock, iofunc_unlock_ocb_default);
    unit_->iofunc_unlock_ocb_default(nullptr, nullptr, nullptr);
}

// ------------ IoFuncQnx -------------
class IoFuncFixture : public ::testing::Test
{
  protected:
    struct DevCtl
    {
        io_devctl_t msg;    // devctl message header
        std::int32_t data;  // devctl message payload
    };
    void SetUp() override
    {
        unit_ = std::make_unique<score::os::IoFuncQnx>();
    }

    std::unique_ptr<score::os::IoFunc> unit_;
};

TEST_F(IoFuncFixture, iofunc_close_ocb_default_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that iofunc_close_ocb_default succeeds for a valid allocated open control block.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    extended_dev_attr_t attr{};
    // close_ocb will call free over ocb
    iofunc_ocb_t* ocb = ::iofunc_ocb_calloc(&ctp, &attr);
    ocb->attr = &attr;
    EXPECT_TRUE(unit_->iofunc_close_ocb_default(&ctp, nullptr, ocb));
}

TEST_F(IoFuncFixture, iofunc_mount_init_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that iofunc_mount_init initializes a mount structure's flags and size when given a valid "
                   "size.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    iofunc_mount_t mount_point{};
    mount_point.flags = 5U;
    mount_point.size = 5U;

    EXPECT_TRUE(unit_->iofunc_mount_init(&mount_point, sizeof(mount_point)).has_value());
    EXPECT_EQ(mount_point.flags, 0U);
    EXPECT_EQ(mount_point.size, sizeof(mount_point));
}

TEST_F(IoFuncFixture, iofunc_mount_init_failure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_mount_init returns an error and leaves flags unchanged when given a zero size.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    iofunc_mount_t mount_point{};
    mount_point.flags = 5U;
    EXPECT_FALSE(unit_->iofunc_mount_init(&mount_point, kNoSize).has_value());
    EXPECT_EQ(mount_point.flags, 5U);
}

TEST_F(IoFuncFixture, iofunc_devctl_default_should_return_resmgr_default_with_unknown_dmcd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that iofunc_devctl_default returns _RESMGR_DEFAULT for an unrecognized device control "
                   "command.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    DevCtl ctl{};
    ctl.msg.i.dcmd = 0;  // making it explicit
    iofunc_ocb_t ocb{};

    EXPECT_EQ(unit_->iofunc_devctl_default(&ctp, &ctl.msg, &ocb).value(), _RESMGR_DEFAULT);
}

TEST_F(IoFuncFixture, iofunc_devctl_default_should_return_data_with_dcmd_all_getflags)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that iofunc_devctl_default handles DCMD_ALL_GETFLAGS by returning -1 and populating the "
                   "reply IOV length.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    DevCtl ctl{};
    ctl.msg.i.dcmd = DCMD_ALL_GETFLAGS;
    iofunc_ocb_t ocb{};

    EXPECT_EQ(unit_->iofunc_devctl_default(&ctp, &ctl.msg, &ocb).value(), -1);
    EXPECT_EQ(ctp.iov[0].iov_len, sizeof(DevCtl));
}

TEST_F(IoFuncFixture, iofunc_devctl_default_should_fail_with_dcmd_all_setflags_incomplete_message)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_devctl_default returns an error for DCMD_ALL_SETFLAGS when the message payload "
                   "is incomplete.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    resmgr_context_t ctp{};
    ctp.size = 0;  // making it explicit
    DevCtl ctl{};
    ctl.msg.i.dcmd = DCMD_ALL_SETFLAGS;
    ctl.msg.i.nbytes = 0;  // making it explicit
    iofunc_ocb_t ocb{};
    extended_dev_attr_t attr{};
    ocb.attr = &attr;

    EXPECT_FALSE(unit_->iofunc_devctl_default(&ctp, &ctl.msg, &ocb));
}

TEST_F(IoFuncFixture, iofunc_devctl_default_should_succeed_with_dcmd_all_setflags_complete_message)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that iofunc_devctl_default returns EOK for DCMD_ALL_SETFLAGS when given a complete message.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    ctp.size = sizeof(DevCtl);
    DevCtl ctl{};
    ctl.msg.i.dcmd = DCMD_ALL_SETFLAGS;
    ctl.msg.i.nbytes = sizeof(ctl.data);
    iofunc_ocb_t ocb{};
    extended_dev_attr_t attr{};
    ocb.attr = &attr;

    EXPECT_EQ(unit_->iofunc_devctl_default(&ctp, &ctl.msg, &ocb).value(), EOK);
}

TEST_F(IoFuncFixture, iofunc_write_verifyReturnsErrorIfInvalidCtp)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_write_verify returns an error when the resource manager context has an invalid "
                   "receive ID.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    ctp.rcvid = -1;
    io_write_t msg{};
    iofunc_ocb_t ocb{};
    std::int32_t* nonblock{};

    EXPECT_FALSE(unit_->iofunc_write_verify(&ctp, &msg, &ocb, nonblock));
}

TEST_F(IoFuncFixture, iofunc_read_verifyReturnsErrorIfInvalidCtp)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_read_verify returns an error when the resource manager context has an invalid "
                   "receive ID.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    ctp.rcvid = -1;
    io_read_t msg{};
    iofunc_ocb_t ocb{};
    std::int32_t* nonblock{};

    EXPECT_FALSE(unit_->iofunc_read_verify(&ctp, &msg, &ocb, nonblock));
}

TEST_F(IoFuncFixture, iofunc_lseek_defaultReturnsErrorIfInvalidMsg)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_lseek_default returns an error when given an invalid seek whence value.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    io_lseek_t msg{};
    msg.i.whence = -1;  // not one of SEEK_SET, SEEK_CUR, or SEEK_END
    iofunc_ocb_t ocb{};

    EXPECT_FALSE(unit_->iofunc_lseek_default(&ctp, &msg, &ocb));
}

TEST(IoFuncTest, iofunc_write_verify_fails_for_empty_parameters)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_write_verify returns an error when called with zero-initialized context, "
                   "message, and OCB structures.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    io_write_t msg{};
    iofunc_ocb_t ocb{};

    auto& iofunc = score::os::IoFunc::instance();
    auto result = iofunc.iofunc_write_verify(&ctp, &msg, &ocb, nullptr);

    EXPECT_FALSE(result.has_value());
}

TEST(IoFuncCreateInstance, PMRDefaultShallReturnImplInstance)
{
    score::cpp::pmr::memory_resource* memory_resource = score::cpp::pmr::get_default_resource();
    const auto instance = score::os::IoFunc::Default(memory_resource);
    ASSERT_TRUE(instance != nullptr);
    EXPECT_NO_THROW(std::ignore = dynamic_cast<score::os::IoFuncQnx*>(instance.get()));
}

TEST(IoFuncTest, iofunc_client_info_failure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_client_info_ext returns an error for an uninitialized resource manager context.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    struct _client_info* pinfo{nullptr};

    auto& iofunc = score::os::IoFunc::instance();
    const auto client_info_result = iofunc.iofunc_client_info_ext(&ctp, 0, &pinfo);

    EXPECT_FALSE(client_info_result.has_value());
}

TEST(IoFuncTest, iofunc_client_info_free_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty(
        "Description",
        "Check that iofunc_client_info_ext_free succeeds when given a pointer to a null client info pointer.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    struct _client_info* pinfo{nullptr};

    auto& iofunc = score::os::IoFunc::instance();
    const auto client_info_result = iofunc.iofunc_client_info_ext_free(&pinfo);

    EXPECT_TRUE(client_info_result.has_value());
}

TEST(IoFuncTest, iofunc_check_access_failure_client_info_nullptr)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_check_access returns ENOSYS when given a null client info pointer.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    resmgr_context_t ctp{};
    iofunc_attr_t attr{};

    auto& iofunc = score::os::IoFunc::instance();
    const auto check_access_result = iofunc.iofunc_check_access(&ctp, &attr, S_ISGID, nullptr);

    EXPECT_FALSE(check_access_result.has_value());
    EXPECT_EQ(check_access_result.error(), ENOSYS);
}

TEST(IoFuncTest, iofunc_check_access_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that iofunc_check_access succeeds when verifying access for a client with root euid.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    iofunc_attr_t attr{};
    struct _client_info info{};

    // Client as a root
    info.cred.euid = 0;

    auto& iofunc = score::os::IoFunc::instance();
    const auto check_access_result = iofunc.iofunc_check_access(&ctp, &attr, S_ISGID, &info);

    EXPECT_TRUE(check_access_result.has_value());
}

TEST(IoFuncTest, iofunc_attr_lock_failure_invalid_mutex)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_attr_lock returns EINVAL when the attribute contains a destroyed mutex.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    iofunc_attr_t attr{};
    ::pthread_mutex_init(&attr.lock, nullptr);
    ::pthread_mutex_destroy(&attr.lock);

    auto& iofunc = score::os::IoFunc::instance();
    const auto lock_result = iofunc.iofunc_attr_lock(&attr);

    EXPECT_FALSE(lock_result.has_value());
    EXPECT_EQ(lock_result.error(), EINVAL);
}

TEST(IoFuncTest, iofunc_attr_unlock_failure_invalid_mutex)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_attr_unlock returns EINVAL when the attribute contains a destroyed mutex.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    iofunc_attr_t attr{};
    ::pthread_mutex_init(&attr.lock, nullptr);
    ::pthread_mutex_destroy(&attr.lock);

    auto& iofunc = score::os::IoFunc::instance();
    const auto unlock_result = iofunc.iofunc_attr_unlock(&attr);

    EXPECT_FALSE(unlock_result.has_value());
    EXPECT_EQ(unlock_result.error(), EINVAL);
}

TEST(IoFuncTest, iofunc_attr_lock_unlock_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that iofunc_attr_lock and iofunc_attr_unlock succeed on a valid attribute structure.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    iofunc_attr_t attr{};

    auto& iofunc = score::os::IoFunc::instance();
    const auto lock_result = iofunc.iofunc_attr_lock(&attr);
    const auto unlock_result = iofunc.iofunc_attr_unlock(&attr);

    EXPECT_TRUE(lock_result.has_value());
    EXPECT_TRUE(unlock_result.has_value());
}

TEST(IoFuncTest, iofunc_open_failure_both_attr_nullptr)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_open returns EINVAL when both attribute and directory attribute pointers are "
                   "null.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    resmgr_context_t ctp{};
    io_open_t msg{};
    _client_info info{};

    auto& iofunc = score::os::IoFunc::instance();
    const auto open_result = iofunc.iofunc_open(&ctp, &msg, nullptr, nullptr, &info);

    EXPECT_FALSE(open_result.has_value());
    EXPECT_EQ(open_result.error(), EINVAL);
}

TEST(IoFuncTest, iofunc_open_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that iofunc_open succeeds for a valid attribute structure and a client with root euid.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    io_open_t msg{};
    iofunc_attr_t attr{};
    _client_info info{};
    // Client as a root
    info.cred.euid = 0;

    auto& iofunc = score::os::IoFunc::instance();
    const auto open_result = iofunc.iofunc_open(&ctp, &msg, &attr, nullptr, &info);

    EXPECT_TRUE(open_result.has_value());
}

TEST(IoFuncTest, iofunc_ocb_attach_failure_invalid_ctp)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that iofunc_ocb_attach returns ENOENT when the resource manager context has an invalid ID.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    io_open_t msg{};
    iofunc_ocb_t ocb{};
    iofunc_attr_t attr{};
    resmgr_io_funcs_t io_funcs{};
    ctp.id = -1;

    auto& iofunc = score::os::IoFunc::instance();
    const auto ocb_attach_result = iofunc.iofunc_ocb_attach(&ctp, &msg, &ocb, &attr, &io_funcs);

    EXPECT_FALSE(ocb_attach_result.has_value());
    EXPECT_EQ(ocb_attach_result.error(), ENOENT);
}

TEST_F(IoFuncFixture, iofunc_close_dup_default_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that iofunc_close_dup_default returns EOK for valid context, message, and OCB structures.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    io_close_t msg{};
    iofunc_ocb_t ocb{};

    auto& iofunc = score::os::IoFunc::instance();
    const auto close_dup_result = iofunc.iofunc_close_dup_default(&ctp, &msg, &ocb);

    EXPECT_EQ(close_dup_result, EOK);
}

TEST_F(IoFuncFixture, iofunc_lock_ocb_default_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that iofunc_lock_ocb_default returns EOK for an OCB referencing an initialized attribute.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    extended_dev_attr_t attr{};
    iofunc_ocb_t ocb{};

    auto& iofunc = score::os::IoFunc::instance();
    iofunc.iofunc_attr_init(&attr.attr, 0U, nullptr, nullptr);
    ocb.attr = &attr;
    const auto lock_ocb_result = iofunc.iofunc_lock_ocb_default(&ctp, nullptr, &ocb);

    EXPECT_EQ(lock_ocb_result, EOK);
}

TEST_F(IoFuncFixture, iofunc_unlock_ocb_default_success)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that iofunc_unlock_ocb_default returns EOK after locking an OCB referencing an initialized "
                   "attribute.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    resmgr_context_t ctp{};
    extended_dev_attr_t attr{};
    iofunc_ocb_t ocb{};

    auto& iofunc = score::os::IoFunc::instance();
    iofunc.iofunc_attr_init(&attr.attr, 0U, nullptr, nullptr);
    ocb.attr = &attr;

    const auto lock_ocb_result = iofunc.iofunc_lock_ocb_default(&ctp, nullptr, &ocb);
    EXPECT_EQ(lock_ocb_result, EOK);

    const auto unlock_ocb_result = iofunc.iofunc_unlock_ocb_default(&ctp, nullptr, &ocb);
    EXPECT_EQ(unlock_ocb_result, EOK);
}

}  // namespace
