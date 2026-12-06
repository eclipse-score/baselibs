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
#include "score/os/socket.h"

#include "score/os/unistd.h"
#include "score/os/version.h"
#include "score/scope_exit/scope_exit.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <limits>
#include <thread>

#include "score/latch.hpp"

namespace score
{
namespace os
{
namespace
{

using namespace ::testing;
constexpr std::uint16_t kDefaultPortForTesting{61012U};
constexpr std::string_view kDefaultAddrForTesting{"127.0.0.1"};
constexpr std::string_view kTextForTesting{"Hello, BMW!"};
constexpr int kPendingConnectionTimeoutMs{2000};

TEST(MessageFlag, IsDefaultConstructedWithSameValueAsNone)
{
    ASSERT_THAT(Socket::MessageFlag{}, ::testing::Eq(Socket::MessageFlag::kNone));
}

TEST(Domain, IsDefaultConstructedWithSameValueAsInvalid)
{
    // Enum class can be default initialized, and it would be initialized to 0
    // We want people to take a conscious decision on what domain to use, that is
    // why an Invalid value is added that is the same if it would be default constructed
    ASSERT_THAT(Socket::Domain{}, ::testing::Eq(Socket::Domain::kInvalid));
}

struct SocketTestFixture : public Test
{
  public:
    void TearDown() override
    {
        if (server_fd_ != -1)
        {
            unistd_.close(server_fd_);
        }
        if (client_fd_ != -1)
        {
            unistd_.close(client_fd_);
        }
        if (accepted_fd_ != -1)
        {
            unistd_.close(accepted_fd_);
        }
    }

    void TestSocket(Socket::Domain domain = Socket::Domain::kIPv4, std::int32_t type = SOCK_STREAM)
    {
        auto result = instance_.socket(domain, type, 0);
        ASSERT_TRUE(result.has_value());
        server_fd_ = result.value();
        EXPECT_GT(server_fd_, 0);
    }

    void InitAddr(std::string_view addr = std::string_view{}, std::uint16_t port = 0)
    {
        addr_.sin_family = AF_INET;
        addr_.sin_port = htons(port);
        if (addr.empty())
        {
            addr_.sin_addr.s_addr = INADDR_ANY;
        }
        else
        {
            inet_pton(AF_INET, addr.data(), &addr_.sin_addr);
        }
    }

    void TestBind(bool expect_succeed = true)
    {
        auto bind_result = instance_.bind(server_fd_, reinterpret_cast<sockaddr*>(&addr_), sizeof(sockaddr_in));
        ASSERT_EQ(bind_result.has_value(), expect_succeed);
        socklen_t addr_len{sizeof(addr_)};
        getsockname(server_fd_, reinterpret_cast<sockaddr*>(&addr_), &addr_len);
    }

    void TestListen(bool expect_succeed = true)
    {
        auto listen_result = instance_.listen(server_fd_, 2);
        ASSERT_EQ(listen_result.has_value(), expect_succeed);
    }

    void TestClientSocket(Socket::Domain domain = Socket::Domain::kIPv4, int type = SOCK_STREAM)
    {
        auto result = instance_.socket(domain, type, 0);
        ASSERT_TRUE(result.has_value());
        client_fd_ = result.value();
        EXPECT_GT(client_fd_, 0);
    }

    void InitServerAddr(std::string_view addr = kDefaultAddrForTesting, std::uint16_t port = 0)
    {
        server_addr_.sin_family = AF_INET;
        if (port == 0)
        {
            server_addr_.sin_port = addr_.sin_port;
        }
        else
        {
            server_addr_.sin_port = htons(port);
        }
        inet_pton(AF_INET, addr.data(), &server_addr_.sin_addr);
    }

    void TestConnect(bool expect_success = true)
    {
        auto connect_result =
            instance_.connect(client_fd_, reinterpret_cast<sockaddr*>(&server_addr_), sizeof(sockaddr_in));
        ASSERT_EQ(connect_result.has_value(), expect_success);
    }

    void TestAccept(bool expect_success = true)
    {
        unsigned int sock_size = sizeof(sockaddr_in);
        auto accept_result = instance_.accept(server_fd_, reinterpret_cast<sockaddr*>(&client_addr_), &sock_size);
        ASSERT_EQ(accept_result.has_value(), expect_success);
        if (expect_success)
        {
            accepted_fd_ = accept_result.value();
            EXPECT_GT(accepted_fd_, 0);
        }
    }

    void MakeServerSocketNonBlocking()
    {
        const int flags{::fcntl(server_fd_, F_GETFL)};
        ASSERT_NE(flags, -1);
        ASSERT_NE(::fcntl(server_fd_, F_SETFL, flags | O_NONBLOCK), -1);
    }

    // Waits until a connection is pending on the listening socket.
    // A non-blocking accept() fails with EAGAIN until the connection is queued.
    // This can still happen after connect() has returned on the client side.
    void WaitForPendingConnection()
    {
        pollfd listener{server_fd_, POLLIN, 0};
        ASSERT_EQ(::poll(&listener, 1U, kPendingConnectionTimeoutMs), 1) << "No connection is pending";
    }

    void CreateServerAndClientSockets(int32_t type = SOCK_STREAM)
    {
        TestSocket(Socket::Domain::kIPv4, type);
        InitAddr();
        TestBind();
        TestListen();

        TestClientSocket(Socket::Domain::kIPv4, type);
        InitServerAddr();
        TestConnect();

        TestAccept();
    }

    sockaddr_in addr_{};
    sockaddr_in server_addr_{};
    sockaddr_in client_addr_{};
    int server_fd_{-1};
    int client_fd_{-1};
    int accepted_fd_{-1};
    Socket& instance_{Socket::instance()};
    Unistd& unistd_{Unistd::instance()};
    std::array<std::int8_t, 128> recvbuf_{0};
    std::vector<std::int8_t> msg_{kTextForTesting.begin(), kTextForTesting.end()};
};

TEST_F(SocketTestFixture, SocketShouldSucceedOnValidInput)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description", "Check that socket creates an IPv4 stream socket and returns a positive descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    TestSocket();
}

TEST_F(SocketTestFixture, SocketShouldFailOnInvalidInput)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that socket returns an error when invoked with an unsupported protocol value.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    auto result = instance_.socket(Socket::Domain::kIPv4, SOCK_SEQPACKET, std::numeric_limits<std::int32_t>::max());
    ASSERT_FALSE(result.has_value());
#if defined(__linux__)
    EXPECT_EQ(result.error(), Error::createFromErrno(EINVAL));
#endif
}

TEST_F(SocketTestFixture, BindShouldSucceed)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that bind succeeds when binding a valid IPv4 stream socket to an ephemeral address.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    TestSocket();
    InitAddr();
    TestBind();
}

TEST_F(SocketTestFixture, BindWithInvalidAddrShouldFail)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that bind returns a failure result when binding a socket to an unavailable local IPv4 "
                   "address.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    TestSocket();
    InitAddr(std::string_view{"10.0.0.1"}, 65535U);
    bool expect_succeed = false;
    TestBind(expect_succeed);
}

TEST_F(SocketTestFixture, BindWithInvalidSocketFdShouldFail)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that bind returns a failure result when called with an invalid socket file descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    InitAddr();
    bool expect_succeed = false;
    TestBind(expect_succeed);
}

TEST_F(SocketTestFixture, ListenShouldSucceed)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description", "Check that listen succeeds on a bound IPv4 stream socket.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    TestSocket();
    InitAddr();
    TestBind();
    TestListen();
}

TEST_F(SocketTestFixture, ListenShouldFailOnInvalidSocketFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that listen returns a failure result when called with an invalid socket file descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    InitAddr();
    bool expect_succeed = false;
    TestListen(expect_succeed);
}

TEST_F(SocketTestFixture, TestAcceptAndConnect)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that connect establishes a connection to a listening IPv4 socket and accept returns a "
                   "valid client descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    CreateServerAndClientSockets();
}

TEST_F(SocketTestFixture, AcceptedSocketHasCloseOnExecSet)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__accepted_socket_close_on_exec");
    RecordProperty(
        "Description",
        "An accepted socket has close-on-exec set, so it is not inherited by processes created via execve()");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // Given a connected client
    // When the server accepts the connection
    CreateServerAndClientSockets();

    // Then the accepted socket has close-on-exec set
    ASSERT_NE(accepted_fd_, -1);
    const int flags{::fcntl(accepted_fd_, F_GETFD)};
    ASSERT_NE(flags, -1);
    EXPECT_NE(flags & FD_CLOEXEC, 0);
}

TEST_F(SocketTestFixture, AcceptedSocketHasSameBlockingModeAsPlainAccept)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__accept_blocking_mode");
    RecordProperty("Description",
                   "Accepting with close-on-exec does not change the O_NONBLOCK state of the accepted socket: it is "
                   "the same as with a plain accept(). On QNX it is taken from the listening socket, on Linux it "
                   "is never taken from it");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // Given a non-blocking listening socket with a connected client
    ASSERT_NO_FATAL_FAILURE(TestSocket());
    InitAddr();
    ASSERT_NO_FATAL_FAILURE(TestBind());
    ASSERT_NO_FATAL_FAILURE(TestListen());
    ASSERT_NO_FATAL_FAILURE(MakeServerSocketNonBlocking());
    ASSERT_NO_FATAL_FAILURE(TestClientSocket());
    InitServerAddr();
    ASSERT_NO_FATAL_FAILURE(TestConnect());
    ASSERT_NO_FATAL_FAILURE(WaitForPendingConnection());

    // When the server accepts the connection
    ASSERT_NO_FATAL_FAILURE(TestAccept());

    // Then the accepted socket is non-blocking on QNX and blocking on Linux
    ASSERT_NE(accepted_fd_, -1);
    const int accepted_flags{::fcntl(accepted_fd_, F_GETFL)};
    ASSERT_NE(accepted_flags, -1);
#ifdef __QNX__
    EXPECT_NE(accepted_flags & O_NONBLOCK, 0);
#else
    EXPECT_EQ(accepted_flags & O_NONBLOCK, 0);
#endif

    // And a plain accept() on the same listening socket gives the same O_NONBLOCK state
    const int second_client_fd{::socket(AF_INET, SOCK_STREAM, 0)};
    ASSERT_NE(second_client_fd, -1);
    score::utils::ScopeExit<> close_second_client{[this, second_client_fd]() noexcept {
        unistd_.close(second_client_fd);
    }};
    ASSERT_EQ(::connect(second_client_fd, reinterpret_cast<sockaddr*>(&server_addr_), sizeof(sockaddr_in)), 0);
    ASSERT_NO_FATAL_FAILURE(WaitForPendingConnection());
    // NOLINTNEXTLINE(score-banned-function): Socket::accept() is compared with the C library function.
    const int plain_accepted_fd{::accept(server_fd_, nullptr, nullptr)};
    ASSERT_NE(plain_accepted_fd, -1) << "accept() failed: " << std::strerror(errno);
    score::utils::ScopeExit<> close_plain_accepted{[this, plain_accepted_fd]() noexcept {
        unistd_.close(plain_accepted_fd);
    }};
    const int plain_accepted_flags{::fcntl(plain_accepted_fd, F_GETFL)};
    ASSERT_NE(plain_accepted_flags, -1);
    EXPECT_EQ(plain_accepted_flags & O_NONBLOCK, accepted_flags & O_NONBLOCK);
}

TEST_F(SocketTestFixture, AcceptOnSocketThatIsNotListeningReturnsInvalidArgument)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that accept() on a bound socket that is not listening returns EINVAL, the error of the OS.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");

    // Given a valid socket that is bound but not listening
    ASSERT_NO_FATAL_FAILURE(TestSocket());
    InitAddr();
    ASSERT_NO_FATAL_FAILURE(TestBind());

    // When accepting a connection on it
    const auto accept_result{instance_.accept(server_fd_, nullptr, nullptr)};

    // Then the error of the OS is returned
    ASSERT_FALSE(accept_result.has_value());
    EXPECT_EQ(accept_result.error(), Error::createFromErrno(EINVAL));
}

TEST_F(SocketTestFixture, ConnectToInvalidAddressShouldFail)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that connect returns a failure result when connecting a stream socket to a broadcast "
                   "address.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    TestClientSocket();
    InitServerAddr("255.255.255.255", kDefaultPortForTesting);
    TestConnect(false);
}

struct SocketTestSetSockOptFixture : public SocketTestFixture, public ::testing::WithParamInterface<std::int32_t>
{
};
INSTANTIATE_TEST_SUITE_P(SocketOptions,
                         SocketTestSetSockOptFixture,
                         ::testing::Values(SO_REUSEADDR, SO_KEEPALIVE, SO_REUSEPORT));
TEST_P(SocketTestSetSockOptFixture, SetAndGetOption)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that setsockopt enables a socket option and getsockopt reads back the enabled value and "
                   "option length.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    std::int32_t optval{1};
    socklen_t optlen{sizeof(optval)};
    std::int32_t option = GetParam();
    TestSocket();

    auto result = instance_.setsockopt(server_fd_, SOL_SOCKET, option, &optval, optlen);
    ASSERT_TRUE(result.has_value());

    std::int32_t retrieved_optval{0};
    result = instance_.getsockopt(server_fd_, SOL_SOCKET, option, &retrieved_optval, &optlen);
    ASSERT_TRUE(result.has_value());

    EXPECT_GT(retrieved_optval, 0);
    EXPECT_EQ(optlen, sizeof(optval));
}

TEST_P(SocketTestSetSockOptFixture, TurnOffFlag)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description", "Check that setsockopt clears a socket option flag and getsockopt reads back zero.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    std::int32_t optval{0};
    socklen_t optlen{sizeof(optval)};
    std::int32_t option{GetParam()};
    TestSocket();

    auto result = instance_.setsockopt(server_fd_, SOL_SOCKET, option, &optval, optlen);
    ASSERT_TRUE(result.has_value());

    std::int32_t retrieved_optval{0};
    result = instance_.getsockopt(server_fd_, SOL_SOCKET, option, &retrieved_optval, &optlen);
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(retrieved_optval, 0);
    EXPECT_EQ(optlen, sizeof(optval));
}

TEST_F(SocketTestFixture, SetInvalidOption)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that setsockopt returns a failure result when given an invalid option identifier.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    TestSocket();
    std::int32_t optval{1};
    socklen_t optlen{sizeof(optval)};
    std::int32_t invalid_opt{-1};
    auto result = instance_.setsockopt(server_fd_, SOL_SOCKET, invalid_opt, &optval, optlen);
    ASSERT_FALSE(result.has_value());
}

TEST_F(SocketTestFixture, GetOptionInsufficientBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that getsockopt returns a failure result when called with an insufficient buffer length "
                   "and uninitialized socket descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    std::int32_t retrieved_optval{0};
    socklen_t optlen{1U};
    auto result = instance_.getsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &retrieved_optval, &optlen);
    ASSERT_FALSE(result.has_value());
}

TEST_F(SocketTestFixture, TestSendAndRecv)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that send transmits data over a connected stream socket and recv receives the matching "
                   "byte count and payload.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    CreateServerAndClientSockets();

    auto result = instance_.send(client_fd_, msg_.data(), msg_.size(), Socket::MessageFlag::kNone);
    ASSERT_TRUE(result.has_value()) << "Failed to call ::send(): " << strerror(errno);
    EXPECT_EQ(result.value(), msg_.size());

    result = instance_.recv(accepted_fd_, recvbuf_.data(), sizeof(recvbuf_), Socket::MessageFlag::kNone);
    ASSERT_TRUE(result.has_value()) << "Failed to call ::recv(): " << strerror(errno);
    EXPECT_EQ(result.value(), msg_.size());
    EXPECT_EQ(std::string_view(reinterpret_cast<const char*>(recvbuf_.data()), msg_.size()), kTextForTesting);
}

TEST_F(SocketTestFixture, TestSendToClosedConnection)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that send returns a failure result when called on a closed socket descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    CreateServerAndClientSockets();
    unistd_.close(client_fd_);

    auto result = instance_.send(client_fd_, msg_.data(), msg_.size(), Socket::MessageFlag::kNone);
    ASSERT_FALSE(result.has_value());
}

TEST_F(SocketTestFixture, TestRecvFromClosedConnection)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that recv returns a failure result when called on a closed socket descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    CreateServerAndClientSockets();
    unistd_.close(accepted_fd_);

    auto result = instance_.recv(accepted_fd_, recvbuf_.data(), sizeof(recvbuf_), Socket::MessageFlag::kNone);
    ASSERT_FALSE(result.has_value());
}

TEST_F(SocketTestFixture, TestSendToAndRecvFrom)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that sendto transmits a datagram to a bound UDP socket and recvfrom receives the "
                   "matching payload.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    TestSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitAddr();
    TestBind();

    TestClientSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitServerAddr();
    auto send_result = instance_.sendto(client_fd_,
                                        msg_.data(),
                                        msg_.size(),
                                        Socket::MessageFlag::kNone,
                                        reinterpret_cast<sockaddr*>(&server_addr_),
                                        sizeof(server_addr_));
    ASSERT_TRUE(send_result.has_value());
    EXPECT_EQ(send_result.value(), msg_.size());

    sockaddr_in sender_addr{};
    socklen_t sender_addr_len{sizeof(sender_addr)};
    auto receive_result = instance_.recvfrom(server_fd_,
                                             recvbuf_.data(),
                                             sizeof(recvbuf_),
                                             Socket::MessageFlag::kNone,
                                             reinterpret_cast<sockaddr*>(&sender_addr),
                                             &sender_addr_len);
    ASSERT_TRUE(receive_result.has_value());
    EXPECT_EQ(receive_result.value(), msg_.size());
    EXPECT_EQ(std::string_view(reinterpret_cast<const char*>(recvbuf_.data()), msg_.size()), kTextForTesting);
}

TEST_F(SocketTestFixture, TestSendZeroLengthData)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that sendto succeeds and reports zero bytes sent when transmitting a zero-length datagram.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    TestSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitAddr();
    TestBind();

    TestClientSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitServerAddr();
    auto send_result = instance_.sendto(client_fd_,
                                        msg_.data(),
                                        0U,
                                        Socket::MessageFlag::kNone,
                                        reinterpret_cast<sockaddr*>(&server_addr_),
                                        sizeof(server_addr_));
    ASSERT_TRUE(send_result.has_value());
    EXPECT_EQ(send_result.value(), 0);
}

TEST_F(SocketTestFixture, RecvFromZeroLengthBuffer)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that recvfrom succeeds and returns zero bytes when given a zero-length receive buffer.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    TestSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitAddr();
    TestBind();

    TestClientSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitServerAddr();
    auto send_result = instance_.sendto(client_fd_,
                                        msg_.data(),
                                        msg_.size(),
                                        Socket::MessageFlag::kNone,
                                        reinterpret_cast<sockaddr*>(&server_addr_),
                                        sizeof(server_addr_));
    ASSERT_TRUE(send_result.has_value());
    EXPECT_EQ(send_result.value(), msg_.size());

    sockaddr_in sender_addr{};
    socklen_t sender_addr_len{sizeof(sender_addr)};
    auto receive_result = instance_.recvfrom(server_fd_,
                                             recvbuf_.data(),
                                             0,
                                             Socket::MessageFlag::kNone,
                                             reinterpret_cast<sockaddr*>(&sender_addr),
                                             &sender_addr_len);
    ASSERT_TRUE(receive_result.has_value());
    EXPECT_EQ(receive_result.value(), 0);
}

TEST_F(SocketTestFixture, RecvFromClosedSocket)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that recvfrom returns a failure result when called on a closed socket descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    TestSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitAddr();
    TestBind();

    TestClientSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitServerAddr();
    auto send_result = instance_.sendto(client_fd_,
                                        msg_.data(),
                                        msg_.size(),
                                        Socket::MessageFlag::kNone,
                                        reinterpret_cast<sockaddr*>(&server_addr_),
                                        sizeof(server_addr_));
    ASSERT_TRUE(send_result.has_value());
    EXPECT_EQ(send_result.value(), msg_.size());

    unistd_.close(server_fd_);
    sockaddr_in sender_addr{};
    socklen_t sender_addr_len{sizeof(sender_addr)};
    auto receive_result = instance_.recvfrom(server_fd_,
                                             recvbuf_.data(),
                                             0,
                                             Socket::MessageFlag::kNone,
                                             reinterpret_cast<sockaddr*>(&sender_addr),
                                             &sender_addr_len);
    ASSERT_FALSE(receive_result.has_value());
}

TEST_F(SocketTestFixture, SendToInvalidFd)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that sendto returns a failure result when called with an invalid socket file descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    const auto INVALID_FD = -1;
    TestClientSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitServerAddr("255.255.255.255", kDefaultPortForTesting);
    auto send_result = instance_.sendto(INVALID_FD,
                                        msg_.data(),
                                        msg_.size(),
                                        Socket::MessageFlag::kNone,
                                        reinterpret_cast<sockaddr*>(&server_addr_),
                                        sizeof(server_addr_));
    ASSERT_FALSE(send_result.has_value());
}

TEST_F(SocketTestFixture, TestSendMsgAndRecvMsg)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that sendmsg sends a message vector over a stream socket and recvmsg receives the "
                   "matching byte count.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    CreateServerAndClientSockets();

    msghdr msg_to_send{};
    iovec iov_to_send{};
    iov_to_send.iov_base = msg_.data();
    iov_to_send.iov_len = msg_.size();
    msg_to_send.msg_iov = &iov_to_send;
    msg_to_send.msg_iovlen = 1;

    auto result = instance_.sendmsg(client_fd_, &msg_to_send, Socket::MessageFlag::kNone);
    ASSERT_TRUE(result.has_value()) << "Failed to call ::sendmsg(): " << strerror(errno);
    EXPECT_EQ(result.value(), msg_.size());

    msghdr msg{};
    iovec iov{};
    iov.iov_base = recvbuf_.data();
    iov.iov_len = recvbuf_.size();
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;

    result = instance_.recvmsg(accepted_fd_, &msg, Socket::MessageFlag::kNone);
    ASSERT_TRUE(result.has_value()) << "Failed to call ::recvmsg(): " << strerror(errno);
    EXPECT_EQ(result.value(), msg_.size());
}

TEST_F(SocketTestFixture, TestSendMsgToClosedConnection)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that sendmsg returns a failure result when called on a closed socket descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    CreateServerAndClientSockets();
    unistd_.close(client_fd_);

    msghdr msg{};
    iovec iov{};
    iov.iov_base = msg_.data();
    iov.iov_len = msg_.size();
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;

    auto result = instance_.sendmsg(client_fd_, &msg, Socket::MessageFlag::kNone);
    ASSERT_FALSE(result.has_value());
}

TEST_F(SocketTestFixture, TestSendmmsgToClosedConnection)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that sendmmsg returns a failure result when called on a closed socket descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    CreateServerAndClientSockets();
    unistd_.close(client_fd_);

    iovec iov{};
    iov.iov_base = msg_.data();
    iov.iov_len = msg_.size();
    std::array<mmsghdr, 1> msgvec{{{{}, 0}}};
    msgvec[0].msg_hdr.msg_iov = &iov;
    msgvec[0].msg_hdr.msg_iovlen = 1;

    auto result = instance_.sendmmsg(client_fd_, msgvec.data(), 1, Socket::MessageFlag::kNone);
    ASSERT_FALSE(result.has_value());
}

TEST_F(SocketTestFixture, TestRecvMsgFromClosedSocket)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that recvmsg returns a failure result when called on a closed socket descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    CreateServerAndClientSockets();
    unistd_.close(accepted_fd_);

    msghdr msg{};
    iovec iov{};
    iov.iov_base = recvbuf_.data();
    iov.iov_len = recvbuf_.size();
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;

    auto result = instance_.recvmsg(accepted_fd_, &msg, Socket::MessageFlag::kNone);
    ASSERT_FALSE(result.has_value());
}

TEST_F(SocketTestFixture, TestRecvMmsgFromClosedSocket)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that recvmmsg returns a failure result when called on a closed socket descriptor.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    CreateServerAndClientSockets();
    unistd_.close(accepted_fd_);

    iovec iov{};
    iov.iov_base = recvbuf_.data();
    iov.iov_len = recvbuf_.size();
    std::array<mmsghdr, 1> msgvec{{{{}, 0}}};
    msgvec[0].msg_hdr.msg_iov = &iov;
    msgvec[0].msg_hdr.msg_iovlen = 1;

    auto result = instance_.recvmmsg(accepted_fd_, msgvec.data(), 1, Socket::MessageFlag::kNone, nullptr);
    ASSERT_FALSE(result.has_value());
}

struct SocketTypeTestFixture : public SocketTestFixture, public ::testing::WithParamInterface<Socket::Domain>
{
};
INSTANTIATE_TEST_SUITE_P(SocketDomains,
                         SocketTypeTestFixture,
                         ::testing::Values(Socket::Domain::kIPv4, Socket::Domain::kIPv6, Socket::Domain::kUnix));
TEST_P(SocketTypeTestFixture, CreateSocket)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description", "Check that socket creates a valid stream socket for IPv4, IPv6, and Unix domains.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    TestSocket(GetParam());
}

TEST_F(SocketTestFixture, CreateAfRouteSocketShouldFail)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that socket returns a failure result when creating a stream socket in the AF_ROUTE domain.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    // QNX does not support AF_ROUTE
    auto result = instance_.socket(Socket::Domain::kRoute, SOCK_STREAM, 0);
    ASSERT_FALSE(result.has_value());
}

void* global_instance_{nullptr};
TEST_F(SocketTestFixture, CreateSocketWithInvalidDomain)
{
    global_instance_ = this;
    std::set_terminate([]() {
        SocketTestFixture_CreateSocketWithInvalidDomain_Test* ptr =
            reinterpret_cast<SocketTestFixture_CreateSocketWithInvalidDomain_Test*>(global_instance_);
        ptr->~SocketTestFixture_CreateSocketWithInvalidDomain_Test();
        std::exit(1);
    });
    EXPECT_DEATH(instance_.socket(Socket::Domain::kInvalid, SOCK_STREAM, 0), ".*");
}

TEST_F(SocketTestFixture, CreateSocketWithDefaultDomain)
{
    global_instance_ = this;
    std::set_terminate([]() {
        SocketTestFixture_CreateSocketWithDefaultDomain_Test* ptr =
            reinterpret_cast<SocketTestFixture_CreateSocketWithDefaultDomain_Test*>(global_instance_);
        ptr->~SocketTestFixture_CreateSocketWithDefaultDomain_Test();
        std::exit(1);
    });
    EXPECT_DEATH(instance_.socket(Socket::Domain{876}, SOCK_STREAM, 0), ".*");
}

struct SocketTestFlagFixture : public SocketTestFixture, public ::testing::WithParamInterface<Socket::MessageFlag>
{
};
INSTANTIATE_TEST_SUITE_P(SocketFlags,
                         SocketTestFlagFixture,
                         ::testing::Values(Socket::MessageFlag::kPeek,
                                           Socket::MessageFlag::kWaitAll,
                                           Socket::MessageFlag::kOutOfBand,
                                           Socket::MessageFlag::kDONTUseGateway,
                                           Socket::MessageFlag::kNoSignal,
                                           Socket::MessageFlag::kTerminateRecord,
                                           Socket::MessageFlag::kWaitForOne));

TEST_P(SocketTestFlagFixture, TestSendWithFlags)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that send converts supported Socket::MessageFlag values and transmits the full message "
                   "over a stream socket.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    CreateServerAndClientSockets();

    auto flag = GetParam();
    auto result = instance_.send(client_fd_, msg_.data(), msg_.size(), flag);
#if defined(SPP_OS_QNX8)
    // MSG_EOR (kTerminateRecord) is only supported with SOCK_SEQPACKET on QNX 8
    // (FreeBSD-based io-sock), not with SOCK_STREAM - so expect failure and return early
    if (flag == Socket::MessageFlag::kTerminateRecord)
    {
        ASSERT_FALSE(result.has_value()) << "MSG_EOR should not be supported with SOCK_STREAM on QNX 8";
        return;
    }
#endif
    ASSERT_TRUE(result.has_value()) << "Failed to call ::send(): " << strerror(errno);
    EXPECT_EQ(result.value(), msg_.size());
}

TEST_F(SocketTestFixture, TestSendmmsgAndRecvmmsg)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that sendmmsg sends a batch of three UDP datagrams and recvmmsg receives all three with "
                   "matching payloads.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    TestSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitAddr();
    TestBind();
    TestClientSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitServerAddr();

    constexpr size_t num_messages = 3;
    std::array<std::string, num_messages> messages{{"Hello", "World", "BMW!"}};

    std::array<mmsghdr, num_messages> msgs{};
    std::array<iovec, num_messages> iov{};
    for (size_t i = 0; i < num_messages; ++i)
    {
        iov[i].iov_base = reinterpret_cast<void*>(messages[i].data());
        iov[i].iov_len = messages[i].size();

        msgs[i].msg_hdr.msg_name = &server_addr_;
        msgs[i].msg_hdr.msg_namelen = sizeof(server_addr_);
        msgs[i].msg_hdr.msg_iov = &iov[i];
        msgs[i].msg_hdr.msg_iovlen = 1;
        msgs[i].msg_hdr.msg_control = nullptr;
        msgs[i].msg_hdr.msg_controllen = 0;
        msgs[i].msg_hdr.msg_flags = 0;
    }

    // Send messages
    auto send_result = instance_.sendmmsg(client_fd_, msgs.data(), num_messages, Socket::MessageFlag::kNone);
    ASSERT_TRUE(send_result.has_value()) << "Failed to send messages: " << send_result.error().ToString();
    ASSERT_EQ(send_result.value(), num_messages);

    struct mmsghdr recv_msgs[num_messages];
    struct iovec recv_iov[num_messages];
    char recv_buffers[num_messages][1024];
    for (size_t i = 0; i < num_messages; ++i)
    {
        recv_iov[i].iov_base = recv_buffers[i];
        recv_iov[i].iov_len = sizeof(recv_buffers[i]);

        recv_msgs[i].msg_hdr.msg_name = nullptr;
        recv_msgs[i].msg_hdr.msg_namelen = 0;
        recv_msgs[i].msg_hdr.msg_iov = &recv_iov[i];
        recv_msgs[i].msg_hdr.msg_iovlen = 1;
        recv_msgs[i].msg_hdr.msg_control = nullptr;
        recv_msgs[i].msg_hdr.msg_controllen = 0;
        recv_msgs[i].msg_hdr.msg_flags = 0;
    }

    auto recv_result = instance_.recvmmsg(server_fd_, recv_msgs, num_messages, Socket::MessageFlag::kNone, nullptr);
    ASSERT_TRUE(recv_result.has_value()) << "Failed to receive messages: " << recv_result.error().ToString();
    ASSERT_EQ(recv_result.value(), num_messages);
    for (size_t i = 0; i < num_messages; ++i)
    {
        std::string received_message(recv_buffers[i], static_cast<size_t>(recv_msgs[i].msg_len));
        EXPECT_EQ(received_message, messages[i]);
    }
}

// Test sending zero messages
TEST_F(SocketTestFixture, SendZeroMessages)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_operation_delegation");
    RecordProperty("Description",
                   "Check that sendmmsg delegates a zero-message batch to the OS and propagates the platform result.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    TestClientSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitServerAddr();
    struct mmsghdr msgs[1];
    auto send_result = instance_.sendmmsg(client_fd_, msgs, 0, Socket::MessageFlag::kNone);
#if defined(SPP_OS_QNX8)
    // sendmmsg with vlen=0 is not supported on QNX 8
    EXPECT_FALSE(send_result.has_value()) << "sendmmsg with zero messages should fail on QNX 8";
#else
    EXPECT_TRUE(send_result.has_value()) << "sendmmsg failed to send zero messages";
#endif
}

// Test receiving zero messages
TEST_F(SocketTestFixture, ReceiveZeroMessages)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that recvmmsg propagates the OS result for a zero-length message vector, reporting failure "
                   "on Linux.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "boundary-values");

    TestSocket(Socket::Domain::kIPv4, SOCK_DGRAM);
    InitAddr();
    TestBind();
    struct mmsghdr recv_msgs[1];
    auto recv_result = instance_.recvmmsg(accepted_fd_, recv_msgs, 0, Socket::MessageFlag::kNone, nullptr);
#if defined(__linux__)
    EXPECT_FALSE(recv_result.has_value()) << "recvmmsg should not receive zero messages in Linux";
#elif defined(__QNX__)
    EXPECT_TRUE(recv_result.has_value()) << "recvmmsg should receive zero messages in QNX";
#endif
}

TEST_F(SocketTestFixture, TestAcceptFailure)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__qm_error_reporting");
    RecordProperty("Description",
                   "Check that accept returns a failure result when called on a closed listening socket.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    CreateServerAndClientSockets();
    unistd_.close(server_fd_);

    unsigned int sock_size = sizeof(sockaddr_in) - 4;
    auto accept_result = instance_.accept(server_fd_, reinterpret_cast<sockaddr*>(&client_addr_), &sock_size);
    server_fd_ = -1;
    ASSERT_FALSE(accept_result.has_value());
    EXPECT_EQ(accept_result.error(), Error::createFromErrno(EBADF));
}

}  // namespace
}  // namespace os
}  // namespace score
