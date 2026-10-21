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
- `intrusive_ptr`: the non-atomic counter version must not be shared across threads; `intrusive_from_this` may only be called on objects created with `new` and managed by an `intrusive_ptr`. Violation is UB.
- `iallocator`: the injected allocator object must outlive every container that uses it. Violation is UB.
## License
`kawaii` is licensed under the [MIT License](LICENSE).
