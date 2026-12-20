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

const char* DomainErrorString(const std::int32_t) noexcept
{
    return "domain error";
}

const char* OtherDomainErrorString(const std::int32_t) noexcept
{
    return "this description is longer than the 31 characters that fit the container";
}

TEST(Error, CreateFromDomainErrorKeepsCodes)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that CreateFromDomainError retains the OS-independent and OS-dependent error codes.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error = Error::CreateFromDomainError(Error::Code::kNoSuchDeviceOrAddress, 1234, &DomainErrorString);
    EXPECT_EQ(error, Error::Code::kNoSuchDeviceOrAddress);
    EXPECT_EQ(error.GetOsDependentErrorCode(), 1234);
}

TEST(Error, DomainErrorStringUsesErrorStringFunction)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that an error of another domain is described by its error string function and that a "
                   "long description is truncated to the container size.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error = Error::CreateFromDomainError(Error::Code::kUnexpected, 1, &DomainErrorString);
    EXPECT_EQ(std::string_view{error.ToStringContainer(error).data()}, "domain error");

    const auto long_error = Error::CreateFromDomainError(Error::Code::kUnexpected, 1, &OtherDomainErrorString);
    const auto formatted_error = long_error.ToStringContainer(long_error);
    EXPECT_EQ(std::string_view{formatted_error.data()},
              std::string_view{OtherDomainErrorString(1)}.substr(0U, formatted_error.size() - 1U));
}

TEST(Error, ErrorsFromDifferentDomainsCompareUnequal)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description",
                   "Check that equal numeric codes from different error domains are distinct errors, while errors "
                   "of the same domain and code are equal.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto domain_error = Error::CreateFromDomainError(Error::Code::kInvalidArgument, EINVAL, &DomainErrorString);
    const auto same_domain_error =
        Error::CreateFromDomainError(Error::Code::kInvalidArgument, EINVAL, &DomainErrorString);
    const auto other_domain_error =
        Error::CreateFromDomainError(Error::Code::kInvalidArgument, EINVAL, &OtherDomainErrorString);
    const auto errno_error = Error::createFromErrno(EINVAL);

    EXPECT_EQ(domain_error, same_domain_error);
    EXPECT_NE(domain_error, other_domain_error);
    EXPECT_NE(domain_error, errno_error);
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
