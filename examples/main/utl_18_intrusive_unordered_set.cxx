// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_18_intrusive_unordered_set —— 检验 kawaii::utl::intrusive_unordered_set / intrusive_unordered_multiset 的侵入式 hook、动态桶 rehash 与 constexpr 支持
//
//   1. insert 去重 / multiset 允许重复 / size（栈上元素，free 状态可观察）
//   2. find / contains / count / equal_range
//   3. rehash 触发后元素地址不变、迭代仍能遍历全部
//   4. erase(iterator) / erase(key) / clear 后元素复用（含桶尾节点与跨容器复用）
//   5. bucket_count / load_factor / max_load_factor
//   6. 无拷贝/移动（static_assert）与契约
//   7. 双 hook 多重归属：同一元素同时进 unordered_set 与 intrusive_list
//   8. constexpr 用例（栈数组 + 自定义 constexpr_hash）

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_intrusive_list.hxx"
#include "kawaii/utl/kawaii_utl_intrusive_unordered_set.hxx"
#include "kawaii/utl/kawaii_utl_intrusive_unordered_multiset.hxx"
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

struct item : utl::intrusive_unordered_set_node
{
    int value{ 0 };
    constexpr item() noexcept = default;
    constexpr item(int v) noexcept : value{ v } {}
    friend constexpr bool operator==(const item& lhs, const item& rhs) noexcept
    {
        return lhs.value == rhs.value;
    }
};

struct constexpr_hash
{
    constexpr std::size_t operator()(const item& value) const noexcept
    {
        return static_cast<std::size_t>(value.value) * 2654435761u;
    }
};

struct list_hook : utl::intrusive_list_node {};

struct dual_item : utl::intrusive_unordered_set_node, list_hook
{
    int value{ 0 };
    constexpr dual_item() noexcept = default;
    explicit constexpr dual_item(int v) noexcept : value{ v } {}
    friend constexpr bool operator==(const dual_item& lhs, const dual_item& rhs) noexcept
    {
        return lhs.value == rhs.value;
    }
};

struct dual_hash
{
    constexpr std::size_t operator()(const dual_item& value) const noexcept
    {
        return static_cast<std::size_t>(value.value) * 2654435761u;
    }
};

namespace
{
using item_set      = utl::intrusive_unordered_set<item, constexpr_hash>;
using item_multiset = utl::intrusive_unordered_multiset<item, constexpr_hash>;
using dual_set      = utl::intrusive_unordered_set<dual_item, dual_hash>;

template <typename Container>
concept has_emplace = requires (Container& container, typename Container::value_type& value)
{
    container.emplace(value);
};

template <typename Container>
concept has_assign = requires (Container& container, std::size_t count, typename Container::value_type& value)
{
    container.assign(count, value);
};

template <typename Container>
concept has_subscript = requires (Container& container, const typename Container::key_type& key)
{
    container[key];
};

constexpr bool constexpr_set_ops() noexcept
{
    item items[6]{ item{ 30 }, item{ 10 }, item{ 20 }, item{ 30 }, item{ 40 }, item{ 25 } };
    utl::intrusive_unordered_set<item, constexpr_hash> set;
    if (!set.insert(items[0]).second || !set.insert(items[1]).second || !set.insert(items[2]).second)
        return false;
    if (set.size() != 3 || !set.contains(10) || set.contains(99))
        return false;
    if (set.insert(items[3]).second || set.size() != 3)
        return false;
    utl::intrusive_unordered_set<item, constexpr_hash> free_probe;
    if (!free_probe.insert(items[3]).second)
        return false;
    if (set.count(10) != 1 || set.count(99) != 0)
        return false;
    if (set.find(20) == set.end() || set.find(20)->value != 20)
        return false;
    if (set.bucket(20) >= set.bucket_count() || set.load_factor() <= 0.0f)
        return false;
    int sum = 0;
    int count = 0;
    for (const item& value : set)
    {
        sum += value.value;
        ++count;
    }
    if (count != 3 || sum != 60)
        return false;
    auto next = set.erase(set.find(20));
    if (set.size() != 2 || set.contains(20))
        return false;
    (void)next;
    set.clear();
    if (!set.empty() || set.begin() != set.end())
        return false;
    if (!set.insert(items[2]).second || set.size() != 1)
        return false;
    return set.contains(20) && set.count(20) == 1;
}

constexpr bool constexpr_set_rehash() noexcept
{
    item items[24]{};
    for (int i = 0; i < 24; ++i)
        items[i].value = i;
    utl::intrusive_unordered_set<item, constexpr_hash> set;
    if (set.bucket_count() != 16)
        return false;
    for (int i = 0; i < 24; ++i)
        set.insert(items[i]);
    if (set.size() != 24 || set.bucket_count() != 32)
        return false;
    for (int i = 0; i < 24; ++i)
    {
        if (set.find(i) == set.end())
            return false;
        if (std::addressof(*set.find(i)) != &items[i])
            return false;
    }
    if (std::distance(set.begin(), set.end()) != 24)
        return false;
    if (set.erase(5) != 1 || set.contains(5))
        return false;
    if (!set.insert(items[5]).second || set.size() != 24)
        return false;
    set.clear();
    return set.empty();
}

constexpr bool constexpr_multiset_ops() noexcept
{
    item items[8]{ item{ 2 }, item{ 2 }, item{ 2 }, item{ 5 }, item{ 1 }, item{ 7 }, item{ 2 }, item{ 3 } };
    utl::intrusive_unordered_multiset<item, constexpr_hash> multi;
    multi.insert(items[0]);
    multi.insert(items[1]);
    multi.insert(items[2]);
    multi.insert(items[3]);
    multi.insert(items[4]);
    if (multi.size() != 5 || multi.count(2) != 3)
        return false;
    const auto range = multi.equal_range(2);
    if (std::distance(range.first, range.second) != 3)
        return false;
    int sum = 0;
    for (auto it = range.first; it != range.second; ++it)
        sum += it->value;
    if (sum != 6)
        return false;
    if (multi.erase(2) != 3 || multi.size() != 2 || multi.contains(2))
        return false;
    const auto inserted = multi.insert(items[6]);
    if (inserted->value != 2 || multi.count(2) != 1)
        return false;
    multi.clear();
    if (!multi.empty() || multi.begin() != multi.end())
        return false;
    multi.insert(items[7]);
    return multi.size() == 1 && multi.count(3) == 1;
}

constexpr bool constexpr_multiset_rehash() noexcept
{
    item items[24]{};
    for (int i = 0; i < 24; ++i)
        items[i].value = i;
    utl::intrusive_unordered_multiset<item, constexpr_hash> multi;
    for (int i = 0; i < 24; ++i)
        multi.insert(items[i]);
    if (multi.size() != 24 || multi.bucket_count() != 32)
        return false;
    if (multi.count(7) != 1 || !multi.contains(23))
        return false;
    if (std::addressof(*multi.find(7)) != &items[7])
        return false;
    if (std::distance(multi.begin(), multi.end()) != 24)
        return false;
    multi.clear();
    return multi.empty() && multi.bucket_count() == 32;
}

static_assert(std::is_same_v<item_set::key_type, item>);
static_assert(std::is_same_v<item_set::value_type, item>);
static_assert(std::is_same_v<item_set::size_type, std::size_t>);
static_assert(std::is_same_v<item_set::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<item_set::hasher, constexpr_hash>);
static_assert(std::is_same_v<item_set::key_equal, std::equal_to<item>>);
static_assert(std::is_same_v<item_set::node_type, utl::intrusive_unordered_set_node>);
static_assert(std::is_same_v<item_multiset::node_type, utl::intrusive_unordered_multiset_node>);
static_assert(std::is_same_v<
    std::iterator_traits<item_set::iterator>::iterator_category,
    std::forward_iterator_tag
>);
static_assert(std::is_same_v<
    decltype(std::declval<item_set&>().insert(std::declval<item&>())),
    std::pair<item_set::iterator, bool>
>);
static_assert(std::is_same_v<
    decltype(std::declval<item_multiset&>().insert(std::declval<item&>())),
    item_multiset::iterator
>);
static_assert(!std::is_copy_constructible_v<item_set>);
static_assert(!std::is_move_constructible_v<item_set>);
static_assert(!std::is_copy_assignable_v<item_set>);
static_assert(!std::is_move_assignable_v<item_set>);
static_assert(std::is_trivially_destructible_v<utl::intrusive_unordered_set_node>);
static_assert(!std::is_trivially_destructible_v<item_set>);
static_assert(!has_emplace<item_set> && !has_assign<item_set> && !has_subscript<item_set>);
static_assert(constexpr_set_ops());
static_assert(constexpr_set_rehash());
static_assert(constexpr_multiset_ops());
static_assert(constexpr_multiset_rehash());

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

void print_values(const std::vector<int>& values)
{
    printf("[");
    for (std::size_t i = 0; i < values.size(); ++i)
    {
        if (i != 0) printf(" ");
        printf("%d", values[i]);
    }
    printf("]");
}

template <typename Container>
std::vector<int> collect_values(const Container& container)
{
    std::vector<int> values;
    for (const auto& value : container)
        values.push_back(value.value);
    std::sort(values.begin(), values.end());
    return values;
}

template <typename Container>
void check_values(const char* label, const Container& container, std::initializer_list<int> want)
{
    const std::vector<int> got = collect_values(container);
    const std::vector<int> expected(want.begin(), want.end());
    record(got == expected, label);
    printf("got ");
    print_values(got);
    printf(" want ");
    print_values(expected);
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
    section("1. insert 去重 / multiset 允许重复 / size");
    item a{ 3 };
    item b{ 1 };
    item c{ 2 };
    item duplicate{ 3 };
    item_set set;
    const auto first = set.insert(a);
    check_bool("set insert 首次返回 (iterator, true)", first.second && first.first->value == 3);
    set.insert(b);
    set.insert(c);
    check_size("set 去重后 size()", set.size(), 3);
    check_values("set 内容", set, { 1, 2, 3 });
    const auto rejected = set.insert(duplicate);
    check_bool("set 重复键返回 (existing, false)", !rejected.second && rejected.first->value == 3);
    item_set free_probe;
    check_bool("被拒绝的元素仍是 free", free_probe.insert(duplicate).second);
    check_size("set 重复 insert 不增长", set.size(), 3);

    item d{ 2 };
    item e{ 2 };
    item f{ 5 };
    item_multiset multi;
    const auto first_multi = multi.insert(d);
    const auto second_multi = multi.insert(e);
    multi.insert(f);
    check_size("multiset 允许重复 size()", multi.size(), 3);
    check_values("multiset 等键均被保留", multi, { 2, 2, 5 });
    check_size("multiset count(2)", multi.count(2), 2);
    check_bool(
        "multiset insert 返回元素自身迭代器",
        std::addressof(*first_multi) == std::addressof(d) &&
        std::addressof(*second_multi) == std::addressof(e)
    );
}

void test_lookup()
{
    section("2. find / contains / count / equal_range");
    item a{ 10 };
    item b{ 20 };
    item c{ 30 };
    item d{ 40 };
    item_set set;
    set.insert(a);
    set.insert(b);
    set.insert(c);
    set.insert(d);
    check_bool("find 命中", set.find(20) != set.end() && set.find(20)->value == 20);
    check_bool("find 未命中返回 end()", set.find(25) == set.end());
    check_bool("contains 命中 / 未命中", set.contains(30) && !set.contains(35));
    check_size("count 命中", set.count(10), 1);
    check_size("count 未命中", set.count(99), 0);
    const auto range = set.equal_range(30);
    check_bool("equal_range 单元素区间", range.first != range.second && range.first->value == 30);
    const auto missing = set.equal_range(35);
    check_bool("equal_range 未命中为空区间", missing.first == missing.second && missing.first == set.end());

    item m1{ 1 };
    item m2{ 2 };
    item m3{ 2 };
    item m4{ 2 };
    item m5{ 3 };
    item_multiset multi;
    multi.insert(m1);
    multi.insert(m2);
    multi.insert(m3);
    multi.insert(m4);
    multi.insert(m5);
    check_size("multiset count 重复键", multi.count(2), 3);
    const auto dup = multi.equal_range(2);
    check_size("multiset equal_range 长度", std::size_t(std::distance(dup.first, dup.second)), 3);
    int sum = 0;
    for (auto it = dup.first; it != dup.second; ++it)
        sum += it->value;
    check_int("multiset equal_range 求和", sum, 6);
    const item_multiset& const_ref = multi;
    check_size("const count", const_ref.count(2), 3);
    check_bool("const find", const_ref.find(3) != const_ref.end());
}

void test_rehash()
{
    section("3. rehash 触发后元素地址不变、迭代仍能遍历全部");
    item items[24]{};
    for (int i = 0; i < 24; ++i)
        items[i].value = i;
    item_set set;
    check_size("初始 bucket_count", set.bucket_count(), 16);
    for (int i = 0; i < 24; ++i)
        set.insert(items[i]);
    check_size("跨阈值后 size()", set.size(), 24);
    check_size("跨阈值后 bucket_count 倍增", set.bucket_count(), 32);
    bool all_found = true;
    bool addresses_stable = true;
    for (int i = 0; i < 24; ++i)
    {
        const auto found = set.find(i);
        if (found == set.end())
        {
            all_found = false;
            continue;
        }
        if (std::addressof(*found) != &items[i])
            addresses_stable = false;
    }
    check_bool("rehash 后每个键仍可查", all_found);
    check_bool("rehash 后元素地址不变", addresses_stable);
    check_size("rehash 后迭代遍历全部", std::size_t(std::distance(set.begin(), set.end())), 24);
    int sum = 0;
    for (const item& value : set)
        sum += value.value;
    check_int("rehash 后遍历求和", sum, 276);
    set.rehash(64);
    check_size("rehash(64) 后 bucket_count", set.bucket_count(), 64);
    check_size("rehash 不改 size()", set.size(), 24);
    check_bool("rehash 后地址仍不变", std::addressof(*set.find(0)) == &items[0]);
}

void test_erase_and_reuse()
{
    section("4. erase(iterator) / erase(key) / clear 后元素复用（含桶尾节点与跨容器）");
    item a{ 1 };
    item b{ 2 };
    item c{ 3 };
    item d{ 4 };
    item e{ 5 };
    item_set set;
    set.insert(a);
    set.insert(b);
    set.insert(c);
    set.insert(d);
    set.insert(e);
    auto position = set.erase(set.find(3));
    check_size("erase(iterator) 后 size()", set.size(), 4);
    check_bool("erase(iterator) 返回后继", position == set.end() || set.contains(position->value));
    const auto reused = set.insert(c);
    check_bool("被摘下的元素可再次 insert", reused.second && set.size() == 5);
    check_bool("复用后地址不变", std::addressof(*set.find(3)) == &c);
    check_size("set erase(key) 命中返回 1", set.erase(4), 1);
    check_size("set erase(key) 未命中返回 0", set.erase(99), 0);
    check_bool("erase(key) 后不再包含", !set.contains(4));

    item k1{ 1 };
    item k2{ 2 };
    item k3{ 3 };
    item k4{ 4 };
    item* const lookup[5]{ nullptr, &k1, &k2, &k3, &k4 };
    item_set ranged;
    ranged.insert(k1);
    ranged.insert(k2);
    ranged.insert(k3);
    ranged.insert(k4);
    int erased[2]{};
    auto stop = ranged.begin();
    for (int i = 0; i < 2; ++i)
    {
        erased[i] = stop->value;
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

    item q1{ 1 };
    item q2{ 2 };
    item q3{ 3 };
    item_set cleared;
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

    item tail{ 1 };
    item head{ 17 };
    item_set bucketed;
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
        bucketed.contains(1) && bucketed.contains(17)
    );

    item traveler{ 5 };
    item_set owner;
    item_set adopter;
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

    item mm1{ 1 };
    item mm2{ 2 };
    item mm3{ 2 };
    item mm4{ 2 };
    item mm5{ 3 };
    item mm6{ 4 };
    item_multiset multi;
    multi.insert(mm1);
    multi.insert(mm2);
    multi.insert(mm3);
    multi.insert(mm4);
    multi.insert(mm5);
    multi.insert(mm6);
    check_size("multiset erase(key) 返回计数", multi.erase(2), 3);
    check_size("multiset erase(key) 未命中返回 0", multi.erase(9), 0);
    check_bool("multiset erase(key) 后不含该键", !multi.contains(2) && multi.size() == 3);
    auto one = multi.find(3);
    multi.erase(one);
    check_size("multiset erase(iterator) 只删一个", multi.size(), 2);
    const auto again = multi.insert(mm5);
    check_bool("被删的 3 可再次插入", again->value == 3 && multi.count(3) == 1);
}

void test_buckets()
{
    section("5. bucket_count / load_factor / max_load_factor");
    item a{ 1 };
    item b{ 2 };
    item c{ 3 };
    item_set set;
    set.insert(a);
    set.insert(b);
    set.insert(c);
    check_size("bucket_count 初始为 16", item_set{}.bucket_count(), 16);
    check_bool("bucket(key) 在范围内", set.bucket(3) < set.bucket_count());
    check_bool("load_factor == size / bucket_count", set.load_factor() == 3.0f / 16.0f);
    check_bool("max_load_factor 默认 1.0", set.max_load_factor() == 1.0f);
    set.max_load_factor(0.5f);
    check_bool("max_load_factor setter", set.max_load_factor() == 0.5f);
    item d{ 4 };
    item e{ 5 };
    item f{ 6 };
    item g{ 7 };
    item h{ 8 };
    item i{ 9 };
    set.insert(d);
    set.insert(e);
    set.insert(f);
    set.insert(g);
    set.insert(h);
    set.insert(i);
    check_size("max_load_factor 0.5 下提前倍增", set.bucket_count(), 32);
    set.max_load_factor(1.0f);
    check_bool("hash_function 可用", set.hash_function()(item{ 4 }) == constexpr_hash{}(item{ 4 }));
    check_bool("key_eq 可用", set.key_eq()(item{ 1 }, item{ 1 }) && !set.key_eq()(item{ 1 }, item{ 2 }));
    set.reserve(128);
    check_bool("reserve 后 bucket_count 足够", set.bucket_count() >= 128 && set.size() == 9);
}

void test_contract()
{
    section("6. 无拷贝/移动（static_assert）与契约");
    check_bool(
        "容器不可拷贝 / 不可移动",
        !std::is_copy_constructible_v<item_set> && !std::is_move_constructible_v<item_set>
    );
    check_bool(
        "容器不可拷贝赋值 / 不可移动赋值",
        !std::is_copy_assignable_v<item_set> && !std::is_move_assignable_v<item_set>
    );
    check_bool(
        "容器不提供 emplace / assign / operator[]",
        !has_emplace<item_set> && !has_assign<item_set> && !has_subscript<item_set>
    );
    check_bool("hook 可平凡继承", std::is_trivially_destructible_v<utl::intrusive_unordered_set_node>);
    check_bool("容器析构非平凡（释放桶数组）", !std::is_trivially_destructible_v<item_set>);
    check_bool(
        "size / empty / clear / swap 为 noexcept",
        noexcept(std::declval<const item_set&>().size()) &&
        noexcept(std::declval<const item_set&>().empty()) &&
        noexcept(std::declval<item_set&>().clear()) &&
        noexcept(std::declval<item_set&>().swap(std::declval<item_set&>()))
    );
    check_bool("iterator 是 forward_iterator", std::forward_iterator<item_set::iterator>);
    check_bool(
        "multiset erase(key) 返回 size_type",
        std::is_same_v<decltype(std::declval<item_multiset&>().erase(0)), item_multiset::size_type>
    );
}

void test_dual_hook()
{
    section("7. 双 hook 多重归属：同一元素同时进 unordered_set 与 intrusive_list");
    dual_item x{ 1 };
    dual_item y{ 2 };
    dual_set by_value;
    utl::intrusive_list<dual_item, list_hook> by_tag;
    by_value.insert(x);
    by_value.insert(y);
    by_tag.push_back(y);
    check_size("set 与 list 各自持有元素", by_value.size() + by_tag.size(), 3);
    check_bool(
        "x 只在 set 中",
        by_value.contains(dual_item{ 1 }) && std::addressof(by_tag.front()) != &x
    );
    check_bool(
        "y 同时挂在 set 与 list",
        by_value.contains(dual_item{ 2 }) &&
        std::addressof(by_tag.front()) == &y
    );
    by_value.clear();
    check_bool("清一个容器不影响另一个", by_tag.size() == 1 && std::addressof(by_tag.front()) == std::addressof(y));
    check_bool("清 set 后 y 可重新插入", by_value.insert(y).second);
    check_bool(
        "y 的 list hook 仍成链",
        std::distance(by_tag.begin(), by_tag.end()) == 1
    );
    check_bool("清 set 后 list 仍可遍历", by_tag.begin()->value == 2);
    by_tag.clear();
    by_tag.push_back(y);
    check_bool(
        "清 list 后 y 的 list hook 可复用",
        by_tag.size() == 1 && std::addressof(by_tag.front()) == &y
    );
}

void test_constexpr_cases()
{
    section("8. constexpr 用例（栈数组 + 自定义 constexpr_hash）");
    check_bool("constexpr_set_ops() 返回 true", constexpr_set_ops());
    check_bool("constexpr_set_rehash() 返回 true", constexpr_set_rehash());
    check_bool("constexpr_multiset_ops() 返回 true", constexpr_multiset_ops());
    check_bool("constexpr_multiset_rehash() 返回 true", constexpr_multiset_rehash());
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_18_intrusive_unordered_set: intrusive_unordered_set / intrusive_unordered_multiset 的侵入式 hook、动态桶 rehash 与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(intrusive_unordered_set<item>) = %zu, sizeof(item) = %zu\n",
        sizeof(item_set), sizeof(item)
    );
    printf(
        "  sizeof(intrusive_unordered_set_node) = %zu, sizeof(void*) = %zu（linked 标志多 1 字节，按对齐填充）\n",
        sizeof(utl::intrusive_unordered_set_node), sizeof(void*)
    );

    test_insert();
    test_lookup();
    test_rehash();
    test_erase_and_reuse();
    test_buckets();
    test_contract();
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
