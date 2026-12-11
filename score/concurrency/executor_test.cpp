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
#include "score/concurrency/executor.h"

#include "gtest/gtest.h"

#include <chrono>
#include <future>
#include <vector>

namespace score
{
namespace concurrency
{
namespace
{

class DummyExecutor final : public Executor
{
  public:
    explicit DummyExecutor(
        score::cpp::pmr::memory_resource* memory_resource = score::cpp::pmr::get_default_resource()) noexcept
        : Executor(memory_resource)
    {
    }

    std::size_t MaxConcurrencyLevel() const noexcept override
    {
        return 1U;
    }

    bool ShutdownRequested() const noexcept override
    {
        return false;
    }

    void Shutdown() noexcept override {}

    std::vector<score::cpp::pmr::unique_ptr<Task>> enqueuedTasks{};

    void Enqueue(score::cpp::pmr::unique_ptr<Task> task) override
    {
        enqueuedTasks.emplace_back(std::move(task));
    }
};

class ExecutorTest : public ::testing::Test
{
  public:
    DummyExecutor unit{};
};

TEST_F(ExecutorTest, postCallable)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__executor_interface");
    RecordProperty("Description", "Check that Post() hands a callable to the executor as a task that can be executed.");

    // Given an Executor implementation

    // When posting a callable
    bool isExecuted{false};
    unit.Post([&isExecuted](const score::cpp::stop_token&) noexcept {
        isExecuted = true;
    });

    // That the callable is stored and can be executed
    ASSERT_EQ(unit.enqueuedTasks.size(), 1);
    (*(unit.enqueuedTasks.front()))(score::cpp::stop_token{});
    ASSERT_TRUE(isExecuted);
}

TEST_F(ExecutorTest, postCallableWithArgs)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__executor_interface");
    RecordProperty("Description",
                   "Check that Post() hands a callable with bound arguments to the executor as a task that can be "
                   "executed.");

    // Given an Executor implementation

    // When posting a callable
    bool isExecuted{false};
    unit.Post(
        [&isExecuted](const score::cpp::stop_token&, int, float) noexcept {
            isExecuted = true;
        },
        42,
        42.0);

    // That the callable is stored and can be executed
    ASSERT_EQ(unit.enqueuedTasks.size(), 1);
    (*(unit.enqueuedTasks.front()))(score::cpp::stop_token{});
    ASSERT_TRUE(isExecuted);
}

void postSomeTask(Executor& executor)
{
    executor.Post([](const score::cpp::stop_token&) {});
}

TEST_F(ExecutorTest, postCallableUsingInterface)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__executor_interface");
    RecordProperty("Description", "Check that Post() is usable through the Executor base interface.");

    // Given an Executor

    // When posting a callable using the interface (not the impl)
    postSomeTask(unit);

    // That the callable is stored
    ASSERT_EQ(unit.enqueuedTasks.size(), 1);
}

TEST_F(ExecutorTest, submitCallable)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__executor_interface");
    RecordProperty("Description",
                   "Check that Submit() hands a callable to the executor and returns a result holding its value once "
                   "executed.");

    // Given an Executor

    // When submitting a callable
    auto future = unit.Submit([](const score::cpp::stop_token&) {
        return 42;
    });

    // That the callable is stored and can be executed
    ASSERT_EQ(unit.enqueuedTasks.size(), 1);
    (*(unit.enqueuedTasks.front()))(score::cpp::stop_token{});
    ASSERT_EQ(future.Get().value(), 42);
}

TEST_F(ExecutorTest, submitCallableWithArgs)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__executor_interface");
    RecordProperty("Description",
                   "Check that Submit() forwards bound arguments to the callable and returns a result holding its "
                   "value once executed.");

    // Given an Executor

    // When submitting a callable
    auto future = unit.Submit(
        [](const score::cpp::stop_token&, int arg1, float) noexcept {
            return arg1;
        },
        42,
        42.0);

    // That the callable is stored and can be executed
    ASSERT_EQ(unit.enqueuedTasks.size(), 1);
    (*(unit.enqueuedTasks.front()))(score::cpp::stop_token{});
    ASSERT_EQ(future.Get().value(), 42);
}

auto submitSomeTask(Executor& executor)
{
    return executor.Submit([](const score::cpp::stop_token&) {
        return 42;
    });
}

TEST_F(ExecutorTest, submitCallableUsingInterface)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__executor_interface");
    RecordProperty("Description", "Check that Submit() is usable through the Executor base interface.");

    // Given an Executor

    // When submitting a callable using the interface (not the impl)
    auto future = submitSomeTask(unit);

    // That the callable is stored and can be executed
    ASSERT_EQ(unit.enqueuedTasks.size(), 1);
    (*(unit.enqueuedTasks.front()))(score::cpp::stop_token{});
    ASSERT_EQ(future.Get().value(), 42);
}

class MyTask : public Task
{
  public:
    std::promise<void> promise{};
    score::cpp::stop_source stop_source_{};
    void operator()(const score::cpp::stop_token) noexcept override
    {
        promise.set_value();
    }
    score::cpp::stop_source GetStopSource() const noexcept override
    {
        return stop_source_;
    }
};

TEST_F(ExecutorTest, postCustomTask)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__executor_interface");
    RecordProperty("Description",
                   "Check that Post() enqueues a custom Task instance that can be executed to fulfill its promise.");

    auto task = score::cpp::pmr::make_unique<MyTask>(score::cpp::pmr::get_default_resource());
    auto future = task->promise.get_future();

    unit.Post(std::move(task));

    ASSERT_EQ(unit.enqueuedTasks.size(), 1U);
    (*(unit.enqueuedTasks.front()))(score::cpp::stop_token{});
    EXPECT_EQ(future.wait_for(std::chrono::seconds{0}), std::future_status::ready);
}

void postCustomTask(Executor& executor)
{
    executor.Post(score::cpp::pmr::make_unique<MyTask>(score::cpp::pmr::get_default_resource()));
}

TEST_F(ExecutorTest, postCustomTaskUsingExecutorInterface)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__executor_interface");
    RecordProperty("Description",
                   "Check that Post() with a custom Task is usable through the Executor base interface.");

    postCustomTask(unit);

    ASSERT_EQ(unit.enqueuedTasks.size(), 1U);
}

TEST_F(ExecutorTest, GetMemoryResource)
{
    RecordProperty("TestType", "interface-test");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__executor_interface");
    RecordProperty("Description",
                   "Check that GetMemoryResource() returns the default resource or the custom memory resource passed "
                   "at construction.");

    // With default memory resource
    EXPECT_EQ(unit.GetMemoryResource(), score::cpp::pmr::get_default_resource());

    // With custom memory resource
    score::cpp::pmr::monotonic_buffer_resource custom_memory_resource{};
    DummyExecutor custom_unit{&custom_memory_resource};
    EXPECT_EQ(custom_unit.GetMemoryResource(), &custom_memory_resource);
}

}  // namespace
}  // namespace concurrency
}  // namespace score
