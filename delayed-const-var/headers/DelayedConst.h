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
class DelayedConst
{
public:
    DelayedConst() = default;
    DelayedConst(T const &);
    DelayedConst(T &&);

    DelayedConst(DelayedConst<T> const &other) = default;
    DelayedConst(DelayedConst<T> &&other) = default;

    DelayedConst<T> &operator=(DelayedConst<T> const &);
    DelayedConst<T> &operator=(DelayedConst<T> &&);

    T const &operator*() const noexcept;
    T const &Get() const noexcept;
    const T *operator->() const noexcept;

    T const &operator=(T const &);
    T const &operator=(T &&);
    void Set(T const &);
    void Set(T &&);

    void Lock();

private:
    void RaiseIfLocked(std::string const &msg) const;
    bool locked = false;
    T val{};
};

// impl
template <typename T>
DelayedConst<T>::DelayedConst(T const &v) : val(v) {}

template <typename T>
DelayedConst<T>::DelayedConst(T &&v) : val(std::move(v)) {}

template <typename T>
DelayedConst<T> &DelayedConst<T>::operator=(DelayedConst<T> const &other)
{
    RaiseIfLocked("Attempting to assign to a locked variable");
    if (this != &other)
    {
        val = other.val; // may throw, don't lock yet
        locked = other.locked;
    }
    return *this;
}

template <typename T>
DelayedConst<T> &DelayedConst<T>::operator=(DelayedConst<T> &&other)
{
    RaiseIfLocked("Attempting to assign to a locked variable");
    if (this != &other)
    {
        val = std::move(other.val);
        locked = other.locked; // not worth moving a bool
    }
    return *this;
}

template <typename T>
T const &DelayedConst<T>::operator*() const noexcept
{
    return Get();
}

template <typename T>
T const &DelayedConst<T>::Get() const noexcept
{
    return val;
}

template <typename T>
T const *DelayedConst<T>::operator->() const noexcept
{
    return &val;
}

template <typename T>
T const &DelayedConst<T>::operator=(T const &v)
{
    Set(v);
    return Get();
}

template <typename T>
T const &DelayedConst<T>::operator=(T &&v)
{
    Set(std::move(v));
    return Get();
}

template <typename T>
void DelayedConst<T>::Set(T const &v)
{
    RaiseIfLocked("Attempting to set a locked variable");
    val = v;
}

template <typename T>
void DelayedConst<T>::Set(T &&v)
{
    RaiseIfLocked("Attempting to set a locked variable");
    val = std::move(v);
}

template <typename T>
void DelayedConst<T>::Lock()
{
    if (locked)
    {
        throw AlreadyLockedException{"DelayedConst double locked"};
    }
    locked = true;
}

template <typename T>
void DelayedConst<T>::RaiseIfLocked(std::string const &msg) const
{
    if (locked)
    {
        throw ModifyConstException{msg};
    }
}