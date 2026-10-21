# kawaii
[![Bilibili](https://img.shields.io/badge/Bilibili-00A2D8?style=flat-square&logo=bilibili&logoColor=white)](https://space.bilibili.com/589597433)  
**[English](README.md) | [简中](README.zh-Hans.md)**
## 构建
`kawaii`是一个**纯头文件库**，无任何第三方依赖。  
## 使用
1. 在项目中创建一个`.cxx`源文件。
2. **在包含头文件之前**，定义`KAWAII_IMPLEMENTATION`宏。
```c
#define KAWAII_IMPLEMENTATION
#include "kawaii/kawaii.hxx"
```
## 配置宏
要在每个 `#include "kawaii/kawaii.hxx"` 前定义。
| 名称 | 说明 |
| :--- | :--- |
| `KAWAII_XXX` | XXX |
## 契约性 UB
以下 UB 由调用方违反前置条件触发，并非实现引入。
- `fixed_string`：`pos`、长度与容量必须满足前置条件，不得对空串做越界操作；传入的 `const CharT*` 必须非空且以 `CharT{}` 结尾，违反即 UB。
- `fixed_function`：目标可调用对象必须满足 `sizeof <= Capacity`、`alignof <= Alignment`、可拷贝且移动/析构 `noexcept`，违反即 UB。
- `fixed_vector`：`at()` 之外的下标、position、容量越界，或迭代器不来自本容器，均为 UB；只有平凡类型（平凡析构**且**平凡默认构造）才有常量求值能力，且要求元素类型本身可常量求值。
- `intrusive_ptr`：非 atomic 计数器版本不可跨线程共享；`intrusive_from_this` 只可对由 `new` 创建且由 `intrusive_ptr` 管理的对象调用，违反即 UB。
- `iallocator`：注入的分配器对象必须比使用它的容器活得久，违反即 UB。
## 许可证
`kawaii`使用[MIT License](LICENSE)。
