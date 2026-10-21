# Luv Lang
[![Bilibili](https://img.shields.io/badge/Bilibili-00A2D8?style=flat-square&logo=bilibili&logoColor=white)](https://space.bilibili.com/589597433)  
**[English](README.md) | [简中](README.zh-Hans.md)**
## Build
`kawaii` is a **header-only library** with no third-party dependencies.  
## Usage
1. Create a `.cxx` source file in your project.
2. **Before including the header**, define the `KAWAII_IMPLEMENTATION` macro.
```c
#define KAWAII_IMPLEMENTATION
#include "kawaii/kawaii.hxx"
```
## Configuration Macros
Must be defined before each `#include "kawaii/kawaii.hxx"`.
| Name | Description |
| :--- | :--- |
| `KAWAII_XXX` | XXX |
## Contractual UB
The undefined behavior below is triggered only when the caller violates a precondition; it is not introduced by the implementation.
- `fixed_string`: `pos`, length and capacity must satisfy their preconditions; no out-of-range operation on an empty string. A `const CharT*` argument must be non-null and terminated by `CharT{}`. Violation is UB.
- `fixed_function`: the target callable must satisfy `sizeof <= Capacity`, `alignof <= Alignment`, be copy constructible, and have `noexcept` move constructor and destructor. Violation is UB.
- `fixed_vector`: subscript, position or capacity out of range (other than through `at()`), or iterators that do not belong to the container, are UB. Constant evaluation is only available for plain types (trivially destructible **and** trivially default constructible), and it requires the element type itself to be usable in constant evaluation.
- `intrusive_ptr`: `T` must derive from `enable_intrusive_from_this`, so the counter lives in the object (violation is ill-formed). The counters `intrusive_ref_counter` / `atomic_intrusive_ref_counter` are inherited as public bases of `enable_intrusive_from_this_t` (so `T` reaches the counter through `enable_intrusive_from_this`), are not `final`, and carry a virtual destructor, so the user type does not need a hand-written virtual destructor; `dynamic_pointer_cast` and deletion through a base-typed `intrusive_ptr` are therefore safe. Counter methods are named `intrusive_use_count()` / `intrusive_add_ref()` / `intrusive_release()` (the public `intrusive_ptr::use_count()` keeps its `shared_ptr`-style name). The non-atomic counter version must not be shared across threads; `intrusive_from_this` may only be called on an object created with `new` and already owned by an `intrusive_ptr`; `operator*`/`operator->` on a null pointer are UB (`get()` and `operator bool` are safe); a cast must keep the same counter subobject reachable from the result type, otherwise `use_count()` and `intrusive_release()` are UB; `unique_ptr` takeover requires a count of 0, and `(T*, false)` / `reset(p, false)` adopt a reference the caller already owns without incrementing it. Violation is UB.
- `intrusive_ptr` scope: no `weak_ptr` equivalent, no custom deleter or allocator, no `make_shared` fused allocation (the count already lives in the object), no `std::atomic<std::shared_ptr>` specialization, and no aliasing constructor (an alias would need a second stored counter pointer).
## License
`kawaii` is licensed under the [MIT License](LICENSE).
