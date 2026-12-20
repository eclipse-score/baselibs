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
#include "score/os/errno.h"
#include "score/mw/log/logging.h"
#include "score/mw/log/recorder_mock.h"
#include "score/os/errno_logging.h"

#include <glob.h>
#include <netdb.h>
#include <algorithm>
#include <cstring>
#include <limits>
#include <sstream>
#include <string_view>

#include <gtest/gtest.h>

namespace score::os
{
namespace
{

using ::testing::_;
using ::testing::Return;
const mw::log::SlotHandle HANDLE{42};

class OsErrorViaLogStreamFixture : public ::testing::Test
{
  public:
    void SetUp() override
    {
        mw::log::SetLogRecorder(&recorder_);

        EXPECT_CALL(recorder_, StartRecord(_, _)).WillOnce(Return(HANDLE));
        EXPECT_CALL(recorder_, StopRecord(_)).Times(1);
    }

    mw::log::RecorderMock recorder_{};
};

TEST_F(OsErrorViaLogStreamFixture, CanStreamViaRValueStream)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that streaming an Error into an r-value log stream logs its formatted OS error message.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given a constructed error
    const Error error{Error::createFromErrno(EPERM)};

    // Expecting that this error message is logged
    ::testing::InSequence in_sequence{};
    EXPECT_CALL(recorder_, LogStringView(_, {"An OS error has occurred with error code: "}));
    EXPECT_CALL(recorder_, LogStringView(_, {"Operation not permitted"}));

    // When streaming it into an r-value LogStream
    mw::log::LogError() << error;
}

TEST_F(OsErrorViaLogStreamFixture, StreamIntoMwLogStream2)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that streaming an Error into an l-value log stream logs its formatted OS error message.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // Given a constructed error
    const Error error{Error::createFromErrno(EPERM)};

    // Expecting that this error message is logged
    ::testing::InSequence in_sequence{};
    EXPECT_CALL(recorder_, LogStringView(_, {"An OS error has occurred with error code: "}));
    EXPECT_CALL(recorder_, LogStringView(_, {"Operation not permitted"}));

    // When streaming it into an l-value LogStream
    auto stream = mw::log::LogError();
    stream << error;
}

TEST(Error, CreationFromErrno)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that createFromErrno maps EPERM to Error::Code::kOperationNotPermitted.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    Error error{Error::createFromErrno(EPERM)};
    EXPECT_EQ(error, Error::Code::kOperationNotPermitted);
}

TEST(Error, EqualityCompare)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that two Error instances created from the same errno value compare equal.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error1{Error::createFromErrno(EPERM)};
    const auto error2{Error::createFromErrno(EPERM)};
    EXPECT_EQ(error1, error2);
}

TEST(Error, InequalityCompare)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that two Error instances created from different errno values compare unequal.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error1{Error::createFromErrno(EPERM)};
    const auto error3{Error::createFromErrno(EOVERFLOW)};
    EXPECT_NE(error1, error3);
}

TEST(Error, InequalityCompareToErrorCode)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that an Error instance compares unequal to a different Error::Code value.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error1{Error::createFromErrno(EPERM)};
    EXPECT_NE(error1, Error::Code::kNotEnoughSpace);
}

TEST(Error, CreateUnspecifiedError)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that createUnspecifiedError produces an Error matching Error::Code::kUnexpected.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error1{Error::createUnspecifiedError()};
    EXPECT_EQ(error1, Error::Code::kUnexpected);
}

TEST(Error, StreamingOut)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that streaming an Error to std::ostream formats the OS error description.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    std::stringstream ss;
    ss << Error::createFromErrno(EPERM);
    EXPECT_EQ(ss.str(), "An OS error has occurred with error code: Operation not permitted");
}

TEST(Error, SetErrno)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description", "Check that seterrno updates errno and geterrno returns the stored value.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    seterrno(EPERM);
    EXPECT_EQ(geterrno(), EPERM);
}

TEST(Error, ToString)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that Error::ToString returns the formatted error message for EPERM.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error1{Error::createFromErrno(EPERM)};
    EXPECT_EQ(error1.ToString(), "An OS error has occurred with error code: Operation not permitted");
}

TEST(Error, GetOsDependentErrorCode)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that GetOsDependentErrorCode returns the original OS errno value.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error1{Error::createFromErrno(EPERM)};
    EXPECT_EQ(error1.GetOsDependentErrorCode(), EPERM);
}

TEST(Error, CreateFromGlobErrorNoSpace)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that createFromGlobError maps GLOB_NOSPACE to Error::Code::kGlobNoSpace.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error1{Error::createFromGlobError(GLOB_NOSPACE)};
    EXPECT_EQ(error1, Error::Code::kGlobNoSpace);
}

TEST(Error, CreateFromGlobErrorNotImplemented)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that createFromGlobError maps an unmapped glob error to Error::Code::kUnexpected.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error1{Error::createFromGlobError(GLOB_NOSYS)};
    EXPECT_EQ(error1, Error::Code::kUnexpected);
}

TEST(Error, CreateFromNetdbErrorNoName)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that CreateFromNetdbError maps EAI_NONAME without treating it as an errno value.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error = Error::CreateFromNetdbError(EAI_NONAME);
    EXPECT_EQ(error, Error::Code::kNoSuchDeviceOrAddress);
    EXPECT_EQ(error.GetOsDependentErrorCode(), EAI_NONAME);
}

TEST(Error, CreateFromNetdbErrorMapsCodes)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that getnameinfo error codes map to OS-independent Error codes.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto expect_error_mapping = [](const std::int32_t error_number, const Error::Code expected_error) {
        const auto error = Error::CreateFromNetdbError(error_number);
        EXPECT_EQ(error, expected_error);
        EXPECT_EQ(error.GetOsDependentErrorCode(), error_number);
    };

    expect_error_mapping(EAI_AGAIN, Error::Code::kResourceTemporarilyUnavailable);
    expect_error_mapping(EAI_BADFLAGS, Error::Code::kInvalidArgument);
    expect_error_mapping(EAI_FAMILY, Error::Code::kInvalidArgument);
    expect_error_mapping(EAI_SOCKTYPE, Error::Code::kInvalidArgument);
    expect_error_mapping(EAI_FAIL, Error::Code::kUnexpected);
    expect_error_mapping(EAI_MEMORY, Error::Code::kNotEnoughSpace);
    expect_error_mapping(EAI_NONAME, Error::Code::kNoSuchDeviceOrAddress);

#if defined(EAI_NODATA) && (EAI_NODATA != EAI_NONAME)
    expect_error_mapping(EAI_NODATA, Error::Code::kNoSuchDeviceOrAddress);
#endif
#ifdef EAI_SERVICE
    expect_error_mapping(EAI_SERVICE, Error::Code::kOperationNotSupported);
#endif
#ifdef EAI_OVERFLOW
    expect_error_mapping(EAI_OVERFLOW, Error::Code::kValueTooLargeForDataType);
#endif

    expect_error_mapping(std::numeric_limits<std::int32_t>::max(), Error::Code::kUnexpected);
}

TEST(Error, CreateFromNetdbErrorSystemUsesErrno)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that EAI_SYSTEM maps the current errno to the returned Error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto previous_errno = geterrno();
    seterrno(EACCES);
    const auto error = Error::CreateFromNetdbError(EAI_SYSTEM);
    seterrno(previous_errno);

    EXPECT_EQ(error, Error::Code::kPermissionDenied);
    EXPECT_EQ(error.GetOsDependentErrorCode(), EACCES);
}

TEST(Error, NetdbErrorStringUsesNetdbFormatter)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that a netdb error is formatted using gai_strerror.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error = Error::CreateFromNetdbError(EAI_NONAME);
    const auto formatted_error = error.ToStringContainer(error);
    const auto* const expected_message = ::gai_strerror(EAI_NONAME);
    ASSERT_NE(expected_message, nullptr);
    const auto expected_size = std::min(std::strlen(expected_message), formatted_error.size() - 1U);

    EXPECT_EQ(std::string_view{formatted_error.data()}, std::string_view(expected_message, expected_size));
}

TEST(Error, ErrorsFromDifferentFormattersCompareUnequal)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that equal numeric codes from errno and netdb are distinct errors.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto netdb_error = Error::CreateFromNetdbError(EAI_NONAME);
    const auto errno_error = Error::createFromErrno(EAI_NONAME);
    EXPECT_NE(netdb_error, errno_error);
}

TEST(Error, CreateFromErrnoFlockSpecificOperationNotSupported)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that createFromErrnoFlockSpecific maps EOPNOTSUPP to kFdRefersToAnObject.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error1{Error::createFromErrnoFlockSpecific(EOPNOTSUPP)};
    EXPECT_EQ(error1, Error::Code::kFdRefersToAnObject);
}

TEST(Error, ErrorCodeConversion)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that createFromErrno maps all supported POSIX errno values to Error::Code.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    std::map<const std::int32_t, const Error::Code> error_code_map = {
        {EPERM, Error::Code::kOperationNotPermitted},
        {ENOENT, Error::Code::kNoSuchFileOrDirectory},
        {EINTR, Error::Code::kOperationWasInterruptedBySignal},
        {EIO, Error::Code::kInputOutput},
        {ENXIO, Error::Code::kNoSuchFileOrDirectory},
        {EBADF, Error::Code::kBadFileDescriptor},
        {EAGAIN, Error::Code::kResourceTemporarilyUnavailable},
        {ENOMEM, Error::Code::kNotEnoughSpace},
        {EACCES, Error::Code::kPermissionDenied},
        {EBUSY, Error::Code::kDeviceOrResourceBusy},
        {ENOTDIR, Error::Code::kNotADirectory},
        {EISDIR, Error::Code::kIsADirectory},
        {EINVAL, Error::Code::kInvalidArgument},
        {ENFILE, Error::Code::kTooManyOpenFilesInSystem},
        {EMFILE, Error::Code::kTooManyOpenFiles},
        {ENOSPC, Error::Code::kNoSpaceLeftOnDevice},
        {EROFS, Error::Code::kReadOnlyFileSystem},
        {ENAMETOOLONG, Error::Code::kFilenameTooLong},
        {ELOOP, Error::Code::kToManyLevelsOfSymbolicLinks},
        {EOVERFLOW, Error::Code::kValueTooLargeForDataType},
        {ENOTSUP, Error::Code::kOperationNotSupported},
        {EEXIST, Error::Code::kObjectExists},
        {ESRCH, Error::Code::kNoSuchProcess},
        {ENOSYS, Error::Code::kFileSystemDoesNotSupportTheOperation},
        {ENOLCK, Error::Code::kKernelOutOfMemoryForAllocatingLocks}};
    for (const auto& error : error_code_map)
    {
        EXPECT_EQ(Error::createFromErrno(error.first), error.second);
    }
}

}  // namespace
}  // namespace score::os
