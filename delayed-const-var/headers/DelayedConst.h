#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

class ModifyConstException : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

class AlreadyLockedException : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

/*
Variable that can be made const at a later time with Lock().
Effectively turns compile-time const into runtime const.
Raises exceptions when trying to modify a locked DelayedConst.
*/
template <typename T>
    requires(!std::is_const_v<T> && !std::is_reference_v<T> && std::destructible<T>)
class DelayedConst
{
public:
    // DelayedConst-based constructors
    DelayedConst() = default;
    DelayedConst(DelayedConst<T> const &other) = default;
    DelayedConst(DelayedConst<T> &&other) = default;

    // T-based constructors
    template <typename... Args>
        requires(sizeof...(Args) > 0) &&
                (!std::same_as<std::remove_cvref_t<Args>, DelayedConst> && ...) && // DelayedConst is not an arg
                std::constructible_from<T, Args...>
    // Only allow explicit DelayedConst construction from args
    explicit(sizeof...(Args) != 1 || !(std::convertible_to<Args, T> && ...))
        // Use Args&& and forward args to allow move args to ctor
        DelayedConst(Args &&...args) noexcept(std::is_nothrow_constructible_v<T, Args...>)
        : val(std::forward<Args>(args)...)
    {
    }

    template <typename... Args>
        requires std::constructible_from<T, Args...>
    T const &emplace(Args &&...args)
    {
        RaiseIfLocked("Attempting to emplace a locked variable");
        if constexpr (std::is_nothrow_constructible_v<T, Args...>)
        {
            std::destroy_at(&val);
            std::construct_at(&val, std::forward<Args>(args)...);
        }
        else
        {
            // can't construct in place safely, will have to try move assigning
            static_assert(std::is_move_assignable_v<T>,
                          "Potentially-throwing emplace requires T to be move-assignable for exception safety");
            val = T(std::forward<Args>(args)...);
        }
        return val;
    }

    // assignment operators
    DelayedConst<T> &operator=(DelayedConst<T> const &other)
        requires std::is_copy_assignable_v<T>
    {
        RaiseIfLocked("Attempting to assign to a locked variable");
        if (this != &other)
        {
            val = other.val; // may throw, don't lock yet
            locked = other.locked;
        }
        return *this;
    }
    DelayedConst<T> &operator=(DelayedConst<T> &&other)
        requires std::is_move_assignable_v<T>
    {
        RaiseIfLocked("Attempting to assign to a locked variable");
        if (this != &other)
        {
            val = std::move(other.val);
            locked = other.locked; // not worth moving a bool
        }
        return *this;
    }

    // Get operators
    T const &operator*() const noexcept { return Get(); }
    T const &Get() const noexcept { return val; }
    const T *operator->() const noexcept { return &val; }

    // Comparison operators (bypass a Get)
    // <=> does not define ==, so we define ourselves
    auto operator<=>(T const &other) const
        noexcept(noexcept(std::compare_weak_order_fallback(val, other)))
        requires std::invocable<decltype(std::compare_weak_order_fallback), T const &, T const &>
    {
        return std::compare_weak_order_fallback(val, other);
    }
    auto operator<=>(DelayedConst<T> const &other) const
        noexcept(noexcept(std::compare_weak_order_fallback(val, other.val)))
        requires std::invocable<decltype(std::compare_weak_order_fallback), T const &, T const &>
    {
        return std::compare_weak_order_fallback(val, other.val);
    }
    bool operator==(T const &other) const
        noexcept(noexcept(val == other))
        requires std::equality_comparable<T>
    {
        return val == other;
    }
    bool operator==(DelayedConst<T> const &other) const
        noexcept(noexcept(val == other.val))
        requires std::equality_comparable<T>
    {
        return operator==(other.val);
    }

    // Assignment operators
    T const &operator=(T const &v)
        requires std::is_copy_assignable_v<T>
    {
        Set(v);
        return Get();
    }
    T const &operator=(T &&v)
        requires std::is_move_assignable_v<T>
    {
        Set(std::move(v));
        return Get();
    }
    void Set(T const &v)
        requires std::is_copy_assignable_v<T>
    {
        RaiseIfLocked("Attempting to set a locked variable");
        val = v;
    }
    void Set(T &&v)
        requires std::is_move_assignable_v<T>
    {
        RaiseIfLocked("Attempting to set a locked variable");
        val = std::move(v);
    }

    // Locking mechanism
    void Lock()
    {
        if (locked)
        {
            throw AlreadyLockedException{"DelayedConst double locked"};
        }
        locked = true;
    }

private:
    void RaiseIfLocked(std::string const &msg) const
    {
        if (locked)
        {
            throw ModifyConstException{msg};
        }
    }
    bool locked = false;
    T val{};
};