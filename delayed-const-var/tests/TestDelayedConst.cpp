#include <catch2/catch_test_macros.hpp>
#include "DelayedConst.h"

#include <atomic>
#include <compare>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// --- Helper Types for Edge Cases ---

struct NonCopyable
{
    int x;
    explicit NonCopyable(int v = 0) noexcept : x(v) {}
    NonCopyable(NonCopyable const &) = delete;
    NonCopyable &operator=(NonCopyable const &) = delete;
    NonCopyable(NonCopyable &&) = default;
    NonCopyable &operator=(NonCopyable &&) = default;
};

struct NonMovable
{
    int x;
    explicit NonMovable(int v = 0) noexcept : x(v) {}
    NonMovable(NonMovable const &) = delete;
    NonMovable &operator=(NonMovable const &) = delete;
    NonMovable(NonMovable &&) = delete;
    NonMovable &operator=(NonMovable &&) = delete;
};

struct LegacyComparable
{
    int x;
    bool operator==(LegacyComparable const &other) const { return x == other.x; }
    bool operator<(LegacyComparable const &other) const { return x < other.x; }
};

struct ThrowOnCopy
{
    int x;
    bool should_throw = false;
    ThrowOnCopy(int v = 0, bool t = false) : x(v), should_throw(t) {}
    ThrowOnCopy(ThrowOnCopy const &other) : x(other.x), should_throw(other.should_throw)
    {
        if (other.should_throw)
            throw std::runtime_error("Copy failed");
    }
    ThrowOnCopy &operator=(ThrowOnCopy const &other)
    {
        if (other.should_throw)
            throw std::runtime_error("Copy assignment failed");
        x = other.x;
        should_throw = other.should_throw;
        return *this;
    }
    ThrowOnCopy(ThrowOnCopy &&) noexcept = default;
    ThrowOnCopy &operator=(ThrowOnCopy &&) noexcept = default;
};

struct ThrowOnConstruct
{
    int x;
    ThrowOnConstruct(int v = 0) noexcept : x(v) {}
    ThrowOnConstruct(int, bool throw_now) : x(999)
    {
        if (throw_now)
            throw std::runtime_error("Construction failed");
    }
};

// --- Compile-Time Constraint & Trait Verification ---

static_assert(std::is_default_constructible_v<DelayedConst<int>>);
static_assert(std::is_copy_constructible_v<DelayedConst<int>>);
static_assert(std::is_move_constructible_v<DelayedConst<int>>);

static_assert(!std::is_copy_constructible_v<DelayedConst<NonCopyable>>);
static_assert(!std::is_copy_assignable_v<DelayedConst<NonCopyable>>);
static_assert(std::is_move_constructible_v<DelayedConst<NonCopyable>>);
static_assert(std::is_move_assignable_v<DelayedConst<NonCopyable>>);

static_assert(!std::is_copy_constructible_v<DelayedConst<NonMovable>>);
static_assert(!std::is_move_constructible_v<DelayedConst<NonMovable>>);

// --- Runtime Unit Tests ---

TEST_CASE("Construction and Getters", "[construction]")
{
    SECTION("Default constructor zero-initializes primitives")
    {
        DelayedConst<int> d;
        REQUIRE(d.Get() == 0);
        REQUIRE(*d == 0);
    }

    SECTION("Variadic forwarding constructor builds T in-place")
    {
        DelayedConst<std::string> s(5, 'a');
        REQUIRE(*s == "aaaaa");
        REQUIRE(s->size() == 5);

        DelayedConst<std::pair<int, std::string>> p(42, "answer");
        REQUIRE(p->first == 42);
        REQUIRE(p->second == "answer");
    }

    SECTION("Forwarding constructor does not hijack copy constructor on non-const source")
    {
        DelayedConst<int> original(10);
        original.Lock();

        // Must invoke copy constructor (preserving lock), not variadic template
        DelayedConst<int> copy(original);
        REQUIRE(*copy == 10);
        REQUIRE_THROWS_AS(copy.Set(20), ModifyConstException);
    }
}

TEST_CASE("Mutation before and after Lock", "[mutation][lock]")
{
    DelayedConst<std::string> val("initial");

    SECTION("Can freely modify via Set, operator=, and emplace before Lock")
    {
        val.Set("updated");
        REQUIRE(*val == "updated");

        std::string moved_str = "moved_in";
        val.Set(std::move(moved_str));
        REQUIRE(*val == "moved_in");

        val = std::string("assigned");
        REQUIRE(*val == "assigned");

        auto const &ref = val.emplace(4, 'z');
        REQUIRE(ref == "zzzz");
        REQUIRE(*val == "zzzz");
    }

    SECTION("Chained assignment works and returns const reference")
    {
        DelayedConst<int> a(1);
        DelayedConst<int> b(2);
        a = b = 99;
        REQUIRE(*a == 99);
        REQUIRE(*b == 99);
    }

    SECTION("Locking prevents all modifications and double-locking")
    {
        val.Lock();

        REQUIRE_THROWS_AS(val.Lock(), AlreadyLockedException);
        REQUIRE_THROWS_AS(val.Set("fail"), ModifyConstException);

        std::string tmp = "fail";
        REQUIRE_THROWS_AS(val.Set(std::move(tmp)), ModifyConstException);
        REQUIRE_THROWS_AS(val = std::string("fail"), ModifyConstException);
        REQUIRE_THROWS_AS(val = std::move(tmp), ModifyConstException);
        REQUIRE_THROWS_AS(val.emplace(3, 'x'), ModifyConstException);

        // Original value remains intact
        REQUIRE(*val == "initial");
    }
}

TEST_CASE("Copy and Move Semantics (Option B)", "[copy][move]")
{
    SECTION("Copying an unlocked DelayedConst keeps target unlocked")
    {
        DelayedConst<int> a(10);
        DelayedConst<int> b = a;
        b.Set(20);
        REQUIRE(*a == 10);
        REQUIRE(*b == 20);
    }

    SECTION("Copying a locked DelayedConst transfers lock state")
    {
        DelayedConst<int> a(10);
        a.Lock();

        DelayedConst<int> b = a;
        REQUIRE(*b == 10);
        REQUIRE_THROWS_AS(b.Set(20), ModifyConstException);
    }

    SECTION("Moving a locked DelayedConst transfers value and lock state")
    {
        DelayedConst<std::string> a("secret");
        a.Lock();

        DelayedConst<std::string> b = std::move(a);
        REQUIRE(*b == "secret");
        REQUIRE_THROWS_AS(b.Set("hack"), ModifyConstException);
    }

    SECTION("Assigning into a locked DelayedConst throws even on self-assignment")
    {
        DelayedConst<int> a(10);
        DelayedConst<int> b(20);
        a.Lock();

        REQUIRE_THROWS_AS(a = b, ModifyConstException);
        REQUIRE_THROWS_AS(a = std::move(b), ModifyConstException);

        DelayedConst<int> &self = a;
        REQUIRE_THROWS_AS(a = self, ModifyConstException);
        REQUIRE_THROWS_AS(a = std::move(self), ModifyConstException);
        REQUIRE(*a == 10);

        DelayedConst<int> &alias = a;
        REQUIRE_THROWS_AS(a = std::move(alias), ModifyConstException);
        REQUIRE(*a == 10);
    }

    SECTION("Assigning a locked source into an unlocked target locks the target")
    {
        DelayedConst<int> unlocked(1);
        DelayedConst<int> locked(2);
        locked.Lock();

        unlocked = locked;
        REQUIRE(*unlocked == 2);
        REQUIRE_THROWS_AS(unlocked.Set(3), ModifyConstException);
    }
}

TEST_CASE("Non-Copyable and Non-Movable Types", "[constraints][emplace]")
{
    SECTION("Move-only types (std::unique_ptr) work without copy operations")
    {
        DelayedConst<std::unique_ptr<int>> ptr(std::make_unique<int>(42));
        REQUIRE(**ptr == 42);

        ptr.emplace(std::make_unique<int>(100));
        REQUIRE(**ptr == 100);

        ptr.Lock();
        REQUIRE_THROWS_AS(ptr.emplace(std::make_unique<int>(200)), ModifyConstException);
        REQUIRE(**ptr == 100);
    }

    SECTION("Non-movable types (NonMovable / std::atomic) can be constructed and emplaced")
    {
        DelayedConst<NonMovable> nm(10);
        REQUIRE(nm->x == 10);

        nm.emplace(25);
        REQUIRE(nm->x == 25);

        nm.Lock();
        REQUIRE_THROWS_AS(nm.emplace(30), ModifyConstException);
        REQUIRE(nm->x == 25);

        DelayedConst<std::atomic<int>> atom(5);
        REQUIRE(atom->load() == 5);
        atom.emplace(15);
        REQUIRE(atom->load() == 15);
    }
}

TEST_CASE("Exception Safety Guarantees", "[exceptions]")
{
    SECTION("Strong exception guarantee when copy assignment throws")
    {
        DelayedConst<ThrowOnCopy> target(ThrowOnCopy(10, false));
        DelayedConst<ThrowOnCopy> bad_source(ThrowOnCopy(99, true));
        bad_source.Lock();

        REQUIRE_THROWS_AS(target = bad_source, std::runtime_error);
        // Target must retain old value AND remain unlocked
        REQUIRE(target->x == 10);
        REQUIRE_NOTHROW(target.Set(ThrowOnCopy(20, false)));
        REQUIRE(target->x == 20);
    }

    SECTION("Throwing emplace leaves existing object valid")
    {
        DelayedConst<ThrowOnConstruct> obj(42);
        REQUIRE_THROWS_AS(obj.emplace(99, true), std::runtime_error);
        REQUIRE(obj->x == 42);
    }
}

TEST_CASE("Comparison Operators", "[comparisons]")
{
    SECTION("Standard three-way and equality comparisons")
    {
        DelayedConst<int> a(10);
        DelayedConst<int> b(10);
        DelayedConst<int> c(20);
        b.Lock(); // Lock state should not affect value equality

        REQUIRE(a == b);
        REQUIRE(a != c);
        REQUIRE(a < c);
        REQUIRE(c > a);
        REQUIRE(a <= b);
        REQUIRE(c >= b);

        // Comparisons directly with T (both left and right sides)
        REQUIRE(a == 10);
        REQUIRE(10 == a);
        REQUIRE(a != 20);
        REQUIRE(20 != a);
        REQUIRE(a < 20);
        REQUIRE(5 < a);
    }

    SECTION("Legacy types defining only == and < still work via compare_three_way")
    {
        DelayedConst<LegacyComparable> x(LegacyComparable{1});
        DelayedConst<LegacyComparable> y(LegacyComparable{2});

        REQUIRE(x != y);
        REQUIRE(x < y);
        REQUIRE(y > x);
        REQUIRE(x < LegacyComparable{5});
    }
}