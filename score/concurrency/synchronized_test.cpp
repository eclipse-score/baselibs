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
#include "score/concurrency/synchronized.h"
#include "score/concurrency/test_types.h"

#include "score/quality/compiler_warnings/warnings.h"

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include <chrono>
#include <functional>
#include <future>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using score::concurrency::Synchronized;

namespace test
{

namespace
{
template <typename Sync, typename Func>
decltype(auto) WithLock(Sync& sync, Func func)
{
    DISABLE_WARNING_PUSH
    DISABLE_WARNING_DEPRECATED
    return sync.WithLock(std::move(func));
    DISABLE_WARNING_POP
}
template <typename T, typename = void>
struct HasTryLock : std::false_type
{
};

template <typename T>
struct HasTryLock<T, std::void_t<decltype(std::declval<T&>().try_lock())>> : std::true_type
{
};

template <typename T, typename Duration = std::chrono::milliseconds, typename = void>
struct HasTryLockFor : std::false_type
{
};

template <typename T, typename Duration>
struct HasTryLockFor<T, Duration, std::void_t<decltype(std::declval<T&>().try_lock_for(Duration{}))>> : std::true_type
{
};

template <typename T, typename = void>
struct HasTryLockUntil : std::false_type
{
};

template <typename T>
struct HasTryLockUntil<
    T,
    std::void_t<decltype(std::declval<T&>().try_lock_until(std::chrono::steady_clock::time_point{}))>> : std::true_type
{
};

constexpr auto clone = [](auto ptr) noexcept(std::is_nothrow_copy_constructible_v<std::decay_t<decltype(*ptr)>>) {
    static_assert(std::is_copy_constructible_v<std::decay_t<decltype(*ptr)>>,
                  "clone requires a copy-constructible type");
    return *ptr;
};

template <template <typename> class Synced, typename T>
auto clone_synced(const Synced<T>& sync)
{
    return WithLock(sync, clone);
}
}  // namespace

class TestStruct
{
  public:
    int value{};

    explicit TestStruct(int v) : value(v) {}

    int plus_50() const
    {
        return value + 50;
    }

    [[nodiscard]] explicit operator int() const noexcept
    {
        return value;
    }

    [[nodiscard]] explicit operator std::string() const noexcept
    {
        return std::to_string(value);
    }

    [[nodiscard]] bool operator==(const TestStruct& ts) const noexcept
    {
        return value == ts.value;
    }
    [[nodiscard]] bool operator==(int val) const noexcept
    {
        return value == val;
    }
};

class MoveOnlyObject
{
  public:
    int value;

    explicit MoveOnlyObject(int v) : value(v) {}
    ~MoveOnlyObject() = default;
    MoveOnlyObject(const MoveOnlyObject&) = delete;
    MoveOnlyObject& operator=(const MoveOnlyObject&) = delete;
    MoveOnlyObject(MoveOnlyObject&&) = default;
    MoveOnlyObject& operator=(MoveOnlyObject&&) = default;
};

class NoCopyNoMoveObject
{
  public:
    int value;

    explicit NoCopyNoMoveObject(int v) : value(v) {}
    ~NoCopyNoMoveObject() = default;
    NoCopyNoMoveObject(const NoCopyNoMoveObject&) = delete;
    NoCopyNoMoveObject& operator=(const NoCopyNoMoveObject&) = delete;
    NoCopyNoMoveObject(NoCopyNoMoveObject&&) = delete;
    NoCopyNoMoveObject& operator=(NoCopyNoMoveObject&&) = delete;
};

class DefaultConstructibleObject
{
  public:
    int value;

    DefaultConstructibleObject() : value(42) {}
    explicit DefaultConstructibleObject(int v) : value(v) {}
};

class ParameterizedObject
{
  public:
    int x, y;
    std::string name;

    ParameterizedObject(int x_val, int y_val, const std::string& n) : x(x_val), y(y_val), name(n) {}

    int x_plus_y() const
    {
        return x + y;
    }
    const std::string& GetName() const
    {
        return name;
    }
};

using Syncint_t = Synchronized<int>;
using SyncTS_t = Synchronized<TestStruct>;
using SyncMoveOnly_t = Synchronized<MoveOnlyObject>;
using SyncNoCopyNoMove_t = Synchronized<NoCopyNoMoveObject>;
using SyncDefaultConstructible_t = Synchronized<DefaultConstructibleObject>;
using SyncParameterized_t = Synchronized<ParameterizedObject>;

void set_999(SyncTS_t::pointer p) noexcept
{
    p->value = 999;
}
int get_value(SyncTS_t::const_pointer p) noexcept
{
    return p->value;
}

template <typename T>
class ConstNonConstCallable
{
  public:
    int operator()(typename Synchronized<T>::pointer ptr) const noexcept
    {
        return static_cast<int>(*ptr);
    }
    std::string operator()(typename Synchronized<T>::const_pointer ptr) const noexcept
    {
        return static_cast<std::string>(*ptr);
    }
};

class NonConstCallable
{
  public:
    template <typename Ptr>
    std::string operator()(Ptr ptr) const noexcept
    {
        return static_cast<std::string>(*ptr);
    }
};

TEST(SynchronizedTest, TestSynchronizedWrapperTemplate)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that Synchronized reads and modifies a guarded integer through lock() and WithLock().");

    Syncint_t sync_value(42);

    EXPECT_EQ(*sync_value.lock(), 42);

    WithLock(sync_value, [](Syncint_t::pointer ptr) noexcept {
        *ptr = 100;
    });

    EXPECT_EQ(*sync_value.lock(), 100);
}

// Test for thread safety with multiple threads accessing a synchronized wrapper
TEST(SynchronizedTest, TestConcurrency)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that concurrent increments from multiple asynchronous tasks through lock() are serialized "
                   "without lost updates.");

    Syncint_t counter(0);
    const int num_tasks = 10;
    const int increments_per_task = 1000;

    auto launch_task = [&counter]() {
        return std::async(std::launch::async, [&counter]() noexcept {
            for (int i = 0; i < increments_per_task; ++i)
            {
                ++(*counter.lock());
            }
        });
    };

    std::vector<std::future<void>> futures;
    futures.reserve(num_tasks);
    std::generate_n(std::back_inserter(futures), num_tasks, launch_task);

    for (auto& future : futures)
    {
        future.wait();
    }

    EXPECT_EQ(*counter.lock(), num_tasks * increments_per_task);
}

TEST(SynchronizedTest, LockMethodBasic)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that lock() returns a scoped handle that reads, updates, and releases the lock upon scope "
                   "exit.");

    Synchronized<int> sync_int(42);

    {
        auto locked_ptr = sync_int.lock();
        EXPECT_EQ(*locked_ptr, 42);
        *locked_ptr = 100;
        EXPECT_EQ(*locked_ptr, 100);
    }

    EXPECT_EQ(*sync_int.lock(), 100);
}

TEST(SynchronizedTest, TryLockSupportsMutableConstAndUnavailableLockables)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("FullyVerifies", "comp_req__concurrency__synchronized_try_lock");
    RecordProperty("Description",
                   "Check that try_lock provides mutable or const access when available and returns nullptr on "
                   "contention, while remaining unavailable for Lockable types without try_lock.");

    static_assert(HasTryLock<Synchronized<int>>::value);
    static_assert(HasTryLock<const Synchronized<int>>::value);
    static_assert(HasTryLock<Synchronized<int, std::mutex>>::value);
    static_assert(HasTryLock<Synchronized<int, std::recursive_mutex>>::value);
    static_assert(HasTryLock<Synchronized<int, std::timed_mutex>>::value);
    static_assert(HasTryLock<Synchronized<int, std::recursive_timed_mutex>>::value);
    static_assert(HasTryLock<Synchronized<int, std::shared_mutex>>::value);
    static_assert(HasTryLock<Synchronized<int, std::shared_timed_mutex>>::value);
    static_assert(!HasTryLock<Synchronized<int, MockMutex>>::value);

    Synchronized<int> sync_value(42);
    const int* sync_value_ptr = sync_value.lock().get();

    {
        auto locked_ptr = sync_value.try_lock();
        ASSERT_EQ(locked_ptr.get(), sync_value_ptr);
        EXPECT_EQ(*locked_ptr, 42);
        *locked_ptr = 100;
    }

    {
        auto locked_ptr = std::as_const(sync_value).try_lock();
        ASSERT_EQ(locked_ptr.get(), sync_value_ptr);
        EXPECT_EQ(*locked_ptr, 100);
    }

    {
        auto held_lock = sync_value.lock();
        ASSERT_EQ(held_lock.get(), sync_value_ptr);
        auto try_lock_result = std::async(std::launch::async, [&sync_value]() {
            return sync_value.try_lock() == nullptr;
        });
        EXPECT_TRUE(try_lock_result.get());
    }

    {
        auto held_lock = sync_value.lock();
        ASSERT_EQ(held_lock.get(), sync_value_ptr);
        auto try_lock_result = std::async(std::launch::async, [&sync_value]() {
            return std::as_const(sync_value).try_lock() == nullptr;
        });
        EXPECT_TRUE(try_lock_result.get());
    }
}

TEST(SynchronizedTest, TryLockForSupportsMutableConstAndTimedLockables)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("FullyVerifies", "comp_req__concurrency__synchronized_for");
    RecordProperty("Description",
                   "Check that try_lock_for grants mutable and const access when acquired, times out under "
                   "contention, and is available only for Lockable types that support timed acquisition.");

    static_assert(HasTryLockFor<Synchronized<int, std::timed_mutex>>::value);
    static_assert(HasTryLockFor<const Synchronized<int, std::timed_mutex>>::value);
    using FractionalDuration = std::chrono::duration<double, std::ratio<1, 3>>;
    static_assert(HasTryLockFor<Synchronized<int, std::timed_mutex>, FractionalDuration>::value);
    static_assert(HasTryLockFor<const Synchronized<int, std::timed_mutex>, FractionalDuration>::value);
    static_assert(HasTryLockFor<Synchronized<int, std::recursive_timed_mutex>>::value);
    static_assert(HasTryLockFor<const Synchronized<int, std::recursive_timed_mutex>>::value);
    static_assert(HasTryLockFor<Synchronized<int, std::shared_timed_mutex>>::value);
    static_assert(HasTryLockFor<const Synchronized<int, std::shared_timed_mutex>>::value);
    static_assert(!HasTryLockFor<Synchronized<int, std::mutex>>::value);
    static_assert(!HasTryLockFor<Synchronized<int, std::recursive_mutex>>::value);
    static_assert(!HasTryLockFor<Synchronized<int, std::shared_mutex>>::value);
    static_assert(!HasTryLockFor<Synchronized<int, MockMutex>>::value);

    Synchronized<int, std::timed_mutex> sync_value(42);
    const int* sync_value_ptr = sync_value.lock().get();

    {
        auto locked_ptr = sync_value.try_lock_for(FractionalDuration{0.3});
        ASSERT_EQ(locked_ptr.get(), sync_value_ptr);
        EXPECT_EQ(*locked_ptr, 42);
        *locked_ptr = 100;
    }

    {
        auto locked_ptr = std::as_const(sync_value).try_lock_for(std::chrono::milliseconds{100});
        ASSERT_EQ(locked_ptr.get(), sync_value_ptr);
        EXPECT_EQ(*locked_ptr, 100);
    }

    {
        auto held_lock = sync_value.lock();
        ASSERT_EQ(held_lock.get(), sync_value_ptr);
        auto try_lock_result = std::async(std::launch::async, [&sync_value]() {
            return sync_value.try_lock_for(std::chrono::milliseconds{1}) == nullptr;
        });
        EXPECT_TRUE(try_lock_result.get());
    }

    {
        auto held_lock = sync_value.lock();
        ASSERT_EQ(held_lock.get(), sync_value_ptr);
        auto try_lock_result = std::async(std::launch::async, [&sync_value]() {
            return std::as_const(sync_value).try_lock_for(std::chrono::milliseconds{1}) == nullptr;
        });
        EXPECT_TRUE(try_lock_result.get());
    }
}

TEST(SynchronizedTest, TryLockUntilSupportsMutableConstAndTimedLockables)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("FullyVerifies", "comp_req__concurrency__synchronized_until");
    RecordProperty("Description",
                   "Check that try_lock_until grants mutable and const access when acquired, times out under "
                   "contention, and is available only for Lockable types that support deadline acquisition.");

    static_assert(HasTryLockUntil<Synchronized<int, std::timed_mutex>>::value);
    static_assert(HasTryLockUntil<const Synchronized<int, std::timed_mutex>>::value);
    static_assert(HasTryLockUntil<Synchronized<int, std::recursive_timed_mutex>>::value);
    static_assert(HasTryLockUntil<const Synchronized<int, std::recursive_timed_mutex>>::value);
    static_assert(HasTryLockUntil<Synchronized<int, std::shared_timed_mutex>>::value);
    static_assert(HasTryLockUntil<const Synchronized<int, std::shared_timed_mutex>>::value);
    static_assert(!HasTryLockUntil<Synchronized<int, std::mutex>>::value);
    static_assert(!HasTryLockUntil<Synchronized<int, std::recursive_mutex>>::value);
    static_assert(!HasTryLockUntil<Synchronized<int, std::shared_mutex>>::value);
    static_assert(!HasTryLockUntil<Synchronized<int, MockMutex>>::value);

    using Clock = std::chrono::steady_clock;
    Synchronized<int, std::timed_mutex> sync_value(42);
    const int* sync_value_ptr = sync_value.lock().get();

    {
        auto locked_ptr = sync_value.try_lock_until(Clock::now() + std::chrono::milliseconds{100});
        ASSERT_EQ(locked_ptr.get(), sync_value_ptr);
        EXPECT_EQ(*locked_ptr, 42);
        *locked_ptr = 100;
    }

    {
        auto locked_ptr = std::as_const(sync_value).try_lock_until(Clock::now() + std::chrono::milliseconds{100});
        ASSERT_EQ(locked_ptr.get(), sync_value_ptr);
        EXPECT_EQ(*locked_ptr, 100);
    }

    {
        auto held_lock = sync_value.lock();
        ASSERT_EQ(held_lock.get(), sync_value_ptr);
        auto try_lock_result = std::async(std::launch::async, [&sync_value]() {
            return sync_value.try_lock_until(Clock::now() + std::chrono::milliseconds{1}) == nullptr;
        });
        EXPECT_TRUE(try_lock_result.get());
    }

    {
        auto held_lock = sync_value.lock();
        ASSERT_EQ(held_lock.get(), sync_value_ptr);
        auto try_lock_result = std::async(std::launch::async, [&sync_value]() {
            return std::as_const(sync_value).try_lock_until(Clock::now() + std::chrono::milliseconds{1}) == nullptr;
        });
        EXPECT_TRUE(try_lock_result.get());
    }
}

TEST(SynchronizedTest, TestStructLockReturnValue)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that lock() on a struct returns a truthy handle supporting member access via operator-> and "
                   "operator*.");

    Synchronized<TestStruct> sync_struct(42);

    {
        auto locked_ptr = sync_struct.lock();
        ASSERT_TRUE(locked_ptr);
        EXPECT_EQ(locked_ptr->value, 42);

        locked_ptr->value = 100;
        EXPECT_EQ(locked_ptr->value, 100);

        EXPECT_EQ((*locked_ptr).value, 100);
        EXPECT_EQ((*locked_ptr).plus_50(), 150);
    }
}

TEST(SynchronizedTest, TestStructConstLockBehavior)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that lock() on a const Synchronized object grants read-only access and releases the lock "
                   "when the handle ends.");

    const SyncTS_t const_sync_struct(42);

    {
        auto const_locked_ptr = const_sync_struct.lock();
        EXPECT_EQ(const_locked_ptr->value, 42);
        EXPECT_EQ((*const_locked_ptr).value, 42);
        EXPECT_EQ((*const_locked_ptr).plus_50(), 92);
    }

    EXPECT_EQ(*const_sync_struct.lock(), 42);
}

TEST(SynchronizedTest, TestStructWithLockVariations)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that sequential WithLock() invocations mutate and read a guarded struct consistently.");

    SyncTS_t sync_struct(TestStruct{42});

    WithLock(sync_struct, [](SyncTS_t::pointer s) noexcept {
        s->value = 100;
    });

    EXPECT_EQ(WithLock(sync_struct, clone), 100);

    WithLock(sync_struct, [](SyncTS_t::pointer s) noexcept {
        s->value = s->value * 2;
    });

    EXPECT_EQ(WithLock(sync_struct, clone), 200);
}

TEST(SynchronizedTest, TestStructMemberFunctionPointers)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that WithLock() invokes member function pointers and std::mem_fn callables on mutable and "
                   "const Synchronized objects.");

    SyncTS_t sync_struct(TestStruct{42});
    EXPECT_EQ(WithLock(sync_struct, std::mem_fn(&TestStruct::plus_50)), 92);
    EXPECT_EQ(WithLock(sync_struct, &TestStruct::plus_50), 92);

    const SyncTS_t sync_const(42);
    EXPECT_EQ(WithLock(sync_const, std::mem_fn(&TestStruct::plus_50)), 92);
    EXPECT_EQ(WithLock(sync_const, &TestStruct::plus_50), 92);
}

TEST(SynchronizedTest, TestStructFreeFunctionPointers)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that WithLock() invokes free function pointers for mutable and const access to the guarded "
                   "object.");

    SyncTS_t sync_struct(TestStruct{42});

    WithLock(sync_struct, &set_999);

    EXPECT_EQ(WithLock(sync_struct, &get_value), 999);
}

TEST(SynchronizedTest, TestStructLockNonConst)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that mutations through a non-const lock() handle persist and are observable after the handle "
                   "releases the lock.");

    SyncTS_t sync_struct(TestStruct{42});

    {
        auto locked_ptr = sync_struct.lock();
        locked_ptr->value = 77;
        EXPECT_EQ(locked_ptr->value, 77);
    }

    EXPECT_EQ(WithLock(sync_struct, clone), 77);
}

TEST(SynchronizedTest, TestStructLockConst)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that a const Synchronized object can be read through lock() and accessed again via "
                   "WithLock() after release.");

    const SyncTS_t const_sync_struct(TestStruct{42});

    {
        auto const_locked_ptr = const_sync_struct.lock();
        EXPECT_EQ(const_locked_ptr->value, 42);
    }

    EXPECT_EQ(WithLock(const_sync_struct, clone), 42);
}

TEST(SynchronizedTest, TestStructLambdaCaptureModes)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that WithLock() executes lambdas with both value and reference captures against the guarded "
                   "object.");

    SyncTS_t sync_struct(TestStruct{42});

    int external_value = 10;

    // Test lambda with value capture
    WithLock(sync_struct, [external_value](SyncTS_t::pointer s) noexcept {
        s->value = external_value * 5;
    });

    auto result = WithLock(sync_struct, [](SyncTS_t::const_pointer s) noexcept {
        return s->value;
    });
    EXPECT_EQ(result, 50);

    // Test lambda with reference capture
    int multiplier = 4;
    WithLock(sync_struct, [&multiplier](SyncTS_t::pointer s) noexcept {
        s->value = s->value * multiplier;
    });

    EXPECT_EQ(WithLock(sync_struct, clone), 200);
}

TEST(SynchronizedTest, TestStructVoidReturningLambdas)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that WithLock() supports void-returning callables and persists their mutations to the "
                   "guarded object.");

    SyncTS_t sync_struct(TestStruct{42});

    WithLock(sync_struct, [](SyncTS_t::pointer s) noexcept -> void {
        s->value = 123;
    });

    EXPECT_EQ(WithLock(sync_struct, clone), 123);
}

TEST(SynchronizedTest, TestStructCopyVsMoveSemantics)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that Synchronized forwards both lvalue and rvalue arguments when constructing the guarded "
                   "object.");

    // Test construction from temporary (move semantics)
    SyncTS_t sync_struct1(TestStruct{42});
    EXPECT_EQ(sync_struct1.lock()->value, 42);

    // Test construction from lvalue (copy semantics)
    TestStruct local_struct{55};
    SyncTS_t sync_struct2(local_struct);
    EXPECT_EQ(sync_struct2.lock()->value, 55);

    // Test in-place construction
    SyncTS_t sync_struct3(TestStruct{77});
    EXPECT_EQ(sync_struct3.lock()->value, 77);
}

TEST(SynchronizedTest, TestMoveOnlyObject)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that Synchronized constructs and provides locked access to a move-only guarded object.");

    SyncMoveOnly_t sync_obj(150);
    EXPECT_EQ(sync_obj.lock()->value, 150);

    sync_obj.lock()->value = 300;
    EXPECT_EQ(sync_obj.lock()->value, 300);
}

TEST(SynchronizedTest, TestNoCopyNoMoveObject)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that Synchronized constructs in place and provides locked access to a non-copyable, "
                   "non-movable object.");

    SyncNoCopyNoMove_t sync_obj(250);
    EXPECT_EQ(sync_obj.lock()->value, 250);

    sync_obj.lock()->value = 500;
    EXPECT_EQ(sync_obj.lock()->value, 500);
}

TEST(SynchronizedTest, TestDefaultConstructedObject)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that Synchronized default-constructs a guarded object and allows reading and updating it "
                   "through lock().");

    SyncDefaultConstructible_t sync_obj{};
    EXPECT_EQ(sync_obj.lock()->value, 42);

    sync_obj.lock()->value = 100;
    EXPECT_EQ(sync_obj.lock()->value, 100);
}

TEST(SynchronizedTest, TestParameterizedConstruction)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that Synchronized forwards multiple constructor arguments and allows modifying the guarded "
                   "object via lock().transform().");

    SyncParameterized_t sync_obj(10, 20, "test_object");
    EXPECT_EQ(sync_obj.lock()->x_plus_y(), 30);
    EXPECT_EQ(sync_obj.lock()->GetName(), "test_object");

    [[maybe_unused]] auto result = sync_obj.lock().transform([](SyncParameterized_t::pointer p) noexcept {
        p->x = 15;
        p->y = 25;
        return 0;
    });
    EXPECT_EQ(sync_obj.lock()->x_plus_y(), 40);
}

TEST(SynchronizedTest, TestCtadConstruction)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that Synchronized forwards iterator-range constructor arguments to construct a guarded "
                   "container.");

    std::vector reference_vec{"one", "two", "three"};
    Synchronized<std::vector<std::string>> sync_vec_ctad(begin(reference_vec), end(reference_vec));
    EXPECT_THAT(clone_synced(sync_vec_ctad), ::testing::ElementsAreArray(reference_vec));
}

TEST(SynchronizedTest, TestInitializerListConstruction)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that Synchronized constructs guarded containers and strings from std::initializer_list "
                   "arguments.");

    using namespace std::string_literals;

    Synchronized<std::vector<int>> sync_vi{1, 2, 3, 4, 5};
    EXPECT_THAT(clone_synced(sync_vi), ::testing::ElementsAre(1, 2, 3, 4, 5));

    Synchronized<std::vector<std::string>> sync_vs{"un"s, "deux"s, "trois"s};
    EXPECT_THAT(clone_synced(sync_vs), ::testing::ElementsAre("un"s, "deux"s, "trois"s));

    std::initializer_list<std::string> il_str = {"ten"s, "twenty"s, "thirty"s};
    Synchronized<std::vector<std::string>> sync_vs2(il_str);
    EXPECT_THAT(clone_synced(sync_vs2), ::testing::ElementsAreArray(il_str));

    Synchronized<std::string> sync_str{'H', 'e', 'l', 'l', 'o'};
    EXPECT_EQ(clone_synced(sync_str), "Hello");
}

TEST(SynchronizedTest, TestPiecewiseConstruction)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that Synchronized supports piecewise construction of both the guarded object and a "
                   "parameterized lockable.");

    using namespace std::string_literals;

    Synchronized<std::string, MockMutexParameterized> sync_piecewise(
        std::piecewise_construct,
        std::forward_as_tuple(5, 'Z'),                      // string args
        std::forward_as_tuple("Literal for mutex"s, 100));  // MockMutexParameterized args

    EXPECT_EQ(*sync_piecewise.lock(), "ZZZZZ");
}

TEST(SynchronizedTest, TestConstOperations)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that a const Synchronized object allows read-only access through temporary and scoped "
                   "lock() handles.");

    const SyncTS_t const_sync_struct(TestStruct{42});
    EXPECT_EQ(const_sync_struct.lock()->value, 42);

    {
        auto const_locked = const_sync_struct.lock();
        EXPECT_EQ(const_locked->value, 42);
    }
}

TEST(SynchronizedTest, LockAndWithLock)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that interleaved lock() and WithLock() calls safely serialize mutations and reads on the "
                   "same Synchronized object.");

    SyncTS_t sync_struct(TestStruct{42});

    {
        auto locked_ptr = sync_struct.lock();
        locked_ptr->value = 150;
        EXPECT_EQ(locked_ptr->value, 150);
    }

    WithLock(sync_struct, [](SyncTS_t::pointer s) noexcept {
        s->value = 200;
    });

    auto result = WithLock(sync_struct, [](SyncTS_t::const_pointer s) {
        return s->plus_50();
    });
    EXPECT_EQ(result, 250);
    auto val1 = WithLock(sync_struct, [](SyncTS_t::const_pointer s) noexcept {
        return s->value;
    });
    EXPECT_EQ(val1, 200);

    EXPECT_NO_THROW({
        WithLock(sync_struct, [](SyncTS_t::const_pointer s) noexcept {
            EXPECT_EQ(s->value, 200);
        });
    });

    auto val2 = WithLock(sync_struct, [](SyncTS_t::const_pointer s) noexcept {
        return s->value;
    });
    EXPECT_EQ(val2, 200);
}

TEST(SynchronizedTest, ConstNonConstCallableTest)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that WithLock() passes a mutable pointer for non-const Synchronized and a const pointer for "
                   "const Synchronized during callable overload resolution.");

    {
        Synchronized<TestStruct> sync(TestStruct{42});
        EXPECT_EQ(WithLock(sync, ConstNonConstCallable<TestStruct>{}), 42);
        EXPECT_EQ(WithLock(sync, NonConstCallable{}), "42");

        ConstNonConstCallable<TestStruct> cnc_callable;
        EXPECT_EQ(WithLock(sync, cnc_callable), 42);

        NonConstCallable nc_callable;
        EXPECT_EQ(WithLock(sync, nc_callable), "42");
    }

    {
        const SyncTS_t const_sync(TestStruct{42});
        EXPECT_EQ(WithLock(const_sync, ConstNonConstCallable<TestStruct>{}), "42");
        EXPECT_EQ(WithLock(const_sync, NonConstCallable{}), "42");

        ConstNonConstCallable<TestStruct> cnc_callable;
        EXPECT_EQ(WithLock(const_sync, cnc_callable), "42");

        NonConstCallable nc_callable;
        EXPECT_EQ(WithLock(const_sync, nc_callable), "42");
    }
}

TEST(SynchronizedTest, TestStructExceptionSafetyDetailed)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that noexcept WithLock() operations complete without throwing and leave the lock usable for "
                   "subsequent mutations and reads.");

    SyncTS_t sync_struct(TestStruct{42});

    WithLock(sync_struct, [](SyncTS_t::pointer s) noexcept {
        s->value = 100;
    });

    EXPECT_NO_THROW({
        WithLock(sync_struct, [](SyncTS_t::pointer s) noexcept {
            s->value = 999;
            EXPECT_EQ(s->value, 999);
        });
    });

    auto val = WithLock(sync_struct, [](SyncTS_t::const_pointer s) noexcept {
        return s->value;
    });
    EXPECT_EQ(val, 999);

    WithLock(sync_struct, [](SyncTS_t::pointer s) noexcept {
        s->value = 200;
    });
    auto val2 = WithLock(sync_struct, [](SyncTS_t::const_pointer s) noexcept {
        return s->value;
    });
    EXPECT_EQ(val2, 200);
}

}  // namespace test
