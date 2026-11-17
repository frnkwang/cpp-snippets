#include <stdexcept>
#include <string>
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
    DelayedConst(T const &v) noexcept(std::is_nothrow_copy_constructible_v<T>)
        requires std::copy_constructible<T>
        : val(v)
    {
    }
    DelayedConst(T &&v) noexcept(std::is_nothrow_move_constructible_v<T>)
        requires std::move_constructible<T>
        : val(std::move(v))
    {
    }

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

    T const &operator*() const noexcept { return Get(); }
    T const &Get() const noexcept { return val; }
    const T *operator->() const noexcept { return &val; }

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