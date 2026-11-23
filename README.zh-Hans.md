# unennhexium
[![Bilibili](https://img.shields.io/badge/Bilibili-00A2D8?style=flat-square&logo=bilibili&logoColor=white)](https://space.bilibili.com/589597433)  
**[English](README.md) | [简中](README.zh-Hans.md)**
## 构建
`unennhexium`是一个**纯头文件库**，无任何第三方依赖。  
## 使用
1. 在项目中创建一个`.cxx`源文件。
2. **在包含头文件之前**，定义`UNENNHEXIUM_IMPLEMENTATION`宏。
```c
#define UNENNHEXIUM_IMPLEMENTATION
#include "unennhexium/unennhexium.hxx"
```
## 配置宏
要在每个 `#include "unennhexium/unennhexium.hxx"` 前定义。
| 名称 | 说明 |
| :--- | :--- |
| `UNENNHEXIUM_XXX` | XXX |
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
- **`intrusive_graph`**：**侵入式有向多重图**视图，顶点 hook 为 `intrusive_graph_vertex_node`、边 hook 为 `intrusive_graph_edge_node`；允许平行边与自环。**无向**关系用「一个边节点：`out` 侧挂在 `u`、`in` 侧挂在 `v`」表示（`opposite(v)` 即邻居），同一个边对象同时服务两个方向的邻接。
- **`intrusive_graph` 存储**：不分配、不构造 / 拷贝 / 移动元素。图持有一条**循环顶点链**，每个顶点再持有出边表与入边表的 `first` / `last` 指针。`insert_vertex` / `insert_edge` / `erase_edge` 均 O(1)；`erase_vertex` 先摘掉**所有关联边**（两侧表）再摘顶点，不会留下悬垂边。
- **`intrusive_graph` 遍历**：`begin()` / `end()` / `vertices()` 遍历顶点（bidirectional，`--end()` 可用）；`out_edges(v)` / `in_edges(v)` 是**前向**范围，顺序即插入顺序，因此不能在遍历中 `erase_edge(*it)` 后继续 `++`——`erase_edge` 返回**源顶点出边表**里的后继（原本是最后一条则为 `end()`），正好配合出边表遍历；遍历入边表时要先自增再删。`vertex_count()` / `edge_count()` O(1)；`out_degree` / `in_degree` / `degree` 需要走表（O(deg)）；自环在出边表与入边表各出现一次，所以 `degree(v)` 会把它算两次，`out_degree` / `in_degree` 各自精确。
- **`intrusive_graph` 摘边**：`erase_out_edges(v)` / `erase_in_edges(v)` 摘掉该侧的边并返回摘掉的条数，**顶点保留**；由于一条边会同时从两侧表摘除，被任一调用碰到的自环会整体消失。`erase_vertex(v)` 就是「两侧都摘、再摘顶点」。
- **`intrusive_graph` 查询**：`has_edge(u, v)` 走 `u` 的出边表（O(出度)）比对存放的 `target`，回答的是「是否有一条**直接**边 `u → v`」，不考虑可达路径；有平行边时命中任意一条即返回 `true`。
- **`intrusive_graph` 契约**：hook 必须是**公有**基类；一个 hook 实例最多挂在一条链上，因此顶点 / 边按不同 hook 类型可各进一个图。`insert_edge` 要求**两端顶点都已挂在本图**且边 hook 是 free 的；`erase_edge` 要求边已挂链，并从**两侧表**同时摘除，返回指向其出边表后继的迭代器（可重新 `insert_edge`）。与所有侵入式容器一致：**不做 `auto_unlink`**，`erase` 只重接，销毁仍挂链的顶点 / 边 → UB。`source` / `target` / `opposite` 读取存放的端点，对未挂链的边是 UB；`opposite` 会断言该顶点确实是一个端点。
- **`intrusive_graph` 相等**：`==` / `!=` 比较顶点顺序，以及每个顶点的出边 / 入边顺序（按地址）；两个操作数可以给同一组 `Vertex` / `Edge` 类型使用**不同的 hook**，因此同一批对象经两套归属看到的两个图可以相等。`swap` 只接受同类型，`noexcept`，整体搬移结构（顶点随身带着自己的边表）。

### 4. 层级结构
- 两者都是**森林**：无唯一根，每节点 `0..n` 个直接子节点，顺序即插入顺序。
- **`hierarchy` 的存储**：一整段连续的 `std::allocator` 数组；父/子/兄弟链接全是 `uint32_t` **槽位下标**（0 号槽是无效句柄哨兵）。因此扩容搬迁不会让句柄或下标失效。
- **`fixed_hierarchy`**：API 与语义和 `hierarchy` 完全一致，但槽位数组内联在对象里（`fixed_hierarchy<T, Capacity[, keyed]>`；`capacity() == max_size() == Capacity`，内部另有 1 个不可见哨兵槽，任何公开 API 都不会产出指向它的句柄）。满容量插入 = `assert` + UB。句柄、generation、插入顺序、排序、遍历、拷贝 / 移动 / swap 与 keyed 名字的行为都与 `hierarchy` 相同；移动与 `swap` 按槽位逐个转移节点，句柄随节点走；元素类型的移动构造为 `noexcept` 时移动 / `swap` 也是 `noexcept`。
- **句柄**：`hierarchy_node_handle{ index, generation }`；`index == 0` 无效。槽位释放时 `generation` 递增，旧句柄立即失效；之后复用该槽位只会拿到新的代数。`contains(handle)` 是唯一的存活判定；对失效句柄调用 `get` / `erase` / `erase_promote` / `extract` / `extract_children` / `children` / `parent` / `count_children` / `is_root` / `sort` / `set_name` 等 → **UB**。句柄只属于所属的 hierarchy，不能跨树使用（即使下标与代数碰巧相同）。`clear`、`erase` / `erase_promote`（受影响节点/子树）、以及向容器赋值都会让相关句柄失效；`swap` 与移动会带着节点转移句柄。
- **引用**：`get` 返回引用；扩容会让值的引用/指针失效，但句柄与下标仍然有效。迭代器/range 也只保存下标，扩容不会使其失效；遍历期间修改结构仍是 UB。keyed 树的 `name(handle)` 视图会因扩容、`set_name`、`erase`、`clear` 失效。
- **插入**：`emplace_back(parent, ...)` / `emplace_front(parent, ...)` / `push_back` / `push_front` / `insert(pos, parent, value)` 的 parent 是**句柄**；根链传无效句柄 `{}`。`insert` 的 `pos` 为无效句柄时表示追加。
- **查询**：`roots()`（句柄 forward range）、`children(parent)`（句柄 forward range）、`parent`、`count_children`、`is_root`、`contains`、`get`、`size`、`empty`、`clear`。
- **改动**：`erase(handle)` 摘除并销毁整棵子树；`erase_promote(handle)` 让子节点按原顺序占据该节点的位置（根的子节点成为新根），返回父句柄或 `{}`；`extract(handle)` 把节点（连同子树）移到根链；`extract_children(handle)` 提升子节点但保留该节点原位（变成叶子）。`extract` / `extract_children` 不改变 `size()`。
- **遍历**：`for_each_preorder` / `for_each_postorder` / `for_each_breadth_first`；回调收到 `(handle, T&)`（const 重载收到 `(handle, const T&)`）。
- **排序**：`sort(parent, cmp)` **稳定**，只重排该父节点的直接子节点（父句柄无效表示根链）；`sort(cmp)` 对每层（含根链）排序；`sort()` 用 `std::less`。
- **拷贝 / 移动 / swap / 相等**：拷贝是深拷贝（结构、值、keyed 名字）；移动窃取且 `noexcept`；`swap` 为 `noexcept`，交换后句柄对新的内容仍然有效；`==` / `!=` 比较结构 + 值（keyed 名字不参与比较）。
- **`clear()`** 销毁值并把槽位归还自由链，但保留已分配的存储；释放的槽位会递增代数，所以因 `clear()` 失效的句柄继续保持失效。
- **key path** —— 仅 `hierarchy<T, keyed>` 提供：
  - 节点名字可选。`set_name(handle, string_view)` **断言名字不含 `'/'`**；`name(handle)` 返回 `std::string_view`。未命名节点（空名字）会被 `find` 跳过。
  - `find(path)` 从**根链**开始找；`find(parent, path)` 相对该父节点找。`find` / `find_or_null` 找不到时返回**无效句柄**（`index == 0`）。
  - 路径切分：分隔符是 `'/'`；**空段被跳过**，所以 `a//b`、`/a/b`、`a/b/` 与 `a/b` 指向同一节点。没有任何非空段的路径（`""`、`"/"`、`"//"`）算找不到。没有转义语法；`.` 和 `..` 只是普通名字。重名时取兄弟顺序里的第一个。
  - 非 keyed 版本**不存 name**，完全不提供 `find` / `find_or_null` / `set_name` / `name`（被约束掉，`requires { h.find("a"); }` 为 `false`）。
- **`constexpr`**：在 `std::allocator`（keyed 名字还需 `std::string`）允许的范围内，函数内构造-使用-销毁可常量求值；没有 `constexpr` 全局对象。

### 5. 智能指针
- `T` 必须**公有且非虚**派生自 `enable_intrusive_from_this`，否则为编译期错误。
- 计数器是 `enable_intrusive_from_this` 的**公有基类**、非 `final`、带虚析构 → 无需手写虚析构；`dynamic_pointer_cast` 与经基类删除安全。
- 计数器方法：`intrusive_use_count()` / `intrusive_add_ref()` / `intrusive_release()`；公开 `use_count()` 沿用 `shared_ptr` 名。
- **非 atomic 计数器跨线程共享** → UB。
- **`intrusive_from_this`** 只可用于 `new` 创建且已被 `intrusive_ptr` 持有的对象 → 否则 UB。
- **空指针上 `operator*` / `operator->`** → UB（`get()` / `operator bool` 安全）。
- **cast 后触达不到同一计数器子对象** → `use_count()` / `intrusive_release()` UB。
- **`unique_ptr` 接管时计数非 0** → UB；`(T*, false)` / `reset(p, false)` 接管已有引用、不自增。
- **不提供**：`weak_ptr`、自定义 deleter / allocator、`make_shared` 合并分配、`std::atomic<std::shared_ptr>` 特化、aliasing 构造。
- `safe_object<T>` 必须**公有且非虚**继承（CRTP），否则为编译期错误。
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
`unennhexium`使用[MIT License](LICENSE)。
