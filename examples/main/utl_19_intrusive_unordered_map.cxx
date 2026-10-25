// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_19_intrusive_unordered_map —— 检验 kawaii::utl::intrusive_unordered_map / intrusive_unordered_multimap 的 KeyOfValue 取键、动态桶 rehash 与 constexpr 支持
//
//   1. 插入 / 去重 / multimap 同键多值 / size
//   2. find / contains / count / equal_range（遍历全部值）
//   3. 迭代与元素成员访问
//   4. rehash 触发后元素地址不变、迭代仍能遍历全部
//   5. erase(iterator) / erase(key) / clear 后元素复用（含桶尾节点与跨容器复用）
//   6. 桶信息
//   7. 比较、swap 与无拷贝/移动契约
//   8. 双 hook 多重归属：同一元素同时进 unordered_map 与 intrusive_list
//   9. constexpr 用例（栈数组 + 自定义 constexpr_hash）

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_intrusive_list.hxx"
#include "kawaii/utl/kawaii_utl_intrusive_unordered_map.hxx"
#include "kawaii/utl/kawaii_utl_intrusive_unordered_multimap.hxx"
#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

struct entry : utl::intrusive_unordered_map_node
{
    int key{ 0 };
    int value{ 0 };
    constexpr entry() noexcept = default;
    constexpr entry(int k, int v) noexcept : key{ k }, value{ v } {}
    friend constexpr bool operator==(const entry& lhs, const entry& rhs) noexcept
    {
        return lhs.key == rhs.key && lhs.value == rhs.value;
    }
};

struct key_of_entry
{
    using key_type = int;
    constexpr const int& operator()(const entry& value) const noexcept { return value.key; }
};

struct entry_hash
{
    constexpr std::size_t operator()(int value) const noexcept
    {
        return static_cast<std::size_t>(value) * 2654435761u;
    }
};

struct list_hook : utl::intrusive_list_node {};

struct dual_entry : utl::intrusive_unordered_map_node, list_hook
{
    int key{ 0 };
    int value{ 0 };
    constexpr dual_entry() noexcept = default;
    constexpr dual_entry(int k, int v) noexcept : key{ k }, value{ v } {}
    friend constexpr bool operator==(const dual_entry& lhs, const dual_entry& rhs) noexcept
    {
        return lhs.key == rhs.key && lhs.value == rhs.value;
    }
};

struct key_of_dual
{
    using key_type = int;
    constexpr const int& operator()(const dual_entry& value) const noexcept { return value.key; }
};

struct dual_hash
{
    constexpr std::size_t operator()(int value) const noexcept
    {
        return static_cast<std::size_t>(value) * 2654435761u;
    }
};

namespace
{
using entry_map      = utl::intrusive_unordered_map<entry, key_of_entry, entry_hash>;
using entry_multimap = utl::intrusive_unordered_multimap<entry, key_of_entry, entry_hash>;
using dual_map       = utl::intrusive_unordered_map<dual_entry, key_of_dual, dual_hash>;

template <typename Map>
concept has_emplace = requires (Map& map, typename Map::value_type& value)
{
    map.emplace(value);
};

template <typename Map>
concept has_assign = requires (Map& map, std::size_t count, typename Map::value_type& value)
{
    map.assign(count, value);
};

template <typename Map>
concept has_subscript = requires (Map& map, const typename Map::key_type& key)
{
    map[key];
};

template <typename Map>
concept has_at = requires (Map& map, const typename Map::key_type& key)
{
    map.at(key);
};

template <typename Map>
concept has_try_emplace = requires (Map& map, const typename Map::key_type& key)
{
    map.try_emplace(key);
};

template <typename Map>
concept has_insert_or_assign = requires (Map& map, const typename Map::key_type& key, int value)
{
    map.insert_or_assign(key, value);
};

constexpr bool constexpr_map_ops() noexcept
{
    entry items[6]{
        entry{ 1, 10 },
        entry{ 1, 11 },
        entry{ 2, 20 },
        entry{ 3, 30 },
        entry{ 4, 40 },
        entry{ 5, 50 }
    };
    utl::intrusive_unordered_map<entry, key_of_entry, entry_hash> map;
    if (!map.insert(items[0]).second)
        return false;
    if (map.insert(items[1]).second || map.size() != 1)
        return false;
    utl::intrusive_unordered_map<entry, key_of_entry, entry_hash> free_probe;
    if (!free_probe.insert(items[1]).second)
        return false;
    map.insert(items[2]);
    map.insert(items[3]);
    map.insert(items[4]);
    map.insert(items[5]);
    if (map.size() != 5)
        return false;
    if (map.find(1) == map.end() || map.find(1)->value != 10)
        return false;
    if (!map.contains(5) || map.contains(9))
        return false;
    if (map.count(1) != 1 || map.count(9) != 0)
        return false;
    const auto range = map.equal_range(1);
    if (range.first == range.second || range.first->value != 10)
        return false;
    if (map.bucket(1) >= map.bucket_count() || map.load_factor() <= 0.0f)
        return false;
    if (map.erase(2) != 1 || map.contains(2) || map.size() != 4)
        return false;
    if (!map.insert(items[2]).second || map.size() != 5)
        return false;
    map.clear();
    return map.empty() && map.begin() == map.end();
}

constexpr bool constexpr_map_rehash() noexcept
{
    entry entries[24]{};
    for (int i = 0; i < 24; ++i)
    {
        entries[i].key = i;
        entries[i].value = i * 10;
    }
    utl::intrusive_unordered_map<entry, key_of_entry, entry_hash> map;
    if (map.bucket_count() != 16)
        return false;
    for (int i = 0; i < 24; ++i)
        map.insert(entries[i]);
    if (map.size() != 24 || map.bucket_count() != 32)
        return false;
    if (std::addressof(*map.find(17)) != &entries[17])
        return false;
    if (map.find(17)->value != 170)
        return false;
    if (std::distance(map.begin(), map.end()) != 24)
        return false;
    if (map.erase(17) != 1 || map.contains(17))
        return false;
    if (!map.insert(entries[17]).second || map.size() != 24)
        return false;
    map.clear();
    return map.empty() && map.bucket_count() == 32;
}

constexpr bool constexpr_multimap_ops() noexcept
{
    entry items[8]{
        entry{ 1, 10 },
        entry{ 1, 11 },
        entry{ 1, 12 },
        entry{ 2, 20 },
        entry{ 2, 21 },
        entry{ 3, 30 },
        entry{ 4, 40 },
        entry{ 5, 50 }
    };
    utl::intrusive_unordered_multimap<entry, key_of_entry, entry_hash> multi;
    for (int i = 0; i < 5; ++i)
        multi.insert(items[i]);
    if (multi.size() != 5 || multi.count(1) != 3 || multi.count(2) != 2)
        return false;
    const auto range = multi.equal_range(1);
    if (std::distance(range.first, range.second) != 3)
        return false;
    int sum = 0;
    for (auto it = range.first; it != range.second; ++it)
        sum += it->value;
    if (sum != 33)
        return false;
    if (multi.erase(1) != 3 || multi.size() != 2 || multi.contains(1))
        return false;
    multi.insert(items[5]);
    multi.insert(items[6]);
    multi.insert(items[7]);
    return multi.size() == 5 && multi.count(3) == 1 && multi.count(5) == 1;
}

constexpr bool constexpr_multimap_rehash() noexcept
{
    entry entries[24]{};
    for (int i = 0; i < 24; ++i)
    {
        entries[i].key = i / 2;
        entries[i].value = i;
    }
    utl::intrusive_unordered_multimap<entry, key_of_entry, entry_hash> multi;
    for (int i = 0; i < 24; ++i)
        multi.insert(entries[i]);
    if (multi.size() != 24 || multi.bucket_count() != 32)
        return false;
    if (multi.count(0) != 2 || multi.count(11) != 2)
        return false;
    if (std::distance(multi.begin(), multi.end()) != 24)
        return false;
    const auto found = multi.find(7);
    if (std::addressof(*found) != &entries[14] && std::addressof(*found) != &entries[15])
        return false;
    if (multi.erase(0) != 2 || multi.size() != 22)
        return false;
    multi.clear();
    return multi.empty() && multi.bucket_count() == 32;
}

static_assert(std::is_same_v<entry_map::key_type, int>);
static_assert(std::is_same_v<entry_map::value_type, entry>);
static_assert(std::is_same_v<entry_map::size_type, std::size_t>);
static_assert(std::is_same_v<entry_map::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<entry_map::hasher, entry_hash>);
static_assert(std::is_same_v<entry_map::key_equal, std::equal_to<int>>);
static_assert(std::is_same_v<entry_map::node_type, utl::intrusive_unordered_map_node>);
static_assert(std::is_same_v<entry_multimap::node_type, utl::intrusive_unordered_multimap_node>);
static_assert(std::is_same_v<
    std::iterator_traits<entry_map::iterator>::iterator_category,
    std::forward_iterator_tag
>);
static_assert(std::is_same_v<
    decltype(std::declval<entry_map&>().insert(std::declval<entry&>())),
    std::pair<entry_map::iterator, bool>
>);
static_assert(std::is_same_v<
    decltype(std::declval<entry_multimap&>().insert(std::declval<entry&>())),
    entry_multimap::iterator
>);
static_assert(!std::is_copy_constructible_v<entry_map>);
static_assert(!std::is_move_constructible_v<entry_map>);
static_assert(!std::is_copy_assignable_v<entry_map>);
static_assert(!std::is_move_assignable_v<entry_map>);
static_assert(std::is_trivially_destructible_v<utl::intrusive_unordered_map_node>);
static_assert(!std::is_trivially_destructible_v<entry_map>);
static_assert(constexpr_map_ops());
static_assert(constexpr_map_rehash());
static_assert(constexpr_multimap_ops());
static_assert(constexpr_multimap_rehash());

int g_pass = 0;
int g_fail = 0;

const char* const kGreen = ansi::fg_green.data();
const char* const kRed   = ansi::fg_red.data();
const char* const kReset = ansi::reset.data();

void record(bool ok, const char* label)
{
    if (ok) { ++g_pass; }
    else { ++g_fail; }
    printf("  %s%s%s %-44s ", ok ? kGreen : kRed, ok ? "ok" : "FAIL", kReset, label);
}

void section(const char* title)
{
    printf("\n%s%s== %s ==%s\n", ansi::bold.data(), ansi::fg_cyan.data(), title, kReset);
}

void print_entries(const std::vector<std::pair<int, int>>& entries)
{
    printf("{");
    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        if (i != 0) printf(", ");
        printf("%d: %d", entries[i].first, entries[i].second);
    }
    printf("}");
}

template <typename Container>
std::vector<std::pair<int, int>> collect(const Container& container)
{
    std::vector<std::pair<int, int>> entries;
    for (const auto& value : container)
        entries.emplace_back(value.key, value.value);
    std::sort(entries.begin(), entries.end());
    return entries;
}

template <typename Container>
void check_entries(const char* label, const Container& container, std::initializer_list<std::pair<int, int>> want)
{
    const std::vector<std::pair<int, int>> got = collect(container);
    std::vector<std::pair<int, int>> expected(want.begin(), want.end());
    std::sort(expected.begin(), expected.end());
    record(got == expected, label);
    printf("got ");
    print_entries(got);
    printf(" want ");
    print_entries(expected);
    printf("\n");
}

void check_bool(const char* label, bool ok)
{
    record(ok, label);
    printf("got %s\n", ok ? "true" : "false");
}

void check_size(const char* label, std::size_t got, std::size_t want)
{
    record(got == want, label);
    printf("got %-8zu want %-8zu\n", got, want);
}

void check_int(const char* label, long long got, long long want)
{
    record(got == want, label);
    printf("got %-8lld want %-8lld\n", got, want);
}

void test_insert()
{
    section("1. 插入 / 去重 / multimap 同键多值 / size");
    entry a{ 1, 10 };
    entry b{ 2, 20 };
    entry duplicate{ 1, 11 };
    entry_map map;
    const auto first = map.insert(a);
    check_bool("map insert 首次返回 (iterator, true)", first.second && first.first->key == 1);
    map.insert(b);
    check_size("map 去重后 size()", map.size(), 2);
    const auto rejected = map.insert(duplicate);
    check_bool("map 重复键返回 (existing, false)", !rejected.second && rejected.first->value == 10);
    entry_map free_probe;
    check_bool("被拒绝的元素仍是 free", free_probe.insert(duplicate).second);
    check_size("map 重复 insert 不增长", map.size(), 2);

    entry m1{ 1, 10 };
    entry m2{ 1, 11 };
    entry m3{ 1, 12 };
    entry m4{ 2, 20 };
    entry m5{ 3, 30 };
    entry_multimap multi;
    multi.insert(m1);
    multi.insert(m2);
    multi.insert(m3);
    multi.insert(m4);
    multi.insert(m5);
    check_size("multimap 同键多值 size()", multi.size(), 5);
    check_size("multimap count(1)", multi.count(1), 3);
    check_size("multimap count(2)", multi.count(2), 1);
    check_entries("multimap 内容（含重复键）", multi, { { 1, 10 }, { 1, 11 }, { 1, 12 }, { 2, 20 }, { 3, 30 } });
    const entry_multimap& const_ref = multi;
    check_size("const count(1)", const_ref.count(1), 3);
    check_bool("const contains", const_ref.contains(2) && !const_ref.contains(4));
}

void test_lookup()
{
    section("2. find / contains / count / equal_range");
    entry a{ 10, 100 };
    entry b{ 20, 200 };
    entry c{ 30, 300 };
    entry_map map;
    map.insert(a);
    map.insert(b);
    map.insert(c);
    check_bool("find 命中", map.find(20) != map.end() && map.find(20)->value == 200);
    check_bool("find 未命中返回 end()", map.find(25) == map.end());
    check_bool("contains 命中 / 未命中", map.contains(30) && !map.contains(35));
    check_size("count 命中", map.count(10), 1);
    check_size("count 未命中", map.count(99), 0);
    const auto range = map.equal_range(30);
    check_bool("equal_range 单元素区间", range.first != range.second && range.first->key == 30);
    const auto missing = map.equal_range(35);
    check_bool("equal_range 未命中为空区间", missing.first == missing.second && missing.first == map.end());

    entry m1{ 1, 10 };
    entry m2{ 1, 11 };
    entry m3{ 1, 12 };
    entry m4{ 2, 20 };
    entry_multimap multi;
    multi.insert(m1);
    multi.insert(m2);
    multi.insert(m3);
    multi.insert(m4);
    check_size("multimap count 重复键", multi.count(1), 3);
    const auto dup = multi.equal_range(1);
    check_size("multimap equal_range 长度", std::size_t(std::distance(dup.first, dup.second)), 3);
    int sum = 0;
    for (auto it = dup.first; it != dup.second; ++it)
        sum += it->value;
    check_int("multimap equal_range 值求和", sum, 33);
    const entry_multimap& const_ref = multi;
    check_size("const count", const_ref.count(1), 3);
    check_bool("const find", const_ref.find(2) != const_ref.end());
}

void test_iteration()
{
    section("3. 迭代与元素成员访问");
    entry a{ 1, 10 };
    entry b{ 2, 20 };
    entry c{ 3, 30 };
    entry_map map;
    map.insert(a);
    map.insert(b);
    map.insert(c);
    int key_sum = 0;
    int value_sum = 0;
    std::size_t count = 0;
    for (auto it = map.begin(); it != map.end(); ++it)
    {
        key_sum += it->key;
        value_sum += it->value;
        ++count;
    }
    check_int("it->key 求和", key_sum, 6);
    check_int("it->value 求和", value_sum, 60);
    check_size("迭代计数", count, 3);
    check_bool("operator* 返回 value_type&", std::is_same_v<decltype(*map.begin()), entry&>);

    int sum = 0;
    for (const auto& item : map)
        sum += item.value;
    check_int("范围 for 的 value 求和", sum, 60);
    check_size("std::distance", std::size_t(std::distance(map.begin(), map.end())), 3);

    const entry_map& const_ref = map;
    check_size("const 迭代", std::size_t(std::distance(const_ref.begin(), const_ref.end())), 3);
    check_bool("const cbegin 可解引用", const_ref.cbegin()->key > 0);
}

void test_rehash()
{
    section("4. rehash 触发后元素地址不变、迭代仍能遍历全部");
    entry entries[24]{};
    for (int i = 0; i < 24; ++i)
    {
        entries[i].key = i;
        entries[i].value = i * 10;
    }
    entry_map map;
    check_size("初始 bucket_count", map.bucket_count(), 16);
    for (int i = 0; i < 24; ++i)
        map.insert(entries[i]);
    check_size("跨阈值后 size()", map.size(), 24);
    check_size("跨阈值后 bucket_count 倍增", map.bucket_count(), 32);
    bool all_found = true;
    bool addresses_stable = true;
    for (int i = 0; i < 24; ++i)
    {
        const auto found = map.find(i);
        if (found == map.end())
        {
            all_found = false;
            continue;
        }
        if (std::addressof(*found) != &entries[i])
            addresses_stable = false;
    }
    check_bool("rehash 后每个键仍可查", all_found);
    check_bool("rehash 后元素地址不变", addresses_stable);
    check_size("rehash 后迭代遍历全部", std::size_t(std::distance(map.begin(), map.end())), 24);
    int sum = 0;
    for (const entry& value : map)
        sum += value.key;
    check_int("rehash 后遍历键求和", sum, 276);
    map.rehash(64);
    check_size("rehash(64) 后 bucket_count", map.bucket_count(), 64);
    check_size("rehash 不改 size()", map.size(), 24);
    check_bool("rehash 后地址仍不变", std::addressof(*map.find(0)) == &entries[0]);
}

void test_erase_and_reuse()
{
    section("5. erase(iterator) / erase(key) / clear 后元素复用（含桶尾节点与跨容器）");
    entry a{ 1, 10 };
    entry b{ 2, 20 };
    entry c{ 3, 30 };
    entry d{ 4, 40 };
    entry_map map;
    map.insert(a);
    map.insert(b);
    map.insert(c);
    map.insert(d);
    auto position = map.erase(map.find(3));
    check_size("erase(iterator) 后 size()", map.size(), 3);
    check_bool("erase(iterator) 返回后继", position == map.end() || map.contains(position->key));
    const auto reused = map.insert(c);
    check_bool("被摘下的元素可再次 insert", reused.second && map.size() == 4);
    check_bool("复用后地址不变", std::addressof(*map.find(3)) == &c);
    check_size("map erase(key) 命中返回 1", map.erase(4), 1);
    check_size("map erase(key) 未命中返回 0", map.erase(99), 0);
    check_bool("erase(key) 后不再包含", !map.contains(4));

    entry k1{ 1, 10 };
    entry k2{ 2, 20 };
    entry k3{ 3, 30 };
    entry k4{ 4, 40 };
    entry* const lookup[5]{ nullptr, &k1, &k2, &k3, &k4 };
    entry_map ranged;
    ranged.insert(k1);
    ranged.insert(k2);
    ranged.insert(k3);
    ranged.insert(k4);
    int erased[2]{};
    auto stop = ranged.begin();
    for (int i = 0; i < 2; ++i)
    {
        erased[i] = stop->key;
        ++stop;
    }
    ranged.erase(ranged.begin(), stop);
    check_size("erase(first, last) 后 size()", ranged.size(), 2);
    check_bool(
        "区间 erase 后不再包含被删键",
        !ranged.contains(erased[0]) && !ranged.contains(erased[1])
    );
    const auto r0 = ranged.insert(*lookup[erased[0]]);
    const auto r1 = ranged.insert(*lookup[erased[1]]);
    check_bool(
        "区间 erase 后被删元素可重新插入",
        r0.second && r1.second && ranged.size() == 4
    );

    entry q1{ 1, 10 };
    entry q2{ 2, 20 };
    entry q3{ 3, 30 };
    entry_map cleared;
    cleared.insert(q1);
    cleared.insert(q2);
    cleared.insert(q3);
    cleared.clear();
    check_bool("clear 后为空", cleared.empty() && cleared.size() == 0);
    const auto q3_reused = cleared.insert(q3);
    const auto q1_reused = cleared.insert(q1);
    const auto q2_reused = cleared.insert(q2);
    check_bool(
        "clear 后三个元素都可复用",
        q1_reused.second && q2_reused.second && q3_reused.second &&
        cleared.size() == 3 && cleared.contains(1) && cleared.contains(2) && cleared.contains(3)
    );

    entry tail{ 1, 10 };
    entry head{ 17, 170 };
    entry_map bucketed;
    bucketed.insert(tail);
    bucketed.insert(head);
    check_bool(
        "两键同桶且后插者为桶头（另一节点为桶尾）",
        bucketed.bucket(1) == bucketed.bucket(17) &&
        std::addressof(*bucketed.begin()) == &head
    );
    const bool tail_erased = bucketed.erase(1) == 1;
    const auto tail_again = bucketed.insert(tail);
    check_bool(
        "桶尾节点摘链后可重新 insert，size / contains 正确",
        tail_erased && tail_again.second && bucketed.size() == 2 &&
        bucketed.contains(1) && bucketed.contains(17) &&
        bucketed.find(1)->value == 10
    );

    entry traveler{ 5, 50 };
    entry_map owner;
    entry_map adopter;
    owner.insert(traveler);
    owner.erase(owner.find(5));
    const auto adopted = adopter.insert(traveler);
    check_bool(
        "同一节点 erase 后可插入另一个容器",
        adopted.second && adopter.size() == 1 && adopter.contains(5) && owner.empty()
    );
    adopter.clear();
    const auto returned = owner.insert(traveler);
    check_bool(
        "clear 后同一节点可再插回原容器",
        returned.second && owner.size() == 1 && owner.contains(5)
    );

    entry mm1{ 1, 10 };
    entry mm2{ 2, 20 };
    entry mm3{ 2, 21 };
    entry mm4{ 2, 22 };
    entry mm5{ 3, 30 };
    entry mm6{ 4, 40 };
    entry_multimap multi;
    multi.insert(mm1);
    multi.insert(mm2);
    multi.insert(mm3);
    multi.insert(mm4);
    multi.insert(mm5);
    multi.insert(mm6);
    check_size("multimap erase(key) 返回计数", multi.erase(2), 3);
    check_size("multimap erase(key) 未命中返回 0", multi.erase(9), 0);
    check_bool("multimap erase(key) 后不含该键", !multi.contains(2) && multi.size() == 3);
    auto one = multi.find(4);
    multi.erase(one);
    check_size("multimap erase(iterator) 只删一个", multi.size(), 2);
    const auto again = multi.insert(mm6);
    check_bool("被删的 4 可再次插入", again->value == 40 && multi.count(4) == 1);
}

void test_buckets()
{
    section("6. 桶信息");
    entry a{ 1, 10 };
    entry b{ 2, 20 };
    entry c{ 3, 30 };
    entry_map map;
    map.insert(a);
    map.insert(b);
    map.insert(c);
    check_size("bucket_count 初始为 16", entry_map{}.bucket_count(), 16);
    check_bool("bucket(key) 在范围内", map.bucket(3) < map.bucket_count());
    check_bool("load_factor == size / bucket_count", map.load_factor() == 3.0f / 16.0f);
    check_bool("max_load_factor 默认 1.0", map.max_load_factor() == 1.0f);
    map.max_load_factor(0.5f);
    check_bool("max_load_factor setter", map.max_load_factor() == 0.5f);
    entry d{ 4, 40 };
    entry e{ 5, 50 };
    entry f{ 6, 60 };
    entry g{ 7, 70 };
    entry h{ 8, 80 };
    entry i{ 9, 90 };
    map.insert(d);
    map.insert(e);
    map.insert(f);
    map.insert(g);
    map.insert(h);
    map.insert(i);
    check_size("max_load_factor 0.5 下提前倍增", map.bucket_count(), 32);
    map.max_load_factor(1.0f);
    check_bool("hash_function 可用", map.hash_function()(4) == entry_hash{}(4));
    check_bool("key_eq 可用", map.key_eq()(1, 1) && !map.key_eq()(1, 2));
    map.reserve(128);
    check_bool("reserve 后 bucket_count 足够", map.bucket_count() >= 128 && map.size() == 9);
}

void test_compare_and_contract()
{
    section("7. 比较、swap 与无拷贝/移动契约");
    entry a1{ 1, 10 };
    entry a2{ 2, 20 };
    entry b1{ 1, 10 };
    entry b2{ 2, 20 };
    entry_map equal_a;
    equal_a.insert(a1);
    equal_a.insert(a2);
    entry_map equal_b;
    equal_b.insert(b1);
    equal_b.insert(b2);
    check_bool("operator== 无序等价（键与值）", equal_a == equal_b);
    entry u1{ 1, 10 };
    entry u3{ 2, 21 };
    entry_map unequal;
    unequal.insert(u1);
    unequal.insert(u3);
    check_bool("operator== 值不同返回 false", !(equal_a == unequal));

    entry c1{ 1, 10 };
    entry c2{ 2, 20 };
    entry_map lhs;
    lhs.insert(c1);
    entry_map rhs;
    rhs.insert(c2);
    lhs.swap(rhs);
    check_bool("swap 后本侧得到对方内容", lhs.contains(2) && lhs.size() == 1);
    check_bool("swap 后对方得到本侧内容", rhs.contains(1) && rhs.size() == 1);

    check_bool(
        "容器不可拷贝 / 不可移动",
        !std::is_copy_constructible_v<entry_map> && !std::is_move_constructible_v<entry_map>
    );
    check_bool(
        "容器不可拷贝赋值 / 不可移动赋值",
        !std::is_copy_assignable_v<entry_map> && !std::is_move_assignable_v<entry_map>
    );
    check_bool(
        "容器不提供 emplace / assign",
        !has_emplace<entry_map> && !has_assign<entry_map>
    );
    check_bool(
        "容器不提供 operator[] / at / try_emplace / insert_or_assign",
        !has_subscript<entry_map> && !has_at<entry_map> &&
        !has_try_emplace<entry_map> && !has_insert_or_assign<entry_map>
    );
    check_bool("iterator 是 forward_iterator", std::forward_iterator<entry_map::iterator>);
}

void test_dual_hook()
{
    section("8. 双 hook 多重归属：同一元素同时进 unordered_map 与 intrusive_list");
    dual_entry x{ 1, 10 };
    dual_entry y{ 2, 20 };
    dual_map by_value;
    utl::intrusive_list<dual_entry, list_hook> by_tag;
    by_value.insert(x);
    by_value.insert(y);
    by_tag.push_back(y);
    check_size("map 与 list 各自持有元素", by_value.size() + by_tag.size(), 3);
    check_bool(
        "x 只在 map 中",
        by_value.contains(x.key) && std::addressof(by_tag.front()) != &x
    );
    check_bool(
        "y 同时挂在 map 与 list",
        by_value.contains(y.key) &&
        std::addressof(by_tag.front()) == &y
    );
    by_value.clear();
    check_bool("清一个容器不影响另一个", by_tag.size() == 1 && std::addressof(by_tag.front()) == &y);
    check_bool("清 map 后 y 可重新插入", by_value.insert(y).second);
    check_bool(
        "y 的 list hook 仍成链",
        std::distance(by_tag.begin(), by_tag.end()) == 1
    );
    check_bool("清 map 后 list 仍可遍历", by_tag.begin()->key == 2);
    by_tag.clear();
    by_tag.push_back(y);
    check_bool(
        "清 list 后 y 的 list hook 可复用",
        by_tag.size() == 1 && std::addressof(by_tag.front()) == &y
    );
}

void test_constexpr_cases()
{
    section("9. constexpr 用例（栈数组 + 自定义 constexpr_hash）");
    check_bool("constexpr_map_ops() 返回 true", constexpr_map_ops());
    check_bool("constexpr_map_rehash() 返回 true", constexpr_map_rehash());
    check_bool("constexpr_multimap_ops() 返回 true", constexpr_multimap_ops());
    check_bool("constexpr_multimap_rehash() 返回 true", constexpr_multimap_rehash());
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_19_intrusive_unordered_map: intrusive_unordered_map / intrusive_unordered_multimap 的 KeyOfValue 取键、动态桶 rehash 与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(intrusive_unordered_map<entry, key_of_entry>) = %zu, sizeof(entry) = %zu\n",
        sizeof(entry_map), sizeof(entry)
    );
    printf(
        "  sizeof(intrusive_unordered_map_node) = %zu, sizeof(void*) = %zu（linked 标志多 1 字节，按对齐填充）\n",
        sizeof(utl::intrusive_unordered_map_node), sizeof(void*)
    );

    test_insert();
    test_lookup();
    test_iteration();
    test_rehash();
    test_erase_and_reuse();
    test_buckets();
    test_compare_and_contract();
    test_dual_hook();
    test_constexpr_cases();

    printf(
        "\n  契约提示：元素必须比容器活得久，销毁前先摘链；容器会 rehash（桶数组动态增长），但元素地址不变。\n"
    );

    const bool all_ok = (g_fail == 0);
    printf(
        "\n%s%s%s 共 %d 项检查: %s%d 通过%s, %s%d 失败%s\n",
        ansi::bold.data(), all_ok ? kGreen : kRed, all_ok ? "[PASS]" : "[FAIL]",
        g_pass + g_fail,
        kGreen, g_pass, kReset,
        kRed, g_fail, kReset
    );

    waitEnter();
    return all_ok ? 0 : 1;
}
