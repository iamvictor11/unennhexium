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

### 4. Hierarchies
- Both are **forests**: no unique root, each node has `0..n` children in insertion order.
- **Root creation**: `emplace_back(nullptr, ...)` / `emplace_front(nullptr, ...)`, or `push_back` / `push_front` in the intrusive version.
- **Traversal**: `for_each_preorder` / `for_each_postorder` / `for_each_breadth_first`, `children(node)`, `for_each_child`.
- **Modifying the structure during traversal** → UB.
- **`sort(parent, cmp)`** is stable and touches only that parent's direct children; `sort(cmp)` sorts every level, the root chain included.
- **`front` / `back` on a childless node** → UB.
- **`push_back` / `push_front` / `insert` need a free leaf** (no parent, not linked) → UB.
- **`extract(child)`** only unlinks: the node becomes a root and `size()` is unchanged.
- **`erase(child)`** removes and destroys the whole subtree (intrusive only relinks).
- **`erase_promote(n)`** promotes children in original order into `n`'s position (intrusive relinks only); root children become roots; returns `n`'s parent or `nullptr`.
- **`extract_children(n)`** promotes the children but keeps `n` in place, now a leaf; `size()` is unchanged.
- **`pop_front(parent)` / `pop_back(parent)`** erase the first / last direct child; a `nullptr` parent means the root chain.
- **`hierarchy`**: `std::allocator` per node, deep copy, steal on move (`noexcept`), `erase` / `clear` destroy values and release nodes.
- **`intrusive_hierarchy`** follows section 3: public `intrusive_hierarchy_node_t`, outlive the container, unlink before destruction → UB.
- **`intrusive_hierarchy`** allocates nothing; `erase` / `clear` only relink; never in two hierarchies with the same hook type.
- Both share `hierarchy_detail`; intrusive is fully `constexpr`, `hierarchy` only with constexpr allocation inside one constant evaluation.

### 5. Smart pointers
- `T` must derive from `enable_intrusive_from_this` **publicly and non-virtually**; otherwise ill-formed.
- Counters are **public bases** of `enable_intrusive_from_this_t`, not `final`, with a virtual destructor → no hand-written virtual dtor; `dynamic_pointer_cast` and base-typed deletion are safe.
- Counter methods: `intrusive_use_count()` / `intrusive_add_ref()` / `intrusive_release()`; public `use_count()` keeps the `shared_ptr` name.
- **Non-atomic counter shared across threads** → UB.
- **`intrusive_from_this`** only on an object created with `new` and already owned by an `intrusive_ptr` → otherwise UB.
- **Null `operator*` / `operator->`** → UB (`get()` / `operator bool` are safe).
- **Cast losing the counter subobject** → `use_count()` / `intrusive_release()` UB.
- **`unique_ptr` takeover with a non-zero count** → UB; `(T*, false)` / `reset(p, false)` adopt an already-owned reference without incrementing.
- **Not provided**: `weak_ptr`, custom deleter / allocator, fused `make_shared` allocation, `std::atomic<std::shared_ptr>` specialization, aliasing constructor.
- `safe_object_t<T>` must be inherited **publicly and non-virtually** (CRTP), else ill-formed.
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
`kawaii` is licensed under the [MIT License](LICENSE).
