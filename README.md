# Luv Lang
[![Bilibili](https://img.shields.io/badge/Bilibili-00A2D8?style=flat-square&logo=bilibili&logoColor=white)](https://space.bilibili.com/589597433)  
**[English](README.md) | [简中](README.zh-Hans.md)**
## Build
`unennhexium` is a **header-only library** with no third-party dependencies.  
## Usage
1. Create a `.cxx` source file in your project.
2. **Before including the header**, define the `UNENNHEXIUM_IMPLEMENTATION` macro.
```c
#define UNENNHEXIUM_IMPLEMENTATION
#include "unennhexium/unennhexium.hxx"
```
## Configuration Macros
Must be defined before each `#include "unennhexium/unennhexium.hxx"`.
| Name | Description |
| :--- | :--- |
| `UNENNHEXIUM_XXX` | XXX |
## Contractual UB
The undefined behavior below is triggered only when the caller violates a precondition; it is not introduced by the implementation.

### 1. General
- **Unchecked subscript / position out of range** (anything but `at()`) → UB.
- **Foreign iterator / range / key / position argument** → UB.
- **`erase` with the container's own `end()`** → UB; **dereferencing `end()`** → UB.
- **Structural change while iterating** (insert / erase during traversal) → UB.
- **Comparator / `key_comp` / `sort` predicate not a strict weak ordering** → UB.
- `at()` is the only checked accessor; everything else trusts the caller.

### 2. Fixed-capacity containers
- **Insert into a full container** needing a new element / node (`insert` / `emplace` / `try_emplace` / `operator[]`) → UB.
- **Existing key into a full container**: no new node, so the capacity assert does not fire (search first, assert after).
- **`front` / `back` / `pop_*` / `erase` on an empty container** → UB, including `erase_after(before_begin())`.
- **`splice` / `splice_after` / `merge` across objects** → UB: each pool is inline, so the same pool means `&other == this`.
- **`splice` / `merge` with `*this`**: same pool = same object, hence a no-op.
- **Destination pool too small** for both sequences → UB.
- **`fixed_string`**: `pos` / length / capacity preconditions, or any out-of-range operation on an empty string → UB.
- **`fixed_string`**: a null `const CharT*`, or one not terminated by `CharT{}` → UB.
- **`fixed_vector` constant evaluation**: plain types only (trivially destructible **and** trivially default constructible), and the element type must itself be constexpr-usable.
- `fixed_forward_list` adds O(1) `size()`, the only intentional extension over `std::forward_list`.
- `fixed_unordered_*`: inline chaining buckets and inline pool; `bucket_count() == capacity() == max_size() == Capacity`, load factor fixed at 1.0, no rehash, no growth.
- `fixed_set` family: one shared AVL core, `capacity() == max_size() == Capacity`, no growth.
- `fixed_set` core: inline node pool, a free list threaded through `left`, parent-pointer in-order iterators.
- **Missing key** looked up anywhere but `at()` → UB.

### 3. Intrusive containers
- **Hook inheritance**: the matching hook must be a **public** base (set / map: **public and non-virtual**); otherwise ill-formed.
- **Multiple membership**: one distinct hook type per container; the **same hook type / family in two containers** → UB.
- **Element lifetime**: outlive the container and unlink before destruction; destroying a linked element leaves a dangling link → UB.
- **`insert` / `push_*` need a free node** (not linked through that hook) → UB.
- **`erase` / `pop_*` / `clear` only relink** and never destroy elements.
- **No copy / move, no `emplace*`**: the containers never allocate, construct, copy or move elements.
- **Lists** have no `assign` / `resize`; **sets / maps** no `assign` / `operator[]` / `at` / `insert_or_assign` / `try_emplace` (they cannot create an element).
- **No `auto_unlink`; the destructor contains no assert.**
- **`remove(value)`** removes by address, and the element must be linked in that container → UB.
- **`merge`** requires both lists sorted → UB.
- **Positional arguments** (`pos`, `first` / `last`, the `it` of `splice` / `splice_after`) must belong to the stated container → UB.
- **`intrusive_map`'s `KeyOfValue` policy**: `key_type` is supplied by the policy or deduced from its call operator.
- **`intrusive_unordered_*`**: the bucket array is dynamic; inserting past `bucket_count() * max_load_factor()` doubles it and rehashes. The hook also records whether the node is linked: `insert` requires a not-linked node (duplicate insertion is contract UB, caught by a debug assert).
- **Rehash relinks only**: element addresses stay stable, iterators are invalidated (`rehash` / `reserve` too); allocation failure throws `bad_alloc`.
- **`rehash` asserts** a sufficient bucket count and, for unique forms, no duplicate key.
- `intrusive_unordered_*` are views: they hold only the bucket array, counts, hash, equality and load factor.
- **`intrusive_graph`**: an **intrusive directed multigraph** view over one vertex hook (`intrusive_graph_vertex_node`) and one edge hook (`intrusive_graph_edge_node`); parallel edges and self-loops are allowed. An **undirected** relation is modelled by one edge node whose `out` side hangs off `u` and whose `in` side hangs off `v` (its `opposite(v)` is then the neighbour), so a single edge object serves both directions of the adjacency.
- **`intrusive_graph` storage**: no allocation, no element construct / copy / move. The graph holds a circular **vertex** list plus, per vertex, an out-edge list and an in-edge list (`first` / `last` pointers). `insert_vertex` / `insert_edge` / `erase_edge` are O(1); `erase_vertex` unlinks the vertex **and every incident edge** (both lists) first, so no dangling edge survives.
- **`intrusive_graph` iteration**: `begin()` / `end()` / `vertices()` enumerate vertices (bidirectional, `--end()` valid); `out_edges(v)` / `in_edges(v)` yield **forward** ranges in insertion order, so `erase_edge(*it)` cannot be mixed with a live `++` — `erase_edge` returns the successor in the **source's out list** (`end()` when it was the last), which is what an out-list walk needs; while walking an in-list, advance first. `vertex_count()` / `edge_count()` are O(1); `out_degree` / `in_degree` / `degree` walk a list (O(deg)); a self-loop counts once in the out list and once in the in list, so `degree(v)` counts it twice — `in_degree` / `out_degree` stay exact.
- **`intrusive_graph` detaching**: `erase_out_edges(v)` / `erase_in_edges(v)` remove the edges on that side, return how many were removed, and **keep the vertex**; because an edge is unlinked from both lists, a self-loop touched by either call disappears as a whole. `erase_vertex(v)` is exactly "detach both sides, then unlink the vertex".
- **`intrusive_graph` queries**: `has_edge(u, v)` walks `u`'s out list (O(out-degree)) and matches the stored `target`, so it answers "is there a **direct** edge `u → v`" and ignores transitive paths; with parallel edges any one match suffices.
- **`intrusive_graph` contract**: hooks must be **public** bases; a hook instance is linked in at most one list, so a vertex / edge may live in one graph per distinct hook type. `insert_edge` requires **both endpoints already linked in this graph** and a free edge hook; `erase_edge` requires a linked edge and unlinks it from **both** lists, returning an out-edge iterator to its successor (the erased edge may be re-inserted). As with every intrusive container there is **no `auto_unlink`**, `erase` only relinks, and destroying a still-linked vertex / edge is UB. `source` / `target` / `opposite` read the stored endpoints, so they are UB on an unlinked edge; `opposite` asserts the vertex is an endpoint.
- **`intrusive_graph` equality**: `==` / `!=` compare the vertex order and, per vertex, the out-edge and in-edge order **by address**; the two operands may use **different hooks** for the same `Vertex` / `Edge` types, so the same objects seen through two memberships compare equal. `swap` stays same-typed, is `noexcept`, and moves the whole structure (vertices carry their edge lists).

### 4. Hierarchies
- Both are **forests**: no unique root, each node has `0..n` children in insertion order.
- **`hierarchy` storage**: one contiguous `std::allocator` array; every parent / child / sibling link is a `uint32_t` **slot index** (slot 0 is the invalid-handle sentinel). Growing and reallocating the array therefore never invalidates handles or indices.
- **`fixed_hierarchy`**: same API and semantics as `hierarchy`, but the slot array lives inline in the object (`fixed_hierarchy<T, Capacity[, keyed]>`; `capacity() == max_size() == Capacity`, with one extra invisible sentinel slot that no public API exposes). Inserting into a full tree is `assert` + UB. Handles, generations, insertion order, sorting, traversal, copy / move / swap and keyed names behave exactly like `hierarchy`; move and `swap` transfer nodes slot by slot, so handles travel with their nodes, and they are `noexcept` when the element type's move constructor is `noexcept`.
- **Handles**: `hierarchy_node_handle{ index, generation }`; `index == 0` is invalid. Freeing a slot increments its `generation`, so an old handle dies immediately; reusing that slot hands out only the new generation. `contains(handle)` is the only liveness test. `get` / `erase` / `erase_promote` / `extract` / `extract_children` / `children` / `parent` / `count_children` / `is_root` / `sort` / `set_name` etc. on a stale handle → **UB**. Handles belong to their hierarchy only; a handle from another tree is not meaningful even if its index/generation happen to match. Handles are invalidated by `clear`, by `erase` / `erase_promote` for the affected node/subtree, and by assignment into the tree; `swap` and move carry the handles with their nodes.
- **References**: `get` returns a reference; growing the node array invalidates value references/pointers, while handles and indices survive. Iterators/ranges hold indices too, so growth does not invalidate them; modifying the structure during traversal is still UB. For keyed trees, the `name(handle)` view is invalidated by growth, `set_name`, `erase`, and `clear`.
- **Insertion**: `emplace_back(parent, ...)` / `emplace_front(parent, ...)` / `push_back` / `push_front` / `insert(pos, parent, value)` take a parent **handle**; pass `{}` (invalid handle) as `parent` for the root chain. `insert` appends when `pos` is invalid.
- **Queries**: `roots()` (forward range of handles), `children(parent)` (forward range of handles), `parent`, `count_children`, `is_root`, `contains`, `get`, `size`, `empty`, `clear`.
- **Mutation**: `erase(handle)` removes and destroys the whole subtree; `erase_promote(handle)` promotes the children in original order into the node's position (root children become roots) and returns the parent handle or `{}`; `extract(handle)` moves the node (with its subtree) to the root chain; `extract_children(handle)` promotes the children but keeps the node in place as a leaf. `extract` / `extract_children` do not change `size()`.
- **Traversal**: `for_each_preorder` / `for_each_postorder` / `for_each_breadth_first`; the callback receives `(handle, T&)` (the const overload receives `(handle, const T&)`).
- **Sorting**: `sort(parent, cmp)` is **stable** and touches only that parent's direct children (an invalid parent handle means the root chain); `sort(cmp)` sorts every level including the root chain; `sort()` uses `std::less`.
- **Copy / move / swap / equality**: copy is deep (structure, values, and keyed names); move steals and is `noexcept`; `swap` is `noexcept` and keeps handles valid against the swapped contents; `==` / `!=` compare structure and values (keyed names are ignored).
- **`clear()`** destroys values and returns slots to the free chain but keeps the allocated storage; freed slots are generation-bumped, so handles invalidated by `clear()` stay invalid.
- **Key path** — available only on `hierarchy<T, keyed>`:
  - A node's name is optional. `set_name(handle, string_view)` **asserts that the name contains no `'/'`**; `name(handle)` returns a `std::string_view`. Unnamed nodes (empty name) are skipped by `find`.
  - `find(path)` searches from the **root chain**; `find(parent, path)` searches relative to that parent. `find` / `find_or_null` return an **invalid handle** (`index == 0`) on a miss.
  - Path splitting: separator is `'/'`; **empty segments are skipped**, so `a//b`, `/a/b`, and `a/b/` all address the same node as `a/b`. A path with no non-empty segment (`""`, `"/"`, `"//"`) misses. There is no escape syntax; `.` and `..` are ordinary names. Duplicate names resolve to the first node in sibling order.
  - The non-keyed version stores **no name** and does not provide `find` / `find_or_null` / `set_name` / `name` at all (they are constrained out, so `requires { h.find("a"); }` is `false`).
- **`constexpr`**: all operations are `constexpr` as far as `std::allocator` (and, for keyed names, `std::string`) allows inside one constant evaluation; no `constexpr` globals.

### 5. Smart pointers
- `T` must derive from `enable_intrusive_from_this` **publicly and non-virtually**; otherwise ill-formed.
- Counters are **public bases** of `enable_intrusive_from_this`, not `final`, with a virtual destructor → no hand-written virtual dtor; `dynamic_pointer_cast` and base-typed deletion are safe.
- Counter methods: `intrusive_use_count()` / `intrusive_add_ref()` / `intrusive_release()`; public `use_count()` keeps the `shared_ptr` name.
- **Non-atomic counter shared across threads** → UB.
- **`intrusive_from_this`** only on an object created with `new` and already owned by an `intrusive_ptr` → otherwise UB.
- **Null `operator*` / `operator->`** → UB (`get()` / `operator bool` are safe).
- **Cast losing the counter subobject** → `use_count()` / `intrusive_release()` UB.
- **`unique_ptr` takeover with a non-zero count** → UB; `(T*, false)` / `reset(p, false)` adopt an already-owned reference without incrementing.
- **Not provided**: `weak_ptr`, custom deleter / allocator, fused `make_shared` allocation, `std::atomic<std::shared_ptr>` specialization, aliasing constructor.
- `safe_object<T>` must be inherited **publicly and non-virtually** (CRTP), else ill-formed.
- **`safe_ptr` does not own**: it only nulls the pointer once the object dies.
- **Thread-unsafe**: concurrent registration / unregistration of `safe_ptr`s on one object → UB.
- **Reference chain is per object**: a copy or move starts with an empty chain.
- **Destroying the object while a `safe_ptr` registers / unregisters** → UB.
- **Null `operator*` / `operator->`** → UB.
- Converts implicitly to `T*`; the constructor from `T*` is `explicit` (`safe_ptr p{ raw };`), assignment unaffected.
- Two `safe_ptr`s order by address via `std::less` → **total order**; `==` / `!=` work with raw pointers and `nullptr`, ordering with `nullptr` does not.

### 6. Trie
- **`get` / const `operator[]` on a missing key** → UB; probe with `search` / `contains` / `with`.
- Keys are `std::string_view` and may contain `'\0'` (explicit length, never a C string).
- Storage: `base` / `check` arrays, a terminal-flag array, and a free-slot bitmap; `trie<T>` keeps one value slot per node.
- **`with(prefix)`** is true iff a terminal node lies below `prefix`; `prefix` itself need not be a key.
- **`erase` prunes**: after clearing the terminal flag, a childless non-terminal node is unlinked from its parent (that slot is released) and the walk climbs upward until it reaches a terminal node or a node that still has siblings; later inserts reuse the freed slots, so `used()` does **not** grow monotonically across insert / erase churn and returns to 1 once everything is erased. `erase_with_prefix` clears the whole subtree and then prunes the path above it in the same way.
- **Rebuild / relocation** (slot conflict, arrays full / edge unplaceable) → **all element references and pointers are invalidated**.
- A slot conflict relocates the blocked node's own edges (new `base` for that node, rewritten `check` entries for its children and grandchildren); a full replay at the current capacity, then `max(2 × capacity, used + pending + 8)`, is only the fallback.
- **`capacity()`** / **`used()`**: allocated slots / occupied slots (the root slot always counts), both O(1); `size()` stays the key count.
- **`compress()`** / **`shrink_to_fit()`**: re-layout into `next_power_of_two(used() + 8)` slots, at least 64, and return `true`; if the replay does not fit, the old arrays are kept and `false` is returned. Keys and values survive, references are invalidated.
- **Allocation failure** → `std::bad_alloc`.
- **`clear`** destroys values and resets flags but keeps the arrays.
- `trie<T>` stores a value per key; `trie<void>` stores keys only (`operator[]` returns `bool`); `size()` is the key count.
- **Prefix API**: `for_each_with_prefix` (byte order, prefix included, key view valid only during the call), `keys()` / `keys_with_prefix()` (`std::vector<std::string>`), `longest_prefix_of()`, `erase_with_prefix()`.
- **No iterators**; `for_each_with_prefix` must not mutate or erase.
- Lookups are O(|key|); `insert` is expected O(|key| + out-degree), a relocated node costs O(256 × its children), and the rebuild fallback is O(capacity × nodes); `erase` is O(|key| × 256) = O(|key|) (the alphabet stays at 256) and releases slots during the same walk; `compress` is a full replay, O(target + nodes × out-degree).
- Copy deep-copies at twice the source capacity (copy assignment is copy-and-swap); move steals (`noexcept`), leaving the source empty but usable. `used()` is copied / transferred; a moved-from object reports `capacity() == 0` and `used() == 0`.
- `swap` is `noexcept`; `==` / `!=` compare keys and values; `<=>` compares the sorted key sequences, ignoring values.
- `constexpr` needs allocation and deallocation inside one constant evaluation; no `constexpr` globals.

### 7. Allocator / misc
- **`fixed_function`**: the callable must satisfy `sizeof <= Capacity`, `alignof <= Alignment`, be copy constructible, and have a `noexcept` move constructor and destructor → otherwise UB.
## License
`unennhexium` is licensed under the [MIT License](LICENSE).
