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
#include "score/os/netdb.h"

#include "score/os/arpa_inet.h"
#include "score/os/netdb_error.h"
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <limits>
#include <string_view>
#include <thread>

namespace score::os::test
{

using namespace ::testing;

TEST(NetdbTest, InstanceShouldReturnSoleObject)
{
    Netdb& subject = Netdb::instance();
    Netdb& another_subject = Netdb::instance();
    std::atomic<Netdb*> subject_from_another_thread{nullptr};
    std::thread t{[&subject_from_another_thread]() noexcept {
        Netdb* subject_ptr = &Netdb::instance();
        subject_from_another_thread.store(subject_ptr);
    }};
    t.join();

    EXPECT_THAT(&subject, NotNull());
    EXPECT_EQ(&subject, &another_subject);
    EXPECT_EQ(&subject, subject_from_another_thread.load());
}

struct NetdbTestFixture : public Test
{
    void SetUp() override {}

    void CallGetNameInfoAndExtractResultWithPort80(const std::string& addr_str,
                                                   Netdb::NameFlag flag,
                                                   bool expect_success = true)
    {
        addr_.sin_family = AF_INET;
        addr_.sin_port = htons(80);  // Port 80 (HTTP)
        auto& inet = ArpaInet::instance();
        auto result = inet.InetPton(addr_str);
        ASSERT_TRUE(result.has_value());
        addr_.sin_addr = result.value();

        CallGetNameInfoAndExtractResult(&addr_, flag, expect_success);
    }

    void CallGetNameInfoAndExtractResult(sockaddr_in* addr, Netdb::NameFlag flag, bool expect_success = true)
    {
        result_ = subject_.getnameinfo(reinterpret_cast<sockaddr*>(addr),
                                       sizeof(*addr),
                                       host_buffer_.data(),
                                       static_cast<unsigned int>(host_buffer_.size()),
                                       service_buffer_.data(),
                                       static_cast<unsigned int>(service_buffer_.size()),
                                       flag);
        if (expect_success)
        {
            ASSERT_TRUE(result_.has_value());
            host_ = &host_buffer_.front();
            service_ = &service_buffer_.front();
        }
        else
        {
            ASSERT_FALSE(result_.has_value());
        }
    }

  public:
    Netdb& subject_ = Netdb::instance();
    sockaddr_in addr_;
    std::array<char, NI_MAXHOST> host_buffer_;
    std::array<char, NI_MAXSERV> service_buffer_;
    std::string_view host_;
    std::string_view service_;
    score::cpp::expected_blank<Error> result_;
};

TEST_F(NetdbTestFixture, ShouldReturnHostnameAndService)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that getnameinfo resolves the loopback IPv4 address and port 80 into expected host and "
                   "service names across name flags.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    addr_.sin_family = AF_INET;
    addr_.sin_port = htons(80);                  // Port 80 (HTTP)
    addr_.sin_addr.s_addr = htonl(0x7f000001u);  // 127.0.0.1

    constexpr std::string_view expected_host{
#if defined(__linux__)
        "localhost"
#elif defined(__QNX__)
        "127.0.0.1"
#endif
    };
    constexpr std::string_view expected_service{
#if defined(__linux__)
        "http"
#elif defined(__QNX__)
        "80"
#endif
    };
    constexpr std::string_view expected_service_numeric{"80"};

    CallGetNameInfoAndExtractResult(&addr_, Netdb::NameFlag{0});
    EXPECT_EQ(host_, expected_host);
    EXPECT_THAT(service_, AnyOf(Eq(expected_service), Eq(expected_service_numeric)));
    CallGetNameInfoAndExtractResult(&addr_, Netdb::NameFlag::kNodeNameOfDomain);
    EXPECT_EQ(host_, expected_host);
    EXPECT_THAT(service_, AnyOf(Eq(expected_service), Eq(expected_service_numeric)));
#if defined(__linux__)
    CallGetNameInfoAndExtractResult(&addr_, Netdb::NameFlag::kNameReq);
    EXPECT_EQ(host_, expected_host);
    EXPECT_THAT(service_, AnyOf(Eq(expected_service), Eq(expected_service_numeric)));
#elif defined(__QNX__)
    CallGetNameInfoAndExtractResult(&addr_, Netdb::NameFlag::kNameReq, false);
#endif
}

TEST_F(NetdbTestFixture, ShouldReturnNumbers)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that getnameinfo with numeric host and service flags returns the numeric IPv4 address "
                   "and port string.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    addr_.sin_family = AF_INET;
    addr_.sin_port = htons(80);                  // Port 80 (HTTP)
    addr_.sin_addr.s_addr = htonl(0x7f000001u);  // 127.0.0.1

    CallGetNameInfoAndExtractResult(&addr_, Netdb::NameFlag::kNumericHost | Netdb::NameFlag::kNumericService);
    EXPECT_EQ(host_, "127.0.0.1");
    EXPECT_EQ(service_, "80");
}

TEST_F(NetdbTestFixture, ShouldFailOnInvalidArguments)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that getnameinfo returns a failure result for an invalid address family, zero length, "
                   "and null buffers.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    addr_.sin_family = 223;                      // Invalid family
    addr_.sin_port = htons(80);                  // Port 80 (HTTP)
    addr_.sin_addr.s_addr = htonl(0x0a000001u);  // 10.0.0.1

    result_ = subject_.getnameinfo(
        reinterpret_cast<sockaddr*>(&addr_), 0U, nullptr, 0U, nullptr, 0U, Netdb::NameFlag::kNameReq);
    ASSERT_FALSE(result_.has_value());
}

TEST_F(NetdbTestFixture, ShouldReportGetnameinfoErrorCode)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that getnameinfo reports its EAI_FAMILY result rather than the current errno value.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    addr_.sin_family = 223;
    addr_.sin_port = htons(80);
    addr_.sin_addr.s_addr = htonl(0x7f000001u);
    const auto previous_errno = geterrno();
    seterrno(EACCES);

    result_ = subject_.getnameinfo(reinterpret_cast<sockaddr*>(&addr_),
                                   sizeof(addr_),
                                   host_buffer_.data(),
                                   static_cast<unsigned int>(host_buffer_.size()),
                                   service_buffer_.data(),
                                   static_cast<unsigned int>(service_buffer_.size()),
                                   Netdb::NameFlag{0});
    seterrno(previous_errno);
    ASSERT_FALSE(result_.has_value());
    EXPECT_EQ(result_.error(), Error::Code::kInvalidArgument);
    EXPECT_EQ(result_.error().GetOsDependentErrorCode(), EAI_FAMILY);
}

TEST(NetdbErrorTest, CreateErrorMapsNoName)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that CreateErrorFromNetdbResult maps EAI_NONAME without treating it as an errno value.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error = CreateErrorFromNetdbResult(EAI_NONAME);
    EXPECT_EQ(error, Error::Code::kNoSuchDeviceOrAddress);
    EXPECT_EQ(error.GetOsDependentErrorCode(), EAI_NONAME);
}

TEST(NetdbErrorTest, CreateErrorMapsCodes)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description", "Check that getnameinfo error codes map to OS-independent Error codes.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto expect_error_mapping = [](const std::int32_t netdb_result, const Error::Code expected_error) {
        const auto error = CreateErrorFromNetdbResult(netdb_result);
        EXPECT_EQ(error, expected_error);
        EXPECT_EQ(error.GetOsDependentErrorCode(), netdb_result);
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

TEST(NetdbErrorTest, CreateErrorSystemUsesErrno)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description", "Check that EAI_SYSTEM maps the current errno to the returned Error.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto previous_errno = geterrno();
    seterrno(EACCES);
    const auto error = CreateErrorFromNetdbResult(EAI_SYSTEM);
    seterrno(previous_errno);

    EXPECT_EQ(error, Error::Code::kPermissionDenied);
    EXPECT_EQ(error.GetOsDependentErrorCode(), EACCES);
}

TEST(NetdbErrorTest, ErrorStringUsesGaiStrerror)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description", "Check that a netdb error is formatted using gai_strerror.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto error = CreateErrorFromNetdbResult(EAI_NONAME);
    const auto formatted_error = error.ToStringContainer(error);
    const auto* const expected_message = ::gai_strerror(EAI_NONAME);
    ASSERT_NE(expected_message, nullptr);
    const auto expected_size = std::min(std::strlen(expected_message), formatted_error.size() - 1U);

    EXPECT_EQ(std::string_view{formatted_error.data()}, std::string_view(expected_message, expected_size));
}

TEST(NetdbErrorTest, NetdbAndErrnoErrorsWithEqualNumberCompareUnequal)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description", "Check that equal numeric codes from errno and netdb are distinct errors.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    const auto netdb_error = CreateErrorFromNetdbResult(EAI_NONAME);
    const auto errno_error = Error::createFromErrno(EAI_NONAME);
    EXPECT_NE(netdb_error, errno_error);
}

TEST_F(NetdbTestFixture, UdpResolveTest)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that getnameinfo with kDatagramService resolves UDP port 53 and returns numeric port 80 "
                   "for a TCP-only service.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    addr_.sin_family = AF_INET;
    addr_.sin_port = htons(53);                  // Port 53 (DNS)
    addr_.sin_addr.s_addr = htonl(0x7f000001u);  // 127.0.0.1

    constexpr std::string_view expected_host{
#if defined(__linux__)
        "localhost"
#elif defined(__QNX__)
        "127.0.0.1"
#endif
    };
    constexpr std::string_view expected_service{
#if defined(__linux__)
        "domain"
#elif defined(__QNX__)
        "53"
#endif
    };
    constexpr std::string_view expected_service_numeric{"53"};

    CallGetNameInfoAndExtractResult(&addr_, Netdb::NameFlag::kDatagramService | Netdb::NameFlag::kNumericHost);
    EXPECT_EQ(host_, "127.0.0.1");
    EXPECT_THAT(service_, AnyOf(Eq(expected_service), Eq(expected_service_numeric)));

    CallGetNameInfoAndExtractResultWithPort80("127.0.0.1", Netdb::NameFlag::kDatagramService);
    EXPECT_EQ(host_, expected_host);
    EXPECT_EQ(service_, "80");  // http is based on TCP
}

}  // namespace score::os::test
