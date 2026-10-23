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
- `fixed_list`/`fixed_forward_list`：容量满时的插入、空容器上的 `front`/`back`/`pop_*`/`erase`（含 `erase_after(before_begin())` 于空容器），以及外来迭代器，均为 UB。`splice`/`splice_after`/`merge` 还要求两个容器共用同一节点池（即 `&other == this`）；跨对象调用、目标池装不下两个序列，或 `merge` 前未排序，均为 UB。由于节点池内联在各对象中，同池意味着 `other` 就是 `*this`，因此 `merge` 与传入 `*this` 的整容器 `splice`/`splice_after` 均为无操作。`fixed_forward_list` 额外提供 O(1) 的 `size()`，这是相对 `std::forward_list` 唯一有意的接口扩展。
- `fixed_unordered_set`/`fixed_unordered_map`：满容量且需要新建节点时的插入（`insert`/`emplace`/`try_emplace`/`operator[]`）、`at()` 之外查询不存在的键、外来迭代器/区间/键，以及向 `erase` 传入本容器的 `end()`，均为 UB。两者采用链地址法与内联节点池 + 内联桶数组：`bucket_count() == capacity() == max_size() == Capacity`，`max_load_factor()` 固定为 1.0，不 rehash、不扩容。
- `fixed_set`/`fixed_multiset`/`fixed_map`/`fixed_multimap`：满容量且需要新建节点时的插入（`insert`/`emplace`/`try_emplace`/`operator[]`）、`at()` 之外查询不存在的键、外来迭代器/区间/键、向 `erase` 传入本容器的 `end()`，以及 `key_comp` 不满足严格弱序，均为 UB。四者共用同一份 AVL 树内核（内联节点池 + 复用 `left` 的自由链 + parent 指针中序迭代器），`capacity() == max_size() == Capacity`，不扩容；插入先搜索再断言容量，因此满容量时插入已存在的键不会触发断言。
- `intrusive_ptr`：`T` 必须派生自 `enable_intrusive_from_this`，计数因此位于对象内（违反为编译期错误）。计数器 `intrusive_ref_counter` / `atomic_intrusive_ref_counter` 作为 `enable_intrusive_from_this_t` 的公有基类被继承（即 `T` 经 `enable_intrusive_from_this` 触达计数器），不再是 `final`，且自带虚析构函数，因此用户类型无需手写虚析构；`dynamic_pointer_cast` 与经基类指针删除均安全。计数器方法名为 `intrusive_use_count()` / `intrusive_add_ref()` / `intrusive_release()`（公开的 `intrusive_ptr::use_count()` 仍沿用 `shared_ptr` 风格的名字）。非 atomic 计数器版本不可跨线程共享；`intrusive_from_this` 只可对由 `new` 创建且已被 `intrusive_ptr` 持有的对象调用；对空指针使用 `operator*`/`operator->` 为 UB（`get()` 与 `operator bool` 安全）；任何 cast 都必须让结果类型仍能触达同一计数器子对象，否则 `use_count()` 与 `intrusive_release()` 为 UB；`unique_ptr` 接管要求计数为 0，`(T*, false)` / `reset(p, false)` 接管的是调用方已持有的那份引用、不再自增。用户类型必须以 **public 且非虚** 的方式继承 `enable_intrusive_from_this`（私有继承或虚继承会让回删的 `static_cast` 非法）。违反即 UB。
- `intrusive_ptr` 范围：不提供 `weak_ptr` 等价物、自定义 deleter/allocator、`make_shared` 的控制块合并分配（计数本就位于对象内）、`std::atomic<std::shared_ptr>` 特化，以及 aliasing constructor（别名需要额外保存一个计数指针）。
- `intrusive_list`/`intrusive_forward_list`：元素必须以**公有继承**方式继承对应 hook（`intrusive_list_node_t`/`intrusive_forward_list_node_t`）；一个元素若要同时进多个侵入式容器，必须为每个容器使用**不同的 hook 派生类型**。元素必须比容器活得久，且必须在被销毁前先从容器中摘除——销毁仍挂链的元素会让容器留下悬垂链接（UB）。同一元素不得同时挂在两个使用**同一 hook 类型**的容器里，且传给 `push_*`/`insert`/`insert_after` 的元素必须处于 free 状态（未通过该 hook 挂在任何容器上）。`erase`/`pop_*`/`clear` 只重接指针、**不销毁元素**；容器不分配、不构造、不拷贝/移动元素，因此不提供拷贝/移动、`emplace*`、`assign`/`resize`。遍历期间插入/删除为 UB，`remove(value)` 按地址摘除、且该元素必须挂在本容器上，`merge` 要求两侧已排序，`sort` 要求严格弱序，位置参数（`pos`、`first`/`last`、`splice`/`splice_after` 的 `it`）必须属于所声明的容器，解引用 `end()` 为 UB。**不做 `auto_unlink`，析构里也没有 assert**。
- `intrusive_set`/`intrusive_multiset`/`intrusive_map`/`intrusive_multimap`：元素必须以**公有且非虚**方式继承对应 hook（set 两支用 `intrusive_set_node_t`，map 两支用 `intrusive_map_node_t`；`intrusive_multiset_node_t`/`intrusive_multimap_node_t` 是同一 hook 的别名）。元素必须比容器活得久，且必须在被销毁前先从容器中摘除——销毁仍挂在树上的元素会留下悬垂链接（UB）。同一元素不得同时挂在两个使用**同一 hook 族**的容器里；多重归属必须为每个容器使用不同的 hook 类型（例如 `intrusive_set_node_t` + `intrusive_list_node_t`），且传给 `insert(T&)` 的元素必须处于 free 状态（未通过该 hook 挂在任何容器上）。`erase`/`clear` 只重接指针、**不销毁元素**；容器只保存根指针、size 与比较器，不分配、不构造、不拷贝/移动元素，因此不提供拷贝/移动、`emplace*`、`assign`、`operator[]`/`at`，`intrusive_map` 也不提供 `insert_or_assign`/`try_emplace`（无法凭空创建元素）。map 两支接受 `KeyOfValue` 策略，其 `key_type` 可由策略提供，也可从其调用运算符的返回类型推导。遍历期间插入/删除为 UB，`key_comp` 必须满足严格弱序，迭代器与元素必须属于所声明的容器，解引用 `end()` 为 UB。**不做 `auto_unlink`，析构里也没有 assert**。
- `intrusive_unordered_set`/`intrusive_unordered_multiset`/`intrusive_unordered_map`/`intrusive_unordered_multimap`：元素必须以**公有继承**方式继承对应 hook（set 两支用 `intrusive_unordered_set_node_t`，map 两支用 `intrusive_unordered_map_node_t`；`intrusive_unordered_multiset_node_t`/`intrusive_unordered_multimap_node_t` 是同一 hook 的别名）。元素必须比容器活得久，且必须在被销毁前先从容器中摘除；同一元素不得同时挂在两个使用**同一 hook 族**的容器里，传给 `insert(T&)` 的元素必须处于 free 状态（未通过该 hook 挂在任何容器上）。`erase`/`clear` 只摘链、**不销毁元素**。与 `fixed_unordered_*` 不同，桶数组**动态分配且会增长**：插入使 `m_size + 1 > bucket_count() * max_load_factor()` 时桶数**倍增并 rehash**，rehash **只重接链、不搬动元素**，因此元素地址不变，但迭代器失效（`rehash`/`reserve` 同样使迭代器失效；分配失败抛 `std::bad_alloc`）。容器只保存桶数组、桶数、元素计数、哈希、相等谓词与最大负载因子，不分配、不构造、不拷贝/移动元素，因此不提供拷贝/移动（它们是视图）、`emplace*`、`assign`、`operator[]`/`at`/`insert_or_assign`/`try_emplace`。`rehash` 会断言桶数足够，并对 unique 形态断言不会引入重复键。遍历期间插入/删除为 UB，迭代器与元素必须属于所声明的容器，解引用 `end()` 为 UB。**不做 `auto_unlink`，析构里也没有 assert**（只释放桶数组）。
- `safe_ptr`：对象必须以**公有且非虚**方式继承 `safe_object_t<T>`（CRTP，`T` 为自身）；`safe_ptr` **不拥有**对象、不参与生命周期管理，只保证对象被销毁后自动置空；**线程不安全**（同一对象的 `safe_ptr` 不得跨线程并发登记/注销）；`safe_object_t<T>` 的引用链是**对象级别**的，对象被拷贝/移动时新对象从空引用链开始、不继承旧引用链；与裸指针一样可隐式转换为 `T*`；由 `T*` 构造是 `explicit` 的，要写 `safe_ptr p{ raw };`（赋值 `p = raw` 不受影响）。两个 `safe_ptr` 之间的比较（`==`/`!=`/`<`/`<=`/`>`/`>=`）比较所指向的地址，其中 `<`/`<=`/`>`/`>=` 经 `std::less`，因此是**全序**；与裸指针或 `nullptr` 比较走内置指针语义：`==`/`!=` 对两者都可用，但序比较**不能**与 `nullptr` 进行；对空指针使用 `operator*`/`operator->` 为 UB（`get()` 与 `operator bool` 安全）；在同一对象上登记/注销 `safe_ptr` 期间销毁该对象是 UB（先销毁 `safe_ptr`，或让对象先析构）。
## 许可证
`kawaii`使用[MIT License](LICENSE)。
