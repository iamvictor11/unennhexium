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

### 1. 通用
- **越界下标 / position**（`at()` 之外，不做检查）→ UB。
- **外来迭代器 / 区间 / 键 / 位置参数** → UB。
- **向 `erase` 传本容器的 `end()`** → UB；**解引用 `end()`** → UB。
- **遍历中插入或删除**（结构变动）→ UB。
- **比较器 / `key_comp` / 排序谓词不满足严格弱序** → UB。
- `at()` 是唯一带检查的访问器，其余一律信任调用方。

### 2. 定长容器
- **满容量插入**且需新建元素 / 节点（`insert` / `emplace` / `try_emplace` / `operator[]`）→ UB。
- **满容量时插入已存在的键**：不新建节点，先搜索后断言，**不触发断言**。
- **空容器上 `front` / `back` / `pop_*` / `erase`** → UB（含空容器 `erase_after(before_begin())`）。
- **跨对象的 `splice` / `splice_after` / `merge`** → UB：节点池内联，同池即 `&other == this`。
- **`splice` / `merge` 传入 `*this`**：同池 = 同一对象，因此是无操作。
- **目标池装不下两个序列** → UB。
- **`fixed_string`**：`pos` / 长度 / 容量前置条件，或对空串做越界操作 → UB。
- **`fixed_string`**：`const CharT*` 为空或非 `CharT{}` 结尾 → UB。
- **`fixed_vector` 常量求值**：仅平凡类型（平凡析构**且**平凡默认构造），且元素类型本身可常量求值。
- `fixed_forward_list` 额外提供 O(1) `size()`，是相对 `std::forward_list` 唯一有意的扩展。
- `fixed_unordered_*`：内联链地址法桶 + 内联节点池；`bucket_count() == capacity() == max_size() == Capacity`，负载因子固定 1.0，不 rehash、不扩容。
- `fixed_set` 四者共用一份 AVL 内核；`capacity() == max_size() == Capacity`，不扩容。
- `fixed_set` 内核：内联节点池、`left` 串自由链、parent 指针中序迭代器。
- **查询不存在的键**（`at()` 之外）→ UB。

### 3. 侵入式容器
- **hook 继承**：必须是**公有**基类（set / map 还须**非虚**），否则为编译期错误。
- **多重归属**：每个容器用不同 hook 类型；**同一 hook 类型 / 族挂两个容器** → UB。
- **元素生命周期**：必须比容器活得久、销毁前摘链；销毁仍挂链的元素留下悬垂链接 → UB。
- **`insert` / `push_*` 要求节点 free**（未通过该 hook 挂链）→ UB。
- **`erase` / `pop_*` / `clear` 只重接，不销毁元素**。
- **无拷贝 / 移动、无 `emplace*`**：容器从不分配、构造、拷贝或移动元素。
- **list** 无 `assign` / `resize`；**set / map** 无 `assign` / `operator[]` / `at` / `insert_or_assign` / `try_emplace`（无法创建元素）。
- **不做 `auto_unlink`；析构里没有 assert**。
- **`remove(value)`** 按地址摘除，元素必须挂在本容器 → UB。
- **`merge`** 要求两侧已排序 → UB。
- **位置参数**（`pos`、`first` / `last`、`splice` / `splice_after` 的 `it`）必须属于所声明的容器 → UB。
- **`intrusive_map` 的 `KeyOfValue` 策略**：`key_type` 由策略提供或从其调用运算符推导。
- **`intrusive_unordered_*`**：桶数组动态；插入超过 `bucket_count() * max_load_factor()` 即倍增并 rehash。hook 额外记录「是否已挂链」：`insert` 要求节点未挂链（重复插入是契约性 UB，debug 下断言可捕获）。
- **rehash 只重接**：元素地址不变、迭代器失效（`rehash` / `reserve` 同样）；分配失败抛 `bad_alloc`。
- **`rehash` 断言**桶数足够，unique 形态还断言不引入重复键。
- `intrusive_unordered_*` 是视图：只保存桶数组、计数、哈希、相等谓词与负载因子。

### 4. 层级结构
- 两版都是**森林**：无唯一根，每节点 `0..n` 个直接子节点，顺序即插入顺序。
- **建根**：`emplace_back(nullptr, ...)` / `emplace_front(nullptr, ...)`，intrusive 版用 `push_back` / `push_front`。
- **遍历**：`for_each_preorder` / `for_each_postorder` / `for_each_breadth_first`、`children(node)`、`for_each_child`。
- **遍历期间修改结构** → UB。
- **`sort(parent, cmp)`** 稳定，只重排该父节点的直接子节点；`sort(cmp)` 对每层（含根链）。
- **无子节点上 `front` / `back`** → UB。
- **`push_back` / `push_front` / `insert` 要求 free 的叶子**（无父、未挂链）→ UB。
- **`extract(child)`** 只摘链：节点成为根，`size()` 不变。
- **`erase(child)`** 摘除并销毁整棵子树（intrusive 只重接）。
- **`erase_promote(n)`** 子节点按原顺序占据 `n` 的位置（intrusive 只重接）；根的子节点成为新根；返回父节点或 `nullptr`。
- **`extract_children(n)`** 提升子节点但保留 `n` 原位（`n` 变叶子），`size()` 不变。
- **`pop_front(parent)` / `pop_back(parent)`** 删首个 / 末个直接子节点；`nullptr` 表示根链。
- **`hierarchy`**：逐节点 `std::allocator`，深拷贝、移动窃取（`noexcept`），`erase` / `clear` 析构值并归还节点。
- **`intrusive_hierarchy`** 遵循第 3 节：公有继承 `intrusive_hierarchy_node_t`，比容器活得久、销毁前摘链 → UB。
- **`intrusive_hierarchy`** 不分配任何东西；`erase` / `clear` 只重接；同一 hook 类型不得挂两个 hierarchy。
- 两版共用 `hierarchy_detail`；intrusive 完全 `constexpr`，`hierarchy` 需 constexpr 分配且生命周期在同一次常量求值内。

### 5. 智能指针
- `T` 必须**公有且非虚**派生自 `enable_intrusive_from_this`，否则为编译期错误。
- 计数器是 `enable_intrusive_from_this_t` 的**公有基类**、非 `final`、带虚析构 → 无需手写虚析构；`dynamic_pointer_cast` 与经基类删除安全。
- 计数器方法：`intrusive_use_count()` / `intrusive_add_ref()` / `intrusive_release()`；公开 `use_count()` 沿用 `shared_ptr` 名。
- **非 atomic 计数器跨线程共享** → UB。
- **`intrusive_from_this`** 只可用于 `new` 创建且已被 `intrusive_ptr` 持有的对象 → 否则 UB。
- **空指针上 `operator*` / `operator->`** → UB（`get()` / `operator bool` 安全）。
- **cast 后触达不到同一计数器子对象** → `use_count()` / `intrusive_release()` UB。
- **`unique_ptr` 接管时计数非 0** → UB；`(T*, false)` / `reset(p, false)` 接管已有引用、不自增。
- **不提供**：`weak_ptr`、自定义 deleter / allocator、`make_shared` 合并分配、`std::atomic<std::shared_ptr>` 特化、aliasing 构造。
- `safe_object_t<T>` 必须**公有且非虚**继承（CRTP），否则为编译期错误。
- **`safe_ptr` 不拥有对象**：仅在对象销毁后置空。
- **线程不安全**：同一对象上并发登记 / 注销 `safe_ptr` → UB。
- **引用链按对象**：拷贝 / 移动后从空链开始。
- **登记 / 注销 `safe_ptr` 期间销毁对象** → UB。
- **空指针上 `operator*` / `operator->`** → UB。
- 可隐式转 `T*`；`T*` 构造为 `explicit`（`safe_ptr p{ raw };`），赋值不受影响。
- 两个 `safe_ptr` 按地址经 `std::less` 比较 → **全序**；`==` / `!=` 可与裸指针和 `nullptr`，序比较不可对 `nullptr`。

### 6. trie
- **不存在的键传 `get` / const `operator[]`** → UB；探测用 `search` / `contains` / `with`。
- 键是 `std::string_view`，**可含 `'\0'`**（按显式长度，不走 C 串）。
- 存储：`base` / `check` 双数组 + 终止位数组 + 空闲槽位图；`trie<T>` 每节点一个值槽。
- **`with(prefix)`** 当且仅当 `prefix` 下方有终止节点；`prefix` 本身可以不是键。
- **`erase` 会剪枝**：清终止位后，若该节点无子节点且非终止，就断开「父 → 该节点」这条边并释放槽位，然后沿父链向上继续，直到遇到终止节点或仍有兄弟的节点为止；后续插入复用被释放的槽位，因此反复插删时 `used()` **不再单调增长**，全部删除后回到 1。`erase_with_prefix` 清空整棵子树后同样沿父链回收。
- **rebuild / relocate**（槽位冲突 / 数组耗尽 / 出边放不下）→ **所有元素引用与指针失效**。
- 槽位冲突时只迁移被阻塞节点自身的出边（为该节点换一个 base，重写其子槽与孙槽的 `check`）；整表重插、按 `max(2 × 容量, used + 待插节点 + 8)` 扩容只是兜底路径。
- **`capacity()`** / **`used()`**：槽位总数 / 已占用槽位数（根槽始终计入），均为 O(1)；`size()` 仍是键数。
- **`compress()`** / **`shrink_to_fit()`**：把双数组重排到 `next_power_of_two(used() + 8)` 个槽位（至少 64），成功返回 `true`；放不下时保留原数组并返回 `false`。键与值保持不变，引用失效。
- **分配失败** → `std::bad_alloc`。
- **`clear`** 析构所有值并重置标志，但保留已分配数组。
- `trie<T>` 每键存值；`trie<void>` 只存键（`operator[]` 返回 `bool`）；`size()` 为键数。
- **前缀接口**：`for_each_with_prefix`（按字节序、含前缀本身，`key` 视图仅在回调内有效）、`keys()` / `keys_with_prefix()`（`std::vector<std::string>`）、`longest_prefix_of()`、`erase_with_prefix()`。
- **无迭代器**；`for_each_with_prefix` 内不得修改或删除。
- 查询 O(|key|)；`insert` 期望 O(|key| + 出边数)，单次 relocate 为 O(256 × 该节点子数)，rebuild 兜底最坏 O(容量 × 节点数)；`erase` 为 O(|key| × 256) = O(|key|)（字母表固定 256）且在同一次向上遍历中释放槽位；`compress` 为整表重插，O(目标容量 + 节点数 × 出边数)。
- 拷贝按源容量 2 倍深拷（拷贝赋值用 copy-and-swap）；移动窃取（`noexcept`）后源为空但可用。`used()` 随拷贝复制 / 随移动转移；被移动后的对象 `capacity() == 0`、`used() == 0`。
- `swap` 为 `noexcept`；`==` / `!=` 比较键与值；`<=>` 比较排序后的键序列、忽略值。
- `constexpr` 要求同一次常量求值内成对分配 / 释放；不能声明 `constexpr` 全局对象。

### 7. 分配器 / 其它
- **`fixed_function`**：可调用对象须满足 `sizeof <= Capacity`、`alignof <= Alignment`、可拷贝、移动构造与析构 `noexcept` → 否则 UB。
## 许可证
`kawaii`使用[MIT License](LICENSE)。
