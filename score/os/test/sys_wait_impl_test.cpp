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
#include "score/os/sys_wait_impl.h"
#include "gtest/gtest.h"
#include "score/os/sys_wait.h"
#include <sys/wait.h>
#include <unistd.h>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <ctime>
#include <ratio>

constexpr uint32_t WNOTHREAD = 0x20000000;
constexpr uint32_t WALL = 0x40000000;
constexpr uint32_t WCLONE = 0x80000000;
constexpr int SLEEP_DURATION = 5;

using namespace std::chrono;

namespace score
{
namespace os
{
namespace test
{

pid_t spawnProcess()
{
    pid_t cpid = fork();
    if (cpid == -1)
    {
        abort();
    }
    if (cpid == 0)
    {
        sleep(SLEEP_DURATION);
        ::_exit(EXIT_SUCCESS);
    }
    return cpid;
}

class StrayChildReaper : public ::testing::Environment
{
  public:
    // Make sure there's no other child processes before running the tests (placed by e.g. --run_under wrappers).
    void SetUp() override
    {
        while (::waitpid(-1, nullptr, 0) > 0)
        {
        }
    }
};

const auto* const kStrayChildReaper = ::testing::AddGlobalTestEnvironment(new StrayChildReaper{});

TEST(SysWaitImplTest, Wait)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that wait blocks until a spawned child exits and returns its PID and exit status.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    score::os::SysWaitImpl syswait;
    pid_t cpid = 0;
    int status = 0;
    steady_clock::time_point t1 = steady_clock::now();
    cpid = spawnProcess();
    score::cpp::expected<pid_t, Error> ret = syswait.wait(&status);
    steady_clock::time_point t2 = steady_clock::now();
    auto elapsed = duration_cast<std::chrono::milliseconds>(t2 - t1);
    EXPECT_GE(elapsed.count(), SLEEP_DURATION * 1000);
    EXPECT_EQ(cpid, ret.value());
    EXPECT_FALSE(WIFEXITED(status) && WEXITSTATUS(status));
}

TEST(SysWaitImplTest, WaitFail)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that calling wait with no child processes returns ECHILD.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    score::os::SysWait& syswait = score::os::SysWait::instance();
    int status;
    score::cpp::expected<pid_t, Error> err = syswait.wait(&status);
    EXPECT_EQ(err.error(), score::os::Error::createFromErrno(ECHILD));
}

TEST(SysWaitImplTest, Waitpid)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_operation_delegation");
    RecordProperty("Description",
                   "Check that waitpid waits for a specific spawned child and returns its PID and exit status.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    score::os::SysWait& syswait = score::os::SysWait::instance();
    pid_t cpid = 0;
    int status = 0;
    steady_clock::time_point t1 = steady_clock::now();
    cpid = spawnProcess();
    score::cpp::expected<pid_t, Error> ret = syswait.waitpid(cpid, &status, WUNTRACED | WCONTINUED);
    steady_clock::time_point t2 = steady_clock::now();
    auto elapsed = duration_cast<std::chrono::milliseconds>(t2 - t1);
    EXPECT_GE(elapsed.count(), SLEEP_DURATION * 1000);
    EXPECT_EQ(cpid, ret.value());
    EXPECT_FALSE(WIFEXITED(status) && WEXITSTATUS(status));
}

TEST(SysWaitImplTest, WaitpidFail)
{
    RecordProperty("PartiallyVerifies", "comp_req__osal__asil_b_error_reporting");
    RecordProperty("Description", "Check that calling waitpid with invalid option flags returns EINVAL.");
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "equivalence-classes");

    score::os::SysWaitImpl syswait;
    pid_t cpid = 0;
    int status = 0;
    cpid = spawnProcess();
    score::cpp::expected<pid_t, Error> retval =
        syswait.waitpid(cpid, &status, ~(WNOHANG | WUNTRACED | WCONTINUED | WNOTHREAD | WCLONE | WALL));
    EXPECT_EQ(retval.error(), score::os::Error::createFromErrno(EINVAL));
    EXPECT_EQ(::kill(cpid, SIGKILL), 0);
    EXPECT_EQ(::waitpid(cpid, nullptr, 0), cpid);
}
}  // namespace test
}  // namespace os
}  // namespace score
