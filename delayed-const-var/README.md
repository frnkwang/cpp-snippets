# delayed-const-var

Sometimes I find myself wanting a const var but not knowing what to set it to until later (eg, reading a config from somewhere). This is a simple wrapper that allows you to set a variable to whatever you need and then lock it later.

I am aware that this problem is solvable in a different way using immediately-invoked lambdas, eg:

```
const auto config = [&]() {
    Config c;
    c.LoadFromDisk();
    return c;
}();
```

but this is still an interesting exercise to try. It helped me review copy constructors and move constructors a bit.

### Usage

- Construct, get, and set freely prior to locking
- Lock with Lock()
- After locking, getting is allowed, but setting raises a runtime error

### Choices

- Can implicitly construct a DelayedConst\<T\> from a T
- Can assign T to a DelayedConst\<T\>
- Can use operator=, operator\*, operator-> with T
- Double-locking raises a runtime error
- Moving a DelayedConst\<T\> destroys it entirely (unlike moving a standard const)
- Self-assigning a locked object still throws
- emplace requires either a nothrow ctor or a move assignment

### Tests

Uses catch2
