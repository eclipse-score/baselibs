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
#include "score/concurrency/locked_ptr.h"

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "score/concurrency/test_types.h"
#include "score/concurrency/unlock_guard.h"

#include <score/optional.hpp>

#include <functional>
#include <mutex>
#include <shared_mutex>
#include <type_traits>
#include <utility>

using score::concurrency::LockedPtr;
using score::concurrency::UnlockGuard;

namespace test
{

namespace
{
template <typename Lock>
using LPtr2int = LockedPtr<int, Lock>;

struct IntWrapper
{
    int value;
};

using LPtr2IntW = LockedPtr<IntWrapper, std::unique_lock<MockMutex>>;

struct ConstLockedPtrFallback
{
    const LPtr2IntW& operator()() const;
};

template <typename Callable, typename = void>
struct IsConstRvalueOrElseInvocable : std::false_type
{
};

template <typename Callable>
struct IsConstRvalueOrElseInvocable<
    Callable,
    std::void_t<decltype(std::declval<const LPtr2IntW&&>().or_else(std::declval<Callable>()))>> : std::true_type
{
};

double ValueBy10(LPtr2IntW& lp)
{
    return lp->value / 10.0;
}

double CValueBy10(const LPtr2IntW& lp)
{
    return lp->value / 10.0;
}

LPtr2IntW MovePtr(LPtr2IntW&& ptr)
{
    return std::move(ptr);
}

const IntWrapper* GetObj(const LPtr2IntW& ptr)
{
    return ptr.get();
}

score::cpp::optional<double> OptValueBy10(LPtr2IntW& lp)
{
    return lp->value / 10.0;
}

score::cpp::optional<double> COptValueBy10(const LPtr2IntW& lp)
{
    return lp->value / 10.0;
}

score::cpp::optional<int> ValueIfPositive(LPtr2IntW& lp)
{
    if (lp->value > 0)
    {
        return lp->value;
    }
    return score::cpp::nullopt;
}

score::cpp::optional<int> CValueIfPositive(const LPtr2IntW& lp)
{
    if (lp->value > 0)
    {
        return lp->value;
    }
    return score::cpp::nullopt;
}

score::cpp::optional<IntWrapper*> OptMoveGet(LPtr2IntW lp)
{
    return lp.get();
}
}  // namespace

TEST(LockedPtrTest, ConstructionWithTypes)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that LockedPtr is constructible with owning lock types, movable, and neither "
                   "copy-constructible nor copy-assignable.");

    EXPECT_TRUE((std::is_constructible_v<LockedPtr<int, LockableWithOwnsLock>, int*, LockableWithOwnsLock>))
        << "LockedPtr should be constructible with LockableWithOwnsLock";
    EXPECT_TRUE((std::is_constructible_v<LockedPtr<const int, LockableWithOwnsLock>, const int*, LockableWithOwnsLock>))
        << "LockedPtr should be constructible with LockableWithOwnsLock";
    EXPECT_TRUE(
        (std::is_constructible_v<LockedPtr<int, std::unique_lock<std::mutex>>, int*, std::unique_lock<std::mutex>>))
        << "LockedPtr should be constructible with std::unique_lock<std::mutex>";
    EXPECT_TRUE(
        (std::is_constructible_v<LockedPtr<int, std::shared_lock<std::mutex>>, int*, std::shared_lock<std::mutex>>))
        << "LockedPtr should be constructible with std::shared_lock<std::mutex>";

    EXPECT_TRUE((!std::is_copy_constructible_v<LockedPtr<int, LockableWithOwnsLock>>))
        << "LockedPtr should not be copy-constructible";
    EXPECT_TRUE((!std::is_copy_assignable_v<LockedPtr<int, LockableWithOwnsLock>>))
        << "LockedPtr should not be copy-assignable";
    EXPECT_TRUE((std::is_move_constructible_v<LockedPtr<int, LockableWithOwnsLock>>))
        << "LockedPtr should be move-constructible";
    EXPECT_TRUE((std::is_move_assignable_v<LockedPtr<int, LockableWithOwnsLock>>))
        << "LockedPtr should be move-assignable";
}

TEST(LockedPtrTest, ConstructionMaintainsLockOwnershipInvariant)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that LockedPtr retains an owned lock for a non-null pointer and releases or leaves unlocked "
                   "any lock when constructed with nullptr.");

    {
        IntWrapper value{42};
        MockMutex mutex;
        const auto pointer = LockedPtr(&value, std::unique_lock{mutex});

        EXPECT_TRUE(mutex.is_locked()) << "a non-null LockedPtr should retain its lock";
        EXPECT_TRUE(pointer) << "the non-null LockedPtr should retain its pointer";
    }

    {
        MockMutex mutex;
        const auto pointer = LockedPtr<IntWrapper, std::unique_lock<MockMutex>>{nullptr, std::unique_lock{mutex}};

        EXPECT_FALSE(mutex.is_locked()) << "a null LockedPtr should release an owned lock";
        EXPECT_FALSE(pointer) << "the null LockedPtr should remain null";
    }

    {
        MockMutex mutex;
        const auto pointer =
            LockedPtr<IntWrapper, std::unique_lock<MockMutex>>{nullptr, std::unique_lock{mutex, std::defer_lock}};

        EXPECT_FALSE(mutex.is_locked()) << "a null LockedPtr should leave an unowned lock unlocked";
        EXPECT_FALSE(pointer) << "the null LockedPtr with an unowned lock should remain null";
    }

    {
        std::unique_lock<MockMutex> lock{};
        const auto pointer = LockedPtr<IntWrapper, std::unique_lock<MockMutex>>{nullptr, std::move(lock)};

        EXPECT_FALSE(pointer) << "a null LockedPtr with an unassociated lock should remain null";
    }
}

TEST(LockedPtrTest, SwappingWithTypes)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that LockedPtr satisfies std::is_swappable with LockableWithOwnsLock, std::unique_lock, "
                   "and std::shared_lock.");

    EXPECT_TRUE((std::is_swappable_v<LockedPtr<int, LockableWithOwnsLock>>))
        << "LockedPtr with LockableWithOwnsLock should be swappable";
    EXPECT_TRUE((std::is_swappable_v<LockedPtr<int, std::unique_lock<std::mutex>>>))
        << "LockedPtr with unique_lock should be swappable";
    EXPECT_TRUE((std::is_swappable_v<LockedPtr<int, std::shared_lock<std::shared_mutex>>>))
        << "LockedPtr with shared_lock should be swappable";
}

TEST(LockedPtrTest, DereferenceTests)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that operator* reads and modifies the guarded object and returns T& for mutable handles "
                   "and const T& for const handles.");

    int x = 10;
    LPtr2int<LockableWithOwnsLock> lp_basic{&x, LockableWithOwnsLock{}};

    EXPECT_EQ(*lp_basic, 10);
    EXPECT_EQ(*std::as_const(lp_basic), 10);

    *lp_basic = 20;
    EXPECT_EQ(*lp_basic, 20);
    EXPECT_EQ(*std::as_const(lp_basic), 20);

    decltype(auto) x_ref = *lp_basic;
    EXPECT_TRUE((std::is_same_v<decltype(x_ref), int&>)) << "LockedPtr::operator* should return int&";

    decltype(auto) cx_ref = *std::as_const(lp_basic);
    EXPECT_TRUE((std::is_same_v<decltype(cx_ref), const int&>)) << "LockedPtr::operator* should return const int&";
}

TEST(LockedPtrTest, PtrUsageTests)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that operator-> provides member read and write access through mutable and const LockedPtr "
                   "handles.");

    IntWrapper obj{42};
    MockMutex mut{};

    LPtr2IntW lp_obj{&obj, std::unique_lock<MockMutex>{mut}};
    EXPECT_EQ(lp_obj->value, 42);
    EXPECT_EQ(std::as_const(lp_obj)->value, 42);

    lp_obj->value = 100;
    EXPECT_EQ(lp_obj->value, 100);
    EXPECT_EQ(std::as_const(lp_obj)->value, 100);
}

TEST(LockedPtrTest, GetTests)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that get() returns the guarded object address as T* for mutable handles and const T* for "
                   "const handles.");

    IntWrapper obj{42};
    MockMutex mut{};

    LPtr2IntW lp_obj{&obj, std::unique_lock<MockMutex>{mut}};
    EXPECT_EQ(lp_obj.get(), &obj);
    EXPECT_EQ(std::as_const(lp_obj).get(), &obj);

    decltype(auto) x_ptr = lp_obj.get();
    EXPECT_TRUE((std::is_same_v<decltype(x_ptr), IntWrapper*>)) << "LockedPtr::get() should return IntWrapper*";

    decltype(auto) cx_ptr = std::as_const(lp_obj).get();
    EXPECT_TRUE((std::is_same_v<decltype(cx_ptr), const IntWrapper*>))
        << "LockedPtr::get() should return const IntWrapper*";
}

TEST(LockedPtrTest, UnlockGuardBasicLockableArchetypeTests)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__scoped_lock_release");
    RecordProperty("Description",
                   "Check that unlock_guard() on mutable and const LockedPtr instances returns UnlockGuard for "
                   "LockableWithOwnsLock.");

    int x = 42;

    LPtr2int<LockableWithOwnsLock> lp_basic{&x, LockableWithOwnsLock{}};

    {
        auto ug_basic = lp_basic.unlock_guard();
        EXPECT_TRUE((std::is_same_v<decltype(ug_basic), UnlockGuard<LockableWithOwnsLock>>))
            << "unlock_guard() should return UnlockGuard<LockableWithOwnsLock>";
    }

    {
        auto cug_basic = std::as_const(lp_basic).unlock_guard();
        EXPECT_TRUE((std::is_same_v<decltype(cug_basic), UnlockGuard<LockableWithOwnsLock>>))
            << "unlock_guard() should return UnlockGuard<LockableWithOwnsLock>";
    }
}

TEST(LockedPtrTest, UnlockGuardUniqueLockTests)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies",
                   "comp_req__concurrency__scoped_lock_release, comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that unlock_guard() on mutable and const unique-locked handles temporarily releases the "
                   "mutex and reacquires it on scope exit.");

    int x = 42;

    std::mutex mut{};
    LPtr2int<std::unique_lock<std::mutex>> lp_mut{&x, std::unique_lock{mut}};

    {
        auto ug_mut = lp_mut.unlock_guard();
        EXPECT_TRUE((std::is_same_v<decltype(ug_mut), UnlockGuard<std::unique_lock<std::mutex>>>))
            << "unlock_guard() should return UnlockGuard<std::unique_lock<std::mutex>>";
    }

    {
        auto cug_mut = std::as_const(lp_mut).unlock_guard();
        EXPECT_TRUE((std::is_same_v<decltype(cug_mut), UnlockGuard<std::unique_lock<std::mutex>>>))
            << "unlock_guard() should return UnlockGuard<std::unique_lock<std::mutex>>";
    }

    {
        IntWrapper obj{42};
        MockMutex mock_mut{};
        LPtr2IntW lp_obj{&obj, std::unique_lock<MockMutex>{mock_mut}};
        EXPECT_TRUE(mock_mut.is_locked());
        {
            auto ug = lp_obj.unlock_guard();
            EXPECT_FALSE(mock_mut.is_locked());
        }
        EXPECT_TRUE(mock_mut.is_locked());
    }

    {
        IntWrapper obj{42};
        MockMutex mock_mut{};
        LPtr2IntW lp_obj{&obj, std::unique_lock<MockMutex>{mock_mut}};
        EXPECT_TRUE(mock_mut.is_locked());
        {
            auto cug = std::as_const(lp_obj).unlock_guard();
            EXPECT_FALSE(mock_mut.is_locked());
        }
        EXPECT_TRUE(mock_mut.is_locked());
    }
}

TEST(LockedPtrTest, UnlockGuardSharedLockTests)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies",
                   "comp_req__concurrency__scoped_lock_release, comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that unlock_guard() on mutable and const shared-locked handles temporarily releases the "
                   "shared lock and reacquires it on scope exit.");

    int x = 42;

    std::shared_mutex sh_mut{};
    LPtr2int<std::shared_lock<std::shared_mutex>> lp_sh{&x, std::shared_lock{sh_mut}};

    {
        auto ug_sh = lp_sh.unlock_guard();
        EXPECT_TRUE((std::is_same_v<decltype(ug_sh), UnlockGuard<std::shared_lock<std::shared_mutex>>>))
            << "unlock_guard() should return UnlockGuard<std::shared_lock<std::shared_mutex>>";
    }

    {
        auto cug_sh = std::as_const(lp_sh).unlock_guard();
        EXPECT_TRUE((std::is_same_v<decltype(cug_sh), UnlockGuard<std::shared_lock<std::shared_mutex>>>))
            << "unlock_guard() should return UnlockGuard<std::shared_lock<std::shared_mutex>>";
    }

    {
        IntWrapper obj{42};
        MockSharedMutex mut{};
        LockedPtr lp_obj{&obj, std::shared_lock<MockSharedMutex>{mut}};
        EXPECT_TRUE(mut.is_shared_locked());
        {
            auto ug = lp_obj.unlock_guard();
            EXPECT_FALSE(mut.is_shared_locked());
        }
        EXPECT_TRUE(mut.is_shared_locked());
    }

    {
        IntWrapper obj{42};
        MockSharedMutex mut{};
        LockedPtr lp_obj{&obj, std::shared_lock<MockSharedMutex>{mut}};
        EXPECT_TRUE(mut.is_shared_locked());
        {
            auto cug = std::as_const(lp_obj).unlock_guard();
            EXPECT_FALSE(mut.is_shared_locked());
        }
        EXPECT_TRUE(mut.is_shared_locked());
    }
}

TEST(LockedPtrTest, NonConstWithUniqueLock)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check pointer comparison, get(), dereference, and boolean conversion for a non-const LockedPtr "
                   "with std::unique_lock.");

    IntWrapper obj{42};
    std::mutex mut;

    {
        EXPECT_EQ(LockedPtr(&obj, std::unique_lock{mut}), &obj);
    }

    {
        EXPECT_EQ(LockedPtr(&obj, std::unique_lock{mut}).get(), &obj);
    }

    {
        EXPECT_EQ(&(*LockedPtr(&obj, std::unique_lock{mut})).value, &obj.value);
    }

    {
        EXPECT_TRUE(static_cast<bool>(LockedPtr(&obj, std::unique_lock{mut})));
    }

    {
        constexpr IntWrapper* nullp = nullptr;
        EXPECT_FALSE(static_cast<bool>(LockedPtr(nullp, std::unique_lock{mut})));
    }
}

TEST(LockedPtrTest, ConstWithUniqueLock)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check pointer comparison, get(), dereference, and boolean conversion for a const-element "
                   "LockedPtr with std::unique_lock.");

    const IntWrapper obj{42};
    std::mutex mut;

    {
        EXPECT_EQ(LockedPtr(&obj, std::unique_lock{mut}), &obj);
    }

    {
        EXPECT_EQ(LockedPtr(&obj, std::unique_lock{mut}).get(), &obj);
    }

    {
        EXPECT_EQ(&(*LockedPtr(&obj, std::unique_lock{mut})).value, &obj.value);
    }

    {
        EXPECT_TRUE(static_cast<bool>(LockedPtr(&obj, std::unique_lock{mut})));
    }

    {
        constexpr IntWrapper* nullp = nullptr;
        EXPECT_FALSE(static_cast<bool>(LockedPtr(nullp, std::unique_lock{mut})));
    }
}

TEST(LockedPtrTest, NonConstWithSharedLock)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check pointer comparison, get(), dereference, and boolean conversion for a non-const LockedPtr "
                   "with std::shared_lock.");

    IntWrapper obj{42};
    std::shared_mutex mut;

    {
        EXPECT_EQ(LockedPtr(&obj, std::shared_lock{mut}), &obj);
    }

    {
        EXPECT_EQ(LockedPtr(&obj, std::shared_lock{mut}).get(), &obj);
    }

    {
        EXPECT_EQ(&(*LockedPtr(&obj, std::shared_lock{mut})).value, &obj.value);
    }

    {
        EXPECT_TRUE(static_cast<bool>(LockedPtr(&obj, std::shared_lock{mut})));
    }

    {
        constexpr IntWrapper* nullp = nullptr;
        EXPECT_FALSE(static_cast<bool>(LockedPtr(nullp, std::shared_lock{mut})));
    }
}

TEST(LockedPtrTest, ConstWithSharedLock)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check pointer comparison, get(), dereference, and boolean conversion for a const-element "
                   "LockedPtr with std::shared_lock.");

    const IntWrapper obj{42};
    std::shared_mutex mut;

    {
        EXPECT_EQ(LockedPtr(&obj, std::shared_lock{mut}), &obj);
    }

    {
        EXPECT_EQ(LockedPtr(&obj, std::shared_lock{mut}).get(), &obj);
    }

    {
        EXPECT_EQ(&(*LockedPtr(&obj, std::shared_lock{mut})).value, &obj.value);
    }

    {
        EXPECT_TRUE(static_cast<bool>(LockedPtr(&obj, std::shared_lock{mut})));
    }

    {
        constexpr IntWrapper* nullp = nullptr;
        EXPECT_FALSE(static_cast<bool>(LockedPtr(nullp, std::shared_lock{mut})));
    }
}

TEST(LockedPtrTest, Swap)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that swap() exchanges guarded pointers and lock ownership between two mutable or "
                   "const-element LockedPtr handles while keeping both mutexes locked.");

    {
        IntWrapper obj1{11};
        IntWrapper obj2{22};
        MockMutex mut1;
        MockMutex mut2;

        auto lp1 = LockedPtr(&obj1, std::unique_lock{mut1});
        auto lp2 = LockedPtr(&obj2, std::unique_lock{mut2});
        EXPECT_THAT(std::pair(lp1.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj1, true)));
        EXPECT_THAT(std::pair(lp2.get(), mut2.is_locked()), ::testing::Eq(std::pair(&obj2, true)));

        lp1.swap(lp2);
        EXPECT_THAT(std::pair(lp1.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj2, true)));
        EXPECT_THAT(std::pair(lp2.get(), mut2.is_locked()), ::testing::Eq(std::pair(&obj1, true)));
        {
            auto guard = lp1.unlock_guard();
            EXPECT_TRUE(mut1.is_locked());
            EXPECT_FALSE(mut2.is_locked());
        }
        EXPECT_TRUE(mut2.is_locked());
    }

    {
        const IntWrapper obj1{11};
        const IntWrapper obj2{22};
        MockMutex mut1;
        MockMutex mut2;

        auto clp1 = LockedPtr(&obj1, std::unique_lock{mut1});
        auto clp2 = LockedPtr(&obj2, std::unique_lock{mut2});
        EXPECT_THAT(std::pair(clp1.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj1, true)));
        EXPECT_THAT(std::pair(clp2.get(), mut2.is_locked()), ::testing::Eq(std::pair(&obj2, true)));

        clp1.swap(clp2);
        EXPECT_THAT(std::pair(clp1.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj2, true)));
        EXPECT_THAT(std::pair(clp2.get(), mut2.is_locked()), ::testing::Eq(std::pair(&obj1, true)));
        {
            auto guard = clp1.unlock_guard();
            EXPECT_TRUE(mut1.is_locked());
            EXPECT_FALSE(mut2.is_locked());
        }
        EXPECT_TRUE(mut2.is_locked());
    }
}

TEST(LockedPtrTest, Move)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that move construction and move assignment transfer lock ownership, clear the moved-from "
                   "LockedPtr, and release any overwritten lock.");

    {
        IntWrapper obj1{11};
        IntWrapper obj2{22};
        MockMutex mut1;
        MockMutex mut2;

        auto lp1 = LockedPtr(&obj1, std::unique_lock{mut1});
        auto lp2 = LockedPtr(&obj2, std::unique_lock{mut2});
        EXPECT_THAT(std::pair(lp1.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj1, true)));
        EXPECT_THAT(std::pair(lp2.get(), mut2.is_locked()), ::testing::Eq(std::pair(&obj2, true)));

        lp1 = std::move(lp2);
        EXPECT_THAT(std::pair(lp1.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj2, false)));
        EXPECT_FALSE(lp2);
        EXPECT_TRUE(mut2.is_locked());
    }

    {
        const IntWrapper obj1{11};
        const IntWrapper obj2{22};
        MockMutex mut1;
        MockMutex mut2;

        auto clp1 = LockedPtr(&obj1, std::unique_lock{mut1});
        auto clp2 = LockedPtr(&obj2, std::unique_lock{mut2});
        EXPECT_THAT(std::pair(clp1.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj1, true)));
        EXPECT_THAT(std::pair(clp2.get(), mut2.is_locked()), ::testing::Eq(std::pair(&obj2, true)));

        clp1 = std::move(clp2);
        EXPECT_THAT(std::pair(clp1.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj2, false)));
        EXPECT_FALSE(clp2);
        EXPECT_TRUE(mut2.is_locked());
    }

    {
        IntWrapper obj1{11};
        MockMutex mut1;

        auto lp1 = LockedPtr(&obj1, std::unique_lock{mut1});
        EXPECT_THAT(std::pair(lp1.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj1, true)));

        auto lp2(std::move(lp1));
        EXPECT_FALSE(lp1);
        EXPECT_THAT(std::pair(lp2.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj1, true)));
    }

    {
        const IntWrapper obj1{11};
        MockMutex mut1;

        auto clp1 = LockedPtr(&obj1, std::unique_lock{mut1});
        EXPECT_THAT(std::pair(clp1.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj1, true)));

        auto clp2 = std::move(clp1);
        EXPECT_FALSE(clp1);
        EXPECT_THAT(std::pair(clp2.get(), mut1.is_locked()), ::testing::Eq(std::pair(&obj1, true)));
    }
}

TEST(LockedPtrTest, UnlockGuard)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies",
                   "comp_req__concurrency__scoped_lock_release, comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that unlock_guard() temporarily unlocks and reacquires an owned lock on a non-null "
                   "LockedPtr and leaves a null LockedPtr's mutex unlocked.");

    IntWrapper obj{42};
    MockMutex mut;

    auto lp = LockedPtr(&obj, std::unique_lock{mut});
    EXPECT_TRUE(mut.is_locked());

    {
        auto ug = lp.unlock_guard();
        EXPECT_FALSE(mut.is_locked());
    }

    EXPECT_TRUE(mut.is_locked());

    IntWrapper* null_pointer{nullptr};
    MockMutex null_mutex;
    auto null_locked_pointer = LockedPtr(null_pointer, std::unique_lock{null_mutex});
    EXPECT_FALSE(null_mutex.is_locked());

    {
        auto guard = null_locked_pointer.unlock_guard();
        EXPECT_FALSE(null_mutex.is_locked());
    }

    EXPECT_FALSE(null_mutex.is_locked());
}

TEST(LockedPtrTest, TransformLvalueRefNotNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that transform() on a non-null mutable or const lvalue LockedPtr invokes the callable and "
                   "wraps its result in an optional.");

    IntWrapper obj{42};
    MockMutex mut;
    LockedPtr lockedptr(&obj, std::unique_lock{mut});

    // Invocables accepting lvalue ref
    EXPECT_EQ(lockedptr.transform(ValueBy10), score::cpp::optional{4.2});

    // Invocables accepting const lvalue ref
    EXPECT_EQ(lockedptr.transform(CValueBy10), score::cpp::optional{4.2});

    // Invocables accepting const lvalue ref transforming const LockedPtr
    EXPECT_EQ(std::as_const(lockedptr).transform(CValueBy10), score::cpp::optional{4.2});

    auto result = lockedptr.transform(ValueBy10);
    ASSERT_TRUE((std::is_same_v<decltype(result), score::cpp::optional<double>>))
        << "transform should return score::cpp::optional<double>";
}

TEST(LockedPtrTest, TransformLvalueRefNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description", "Check that transform() on a null lvalue LockedPtr returns an empty optional.");

    IntWrapper* nullp = nullptr;
    MockMutex mut;
    auto lp = LockedPtr(nullp, std::unique_lock{mut});

    EXPECT_EQ(lp.transform(CValueBy10), score::cpp::optional<double>{});
    EXPECT_EQ(lp.transform(CValueBy10), score::cpp::nullopt);
}

TEST(LockedPtrTest, TransformRvalueRefNotNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that transform() on a non-null rvalue LockedPtr moves the handle into the callable and "
                   "returns the wrapped result.");

    IntWrapper obj{42};
    MockMutex mut;
    auto lp = LockedPtr(&obj, std::unique_lock{mut});

    EXPECT_EQ(std::move(lp).transform(MovePtr).value().get(), &obj);
}

TEST(LockedPtrTest, TransformRvalueRefNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description", "Check that transform() on a null rvalue LockedPtr returns an empty optional.");

    IntWrapper* nullp = nullptr;
    MockMutex mut;

    EXPECT_EQ(LockedPtr(nullp, std::unique_lock{mut}).transform(GetObj), score::cpp::optional<const IntWrapper*>{});
    EXPECT_EQ(LockedPtr(nullp, std::unique_lock{mut}).transform(CValueBy10), score::cpp::nullopt);
}

TEST(LockedPtrTest, AndThenLvalueRefNotNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that and_then() on a non-null lvalue LockedPtr invokes the callable and returns its "
                   "optional result.");

    IntWrapper obj{42};
    MockMutex mut;
    LockedPtr lockedptr(&obj, std::unique_lock{mut});

    EXPECT_EQ(lockedptr.and_then(OptValueBy10), score::cpp::optional{4.2});
    EXPECT_EQ(lockedptr.and_then(COptValueBy10), score::cpp::optional{4.2});

    auto result = lockedptr.and_then(OptValueBy10);
    ASSERT_TRUE((std::is_same_v<decltype(result), score::cpp::optional<double>>))
        << "and_then should return score::cpp::optional<double>";
}

TEST(LockedPtrTest, AndThenLvalueRefNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that and_then() on a null lvalue LockedPtr skips the callable and returns nullopt.");

    IntWrapper* nullp = nullptr;
    MockMutex mut;
    auto lp = LockedPtr(nullp, std::unique_lock{mut});

    bool is_invoked = false;
    auto opt_value_by_10_invocation_tracked = [&is_invoked](LPtr2IntW& value) {
        is_invoked = true;
        return OptValueBy10(value);
    };
    EXPECT_EQ(lp.and_then(opt_value_by_10_invocation_tracked), score::cpp::nullopt);
    EXPECT_FALSE(is_invoked);

    is_invoked = false;
    auto copt_value_by_10_invocation_tracked = [&is_invoked](const LPtr2IntW& value) {
        is_invoked = true;
        return COptValueBy10(value);
    };
    EXPECT_EQ(lp.and_then(copt_value_by_10_invocation_tracked), score::cpp::nullopt);
    EXPECT_FALSE(is_invoked);
}

TEST(LockedPtrTest, AndThenLvalueRefCallableReturnsNullopt)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that and_then() on a non-null lvalue LockedPtr propagates nullopt when the callable returns "
                   "empty and returns the value otherwise.");

    IntWrapper obj{-5};
    MockMutex mut;
    LockedPtr lockedptr(&obj, std::unique_lock{mut});

    EXPECT_EQ(lockedptr.and_then(ValueIfPositive), score::cpp::nullopt);

    obj.value = 10;
    EXPECT_EQ(lockedptr.and_then(ValueIfPositive), score::cpp::optional{10});
}

TEST(LockedPtrTest, AndThenConstLvalueRefNotNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that and_then() on a non-null const lvalue LockedPtr invokes the callable and returns its "
                   "optional result.");

    IntWrapper obj{42};
    MockMutex mut;
    const auto lockedptr = LockedPtr(&obj, std::unique_lock{mut});

    EXPECT_EQ(lockedptr.and_then(COptValueBy10), score::cpp::optional{4.2});

    auto result = lockedptr.and_then(COptValueBy10);
    ASSERT_TRUE((std::is_same_v<decltype(result), score::cpp::optional<double>>))
        << "and_then should return score::cpp::optional<double>";
}

TEST(LockedPtrTest, AndThenConstLvalueRefNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that and_then() on a null const lvalue LockedPtr skips the callable and returns nullopt.");

    IntWrapper* nullp = nullptr;
    MockMutex mut;
    const auto lp = LockedPtr(nullp, std::unique_lock{mut});

    bool is_invoked = false;
    auto copt_value_by_10_invocation_tracked = [&is_invoked](const LPtr2IntW& value) {
        is_invoked = true;
        return COptValueBy10(value);
    };
    EXPECT_EQ(lp.and_then(copt_value_by_10_invocation_tracked), score::cpp::nullopt);
    EXPECT_FALSE(is_invoked);
}

TEST(LockedPtrTest, AndThenConstLvalueRefCallableReturnsNullopt)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that and_then() on a non-null const lvalue LockedPtr propagates nullopt when the callable "
                   "returns empty and returns the value otherwise.");

    IntWrapper obj{-5};
    MockMutex mut;
    const auto lockedptr = LockedPtr(&obj, std::unique_lock{mut});

    EXPECT_EQ(lockedptr.and_then(CValueIfPositive), score::cpp::nullopt);

    obj.value = 10;
    EXPECT_EQ(lockedptr.and_then(CValueIfPositive), score::cpp::optional{10});
}

TEST(LockedPtrTest, AndThenRvalueRefNotNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that and_then() on a non-null rvalue LockedPtr moves ownership to the callable, returns its "
                   "optional result, and leaves the source handle null.");

    IntWrapper obj{42};
    MockMutex mut;
    auto lp = LockedPtr(&obj, std::unique_lock{mut});

    auto result = std::move(lp).and_then(OptMoveGet);

    ASSERT_TRUE((std::is_same_v<decltype(result), score::cpp::optional<IntWrapper*>>))
        << "and_then should return score::cpp::optional<IntWrapper*>";
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), &obj);
    EXPECT_FALSE(lp);
}

TEST(LockedPtrTest, AndThenRvalueRefNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description", "Check that and_then() on a null rvalue LockedPtr returns nullopt.");

    IntWrapper* nullp = nullptr;
    MockMutex mut;

    auto result = LockedPtr(nullp, std::unique_lock{mut}).and_then(OptMoveGet);

    EXPECT_EQ(result, score::cpp::nullopt);
}

TEST(LockedPtrTest, AndThenConstRvalueRefNotNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that and_then() on a non-null const rvalue LockedPtr invokes the callable and returns its "
                   "optional result.");

    IntWrapper obj{42};
    MockMutex mut;
    const auto lp = LockedPtr(&obj, std::unique_lock{mut});

    auto result = std::move(lp).and_then(COptValueBy10);

    ASSERT_TRUE((std::is_same_v<decltype(result), score::cpp::optional<double>>))
        << "and_then should return score::cpp::optional<double>";
    EXPECT_EQ(result, score::cpp::optional{4.2});
}

TEST(LockedPtrTest, AndThenConstRvalueRefNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that and_then() on a null const rvalue LockedPtr skips the callable and returns nullopt.");

    IntWrapper* nullp = nullptr;
    MockMutex mut;
    const auto lp = LockedPtr(nullp, std::unique_lock{mut});

    bool is_invoked = false;
    auto COptValueBy10InvocationTracked = [&is_invoked](const LPtr2IntW& lp_arg) {
        is_invoked = true;
        return COptValueBy10(lp_arg);
    };
    EXPECT_EQ(std::move(lp).and_then(COptValueBy10InvocationTracked), score::cpp::nullopt);
    EXPECT_FALSE(is_invoked);
}

TEST(LockedPtrTest, OrElseRvalueRefNonNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that or_else() on a non-null rvalue LockedPtr skips the fallback callable and preserves the "
                   "original pointer and lock.");

    IntWrapper obj{42};
    MockMutex mut;

    MockMutex fallback_mut;
    bool callable_invoked = false;

    auto result = LockedPtr(&obj, std::unique_lock{mut}).or_else([&]() {
        callable_invoked = true;
        return LPtr2IntW{nullptr, std::unique_lock{fallback_mut}};
    });

    EXPECT_FALSE(callable_invoked) << "or_else callable should not be invoked when pointer is non-null";
    ASSERT_TRUE((std::is_same_v<decltype(result), LPtr2IntW>)) << "or_else should return a LockedPtr";
    EXPECT_EQ(result.get(), &obj) << "or_else should preserve the non-null pointer";
    EXPECT_TRUE(mut.is_locked()) << "mut should be locked, held by the result LockedPtr";
    EXPECT_FALSE(fallback_mut.is_locked()) << "the fallback mutex should NOT be locked as the callable isn't invoked";
}

TEST(LockedPtrTest, OrElseLvalueRefNonNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that or_else() on a non-null lvalue LockedPtr skips the fallback callable and returns a "
                   "reference to the original handle.");

    IntWrapper obj{42};
    MockMutex mut;
    auto lp = LockedPtr(&obj, std::unique_lock{mut});

    MockMutex fallback_mut;
    auto fallback_lp = LPtr2IntW{nullptr, std::unique_lock{fallback_mut}};
    bool callable_invoked = false;

    auto& result = lp.or_else([&]() -> LPtr2IntW& {
        callable_invoked = true;
        return fallback_lp;
    });

    EXPECT_FALSE(callable_invoked) << "or_else callable should not be invoked when pointer is non-null";
    EXPECT_EQ(&result, &lp) << "or_else should return a reference to the original LockedPtr";
    EXPECT_EQ(result.get(), &obj) << "or_else should preserve the non-null pointer";
    EXPECT_TRUE(mut.is_locked()) << "mut should remain locked by the original LockedPtr";
    EXPECT_FALSE(fallback_mut.is_locked()) << "the null fallback LockedPtr should unlock its mutex on construction";
}

TEST(LockedPtrTest, OrElseLvalueRefNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that or_else() on a null lvalue LockedPtr invokes the fallback callable and returns a "
                   "reference to the locked fallback handle.");

    IntWrapper* nullp = nullptr;
    MockMutex mut;
    auto lp = LockedPtr(nullp, std::unique_lock{mut});

    IntWrapper fallback{99};
    MockMutex fallback_mut;
    auto fallback_lp = LPtr2IntW{&fallback, std::unique_lock{fallback_mut}};
    bool callable_invoked = false;

    auto& result = lp.or_else([&]() -> LPtr2IntW& {
        callable_invoked = true;
        return fallback_lp;
    });

    EXPECT_TRUE(callable_invoked) << "or_else callable should be invoked when pointer is null";
    EXPECT_EQ(&result, &fallback_lp) << "or_else should return the fallback LockedPtr reference";
    EXPECT_EQ(result.get(), &fallback) << "or_else should return the fallback pointer";
    EXPECT_FALSE(mut.is_locked()) << "the original null LockedPtr should unlock its mutex on construction";
    EXPECT_TRUE(fallback_mut.is_locked()) << "the fallback LockedPtr should retain its mutex";
}

TEST(LockedPtrTest, OrElseRvalueRefNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that or_else() on a null rvalue LockedPtr invokes the fallback callable, releases the "
                   "original mutex, and returns the locked fallback handle.");

    IntWrapper* nullp = nullptr;
    MockMutex mut;

    IntWrapper fallback{99};
    MockMutex fallback_mut;

    bool callable_invoked = false;
    auto result = LockedPtr(nullp, std::unique_lock{mut}).or_else([&]() {
        callable_invoked = true;
        return LPtr2IntW{&fallback, std::unique_lock{fallback_mut}};
    });

    EXPECT_TRUE(callable_invoked) << "or_else callable should be invoked when pointer is null";
    EXPECT_EQ(result.get(), &fallback) << "or_else should return the fallback pointer";
    EXPECT_FALSE(mut.is_locked()) << "the temporary source LockedPtr should release its mutex";
    EXPECT_TRUE(fallback_mut.is_locked()) << "the returned fallback LockedPtr should hold its mutex";
}

TEST(LockedPtrTest, OrElseRvalueRefNullReturnsFallbackLockedPtr)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that or_else() on a null rvalue LockedPtr returns a truthy fallback handle holding the "
                   "fallback mutex while the original mutex is unlocked.");

    IntWrapper* nullp = nullptr;
    MockMutex mut;

    IntWrapper fallback{99};
    MockMutex fallback_mut;
    bool callable_invoked = false;
    auto result = LockedPtr(nullp, std::unique_lock{mut}).or_else([&]() {
        callable_invoked = true;
        return LPtr2IntW{&fallback, std::unique_lock{fallback_mut}};
    });

    EXPECT_TRUE(callable_invoked) << "or_else callable should be invoked when pointer is null";
    EXPECT_TRUE(result) << "or_else should return a non-null fallback LockedPtr";
    EXPECT_EQ(result.get(), &fallback) << "or_else should return the guarded fallback object";
    EXPECT_FALSE(mut.is_locked()) << "the temporary source LockedPtr should release its mutex";
    EXPECT_TRUE(fallback_mut.is_locked()) << "the returned fallback LockedPtr should hold its mutex";
}

TEST(LockedPtrTest, OrElseRvalueRefReturnType)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that or_else() on a moved non-null LockedPtr returns a LockedPtr by value preserving the "
                   "original object and lock without invoking the fallback.");

    IntWrapper obj{42};
    MockMutex mut;
    auto lp = LockedPtr(&obj, std::unique_lock{mut});

    MockMutex fallback_mut;
    bool callable_invoked = false;
    auto result = std::move(lp).or_else([&]() {
        callable_invoked = true;
        return LPtr2IntW{nullptr, std::unique_lock{fallback_mut}};
    });

    EXPECT_FALSE(callable_invoked) << "or_else callable should not be invoked when pointer is non-null";
    ASSERT_TRUE((std::is_same_v<decltype(result), LPtr2IntW>)) << "or_else should return a LockedPtr";
    EXPECT_EQ(result.get(), &obj) << "or_else should preserve the non-null pointer";
    EXPECT_TRUE(mut.is_locked()) << "mut should be locked, held by the result LockedPtr";
    EXPECT_FALSE(fallback_mut.is_locked()) << "the fallback mutex should NOT be locked as the callable isn't invoked";
}

TEST(LockedPtrTest, OrElseConstLvalueRefNonNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that or_else() on a non-null const lvalue LockedPtr skips the fallback callable and returns "
                   "a const reference to the original handle.");

    IntWrapper obj{42};
    MockMutex mut;
    const auto lp = LockedPtr(&obj, std::unique_lock{mut});

    MockMutex fallback_mut;
    auto fallback_lp = LPtr2IntW{nullptr, std::unique_lock{fallback_mut}};

    bool callable_invoked = false;
    const auto& result = lp.or_else([&]() -> const LPtr2IntW& {
        callable_invoked = true;
        return fallback_lp;
    });

    EXPECT_FALSE(callable_invoked) << "or_else callable should not be invoked when pointer is non-null";
    EXPECT_EQ(result.get(), &obj) << "or_else should preserve the non-null pointer";
    EXPECT_EQ(&result, &lp) << "or_else should return a reference to the original LockedPtr";
    EXPECT_TRUE(mut.is_locked()) << "mut should remain locked by the original LockedPtr";
    EXPECT_FALSE(fallback_mut.is_locked()) << "the null fallback LockedPtr should unlock its mutex on construction";
}

TEST(LockedPtrTest, OrElseConstLvalueRefNull)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "boundary-values");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that or_else() on a null const lvalue LockedPtr invokes the fallback callable and returns a "
                   "const reference to the locked fallback handle.");

    IntWrapper* nullp = nullptr;
    MockMutex mut;
    const auto lp = LockedPtr(nullp, std::unique_lock{mut});

    IntWrapper fallback{99};
    MockMutex fallback_mut;
    auto fallback_lp = LPtr2IntW{&fallback, std::unique_lock{fallback_mut}};

    bool callable_invoked = false;
    const auto& result = lp.or_else([&]() -> const LPtr2IntW& {
        callable_invoked = true;
        return fallback_lp;
    });

    EXPECT_TRUE(callable_invoked) << "or_else callable should be invoked when pointer is null";
    EXPECT_EQ(result.get(), &fallback) << "or_else should return the fallback pointer";
    EXPECT_EQ(&result, &fallback_lp) << "or_else should return the fallback LockedPtr reference";
    EXPECT_FALSE(mut.is_locked()) << "the original null LockedPtr should unlock its mutex on construction";
    EXPECT_TRUE(fallback_mut.is_locked()) << "the returned fallback LockedPtr should hold its mutex";
}

TEST(LockedPtrTest, OrElseConstRvalueRefIsDisabled)
{
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "equivalence-classes");
    RecordProperty("PartiallyVerifies", "comp_req__concurrency__synchronized_access");
    RecordProperty("Description",
                   "Check that or_else() is disabled for const rvalue LockedPtr instances at compile time.");

    static_assert(!IsConstRvalueOrElseInvocable<ConstLockedPtrFallback>::value);
}

}  // namespace test
