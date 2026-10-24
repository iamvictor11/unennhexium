// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_14_intrusive_set —— 检验 kawaii::utl::intrusive_set / intrusive_multiset 的侵入式 hook、AVL 中序迭代与 constexpr 支持
//
//   1. insert 去重 / multiset 允许重复（元素为栈上对象，free 状态可观察）
//   2. 中序遍历有序 + -- 回退
//   3. find / count / contains / lower_bound / upper_bound（含 equal_range）
//   4. erase（迭代器 / 区间 / 键）/ clear 后元素复用
//   5. 按地址比较 ==，与按值比较 <=> 的差异
//   6. 自定义 Compare（降序）
//   7. 双 hook 多重归属：同一元素同时进 set 与 intrusive_list
//   8. constexpr 用例（栈数组）
//   9. 契约：无拷贝/移动、无 emplace、hook 平凡析构

#include "kua.hxx"
#include kawaii_etc_ansi
#include kawaii_utl_intrusive_list
#include kawaii_utl_intrusive_set
#include kawaii_utl_intrusive_multiset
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

struct item : utl::intrusive_set_node_t
{
    int value{ 0 };
    constexpr item() noexcept = default;
    constexpr item(int v) noexcept : value{ v } {}
    friend constexpr bool operator==(const item& lhs, const item& rhs) noexcept { return lhs.value == rhs.value; }
    friend constexpr auto operator<=>(const item& lhs, const item& rhs) noexcept { return lhs.value <=> rhs.value; }
    friend constexpr bool operator<(const item& lhs, const item& rhs) noexcept { return lhs.value < rhs.value; }
};

struct item_desc
{
    constexpr bool operator()(const item& lhs, const item& rhs) const noexcept { return lhs.value > rhs.value; }
};

struct list_hook : utl::intrusive_list_node_t {};

struct dual_item : utl::intrusive_set_node_t, list_hook
{
    int value{ 0 };
    constexpr dual_item() noexcept = default;
    explicit constexpr dual_item(int v) noexcept : value{ v } {}
    friend constexpr bool operator<(const dual_item& lhs, const dual_item& rhs) noexcept
    {
        return lhs.value < rhs.value;
    }
};

namespace
{
using item_set      = utl::intrusive_set<item>;
using item_multiset = utl::intrusive_multiset<item>;
using desc_set      = utl::intrusive_set<item, item_desc>;
using desc_multiset = utl::intrusive_multiset<item, item_desc>;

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
    item items[7]{ item{ 30 }, item{ 10 }, item{ 20 }, item{ 10 }, item{ 40 }, item{ 25 }, item{ 35 } };
    utl::intrusive_set<item> set;
    if (!set.insert(items[0]).second || !set.insert(items[1]).second || !set.insert(items[2]).second)
        return false;
    if (set.size() != 3 || !set.contains(10) || set.contains(99))
        return false;
    if (set.insert(items[3]).second || set.size() != 3)
        return false;
    if (items[3].m_intrusiveSetHeight != 0)
        return false;
    if (set.count(10) != 1 || set.count(99) != 0)
        return false;
    if (set.lower_bound(15)->value != 20 || set.upper_bound(20)->value != 30)
        return false;
    if (set.find(40) != set.end() || set.lower_bound(60) != set.end())
        return false;
    int values[3]{};
    int count = 0;
    for (const item& value : set)
        values[count++] = value.value;
    if (count != 3 || values[0] != 10 || values[1] != 20 || values[2] != 30)
        return false;
    auto next = set.erase(set.find(20));
    if (set.size() != 2 || next->value != 30 || set.contains(20))
        return false;
    if (items[2].m_intrusiveSetHeight != 0 || items[2].m_intrusiveSetLeft != nullptr || items[2].m_intrusiveSetRight != nullptr)
        return false;
    set.clear();
    if (!set.empty() || set.begin() != set.end())
        return false;
    if (!set.insert(items[2]).second || set.size() != 1)
        return false;
    utl::intrusive_multiset<item> multi;
    multi.insert(items[4]);
    multi.insert(items[5]);
    multi.insert(items[6]);
    if (multi.size() != 3 || multi.count(25) != 1 || multi.count(35) != 1)
        return false;
    if (multi.erase(35) != 1 || multi.size() != 2 || multi.contains(35))
        return false;
    return true;
}

constexpr bool constexpr_set_order_and_compare() noexcept
{
    item a{ 2 };
    item b{ 1 };
    item c{ 2 };
    item d{ 1 };
    utl::intrusive_set<item> lhs;
    lhs.insert(a);
    lhs.insert(b);
    utl::intrusive_set<item> rhs;
    rhs.insert(c);
    rhs.insert(d);
    if (lhs == rhs)
        return false;
    if ((lhs <=> rhs) != 0)
        return false;
    return lhs == lhs && (lhs <=> lhs) == 0;
}

static_assert(std::is_same_v<item_set::key_type, item>);
static_assert(std::is_same_v<item_set::value_type, item>);
static_assert(std::is_same_v<item_set::size_type, std::size_t>);
static_assert(std::is_same_v<item_set::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<item_set::key_compare, std::less<item>>);
static_assert(std::is_same_v<item_set::reference, item&>);
static_assert(std::is_same_v<item_set::const_reference, const item&>);
static_assert(std::is_same_v<item_set::node_type, utl::intrusive_set_node_t>);
static_assert(std::is_same_v<item_multiset::node_type, utl::intrusive_multiset_node_t>);
static_assert(std::bidirectional_iterator<item_set::iterator>);
static_assert(std::bidirectional_iterator<item_set::const_iterator>);
static_assert(std::convertible_to<item_set::iterator, item_set::const_iterator>);
static_assert(!std::is_same_v<item_set::iterator, item_set::const_iterator>);
static_assert(std::is_same_v<
    std::iterator_traits<item_set::iterator>::iterator_category,
    std::bidirectional_iterator_tag
>);
static_assert(std::is_nothrow_default_constructible_v<item_set>);
static_assert(!std::is_copy_constructible_v<item_set>);
static_assert(!std::is_move_constructible_v<item_set>);
static_assert(std::is_trivially_destructible_v<item_set>);
static_assert(!has_emplace<item_set> && !has_assign<item_set> && !has_subscript<item_set>);
static_assert(noexcept(std::declval<item_set&>().clear()));
static_assert(noexcept(std::declval<item_set&>().swap(std::declval<item_set&>())));
static_assert(constexpr_set_ops());
static_assert(constexpr_set_order_and_compare());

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
    section("1. insert 去重 / multiset 允许重复");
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
    check_values("set 升序内容", set, { 1, 2, 3 });
    const auto rejected = set.insert(duplicate);
    check_bool("set 重复键返回 (existing, false)", !rejected.second && rejected.first->value == 3);
    check_bool(
        "被拒绝的元素仍是 free",
        duplicate.m_intrusiveSetHeight == 0 &&
        duplicate.m_intrusiveSetLeft == nullptr &&
        duplicate.m_intrusiveSetRight == nullptr
    );
    check_size("set 重复 insert 不增长", set.size(), 3);

    item d{ 2 };
    item e{ 2 };
    item f{ 5 };
    item_multiset multi;
    const auto first_multi = multi.insert(d);
    const auto second_multi = multi.insert(e);
    multi.insert(f);
    check_size("multiset 允许重复 size()", multi.size(), 3);
    check_values("multiset 等键相邻", multi, { 2, 2, 5 });
    check_bool(
        "multiset 等键按插入顺序",
        std::addressof(*first_multi) == std::addressof(d) &&
        std::addressof(*second_multi) == std::addressof(e)
    );
    check_size("multiset count 重复键", multi.count(2), 2);
}

void test_iteration()
{
    section("2. 中序遍历有序 + -- 回退");
    item a{ 5 };
    item b{ 3 };
    item c{ 8 };
    item d{ 1 };
    item e{ 9 };
    item f{ 2 };
    item_set set;
    set.insert(a);
    set.insert(b);
    set.insert(c);
    set.insert(d);
    set.insert(e);
    set.insert(f);
    check_values("中序遍历升序", set, { 1, 2, 3, 5, 8, 9 });
    int sum = 0;
    for (const item& value : set)
        sum += value.value;
    check_int("范围 for 求和", sum, 28);
    check_size("std::distance", std::size_t(std::distance(set.begin(), set.end())), 6);
    check_int("begin() 为最小元素", set.begin()->value, 1);
    auto last = set.end();
    --last;
    check_int("--end() 为最大元素", last->value, 9);
    --last;
    check_int("再 -- 退一位", last->value, 8);
    auto post = last--;
    check_int("后置 -- 返回旧位置", post->value, 8);
    check_int("后置 -- 后位置前移", last->value, 5);
    const item_set& const_ref = set;
    check_int("const_iterator 解引用", const_ref.begin()->value, 1);
    check_int("const --end()", (--const_ref.end())->value, 9);
}

void test_lookup()
{
    section("3. find / count / contains / lower_bound / upper_bound");
    item a{ 10 };
    item b{ 20 };
    item c{ 30 };
    item d{ 40 };
    item_set set;
    set.insert(a);
    set.insert(b);
    set.insert(c);
    set.insert(d);
    const auto found = set.find(30);
    check_bool("find 命中", found != set.end() && found->value == 30);
    check_bool("find 未命中返回 end()", set.find(35) == set.end());
    check_bool("contains 命中 / 未命中", set.contains(40) && !set.contains(45));
    check_size("count 命中", set.count(10), 1);
    check_size("count 未命中", set.count(15), 0);
    check_int("lower_bound 精确命中", set.lower_bound(20)->value, 20);
    check_int("lower_bound 未命中返回后继", set.lower_bound(25)->value, 30);
    check_bool("lower_bound 超过最大值返回 end()", set.lower_bound(50) == set.end());
    check_int("upper_bound 精确命中返回后继", set.upper_bound(20)->value, 30);
    check_int("upper_bound 未命中返回后继", set.upper_bound(25)->value, 30);
    check_bool("upper_bound 最大值返回 end()", set.upper_bound(40) == set.end());
    const auto range = set.equal_range(30);
    check_bool("equal_range 命中为单元素区间", range.first != range.second && range.first->value == 30);
    const auto missing = set.equal_range(35);
    check_bool("equal_range 未命中为空区间", missing.first == missing.second && missing.first->value == 40);
    const item_set& const_ref = set;
    check_bool("const find 命中", const_ref.find(10) != const_ref.end() && const_ref.find(10)->value == 10);
    check_int("const lower_bound", const_ref.lower_bound(25)->value, 30);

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
    const auto dup_range = multi.equal_range(2);
    check_size(
        "multiset equal_range 长度",
        std::size_t(std::distance(dup_range.first, dup_range.second)),
        3
    );
    check_int("multiset lower_bound", multi.lower_bound(2)->value, 2);
    check_int("multiset upper_bound 越过重复段", multi.upper_bound(2)->value, 3);
}

void test_erase_and_reuse()
{
    section("4. erase（迭代器 / 区间 / 键）/ clear 后元素复用");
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
    check_int("erase(iterator) 返回后继", position->value, 4);
    check_bool("erase 只摘链：c 的 hook 归零", c.m_intrusiveSetHeight == 0 && c.m_intrusiveSetParent == nullptr);
    check_values("erase(iterator) 后内容", set, { 1, 2, 4, 5 });
    const auto reused = set.insert(c);
    check_bool("被摘下的元素可再次 insert", reused.second && set.size() == 5);
    check_values("复用后内容", set, { 1, 2, 3, 4, 5 });

    item r2{ 2 };
    item r1{ 1 };
    item r3{ 3 };
    item r4{ 4 };
    item_set root_erase;
    root_erase.insert(r2);
    root_erase.insert(r1);
    root_erase.insert(r3);
    root_erase.insert(r4);
    check_size("erase 根（双孩子）返回 1", root_erase.erase(2), 1);
    check_values("erase 根（双孩子）后中序", root_erase, { 1, 3, 4 });
    check_bool("被删根元素被摘链", r2.m_intrusiveSetHeight == 0 && r2.m_intrusiveSetLeft == nullptr);
    check_bool("后继元素地址不变", std::addressof(*root_erase.find(3)) == std::addressof(r3));

    check_size("set erase(key) 命中返回 1", set.erase(4), 1);
    check_size("set erase(key) 未命中返回 0", set.erase(99), 0);
    check_bool("erase(key) 后不再包含", !set.contains(4));

    item k1{ 1 };
    item k2{ 2 };
    item k3{ 3 };
    item k4{ 4 };
    item_set ranged;
    ranged.insert(k1);
    ranged.insert(k2);
    ranged.insert(k3);
    ranged.insert(k4);
    auto stop = ranged.begin();
    ++stop;
    ++stop;
    ranged.erase(ranged.begin(), stop);
    check_values("erase(first, last)", ranged, { 3, 4 });
    check_bool("区间 erase 后前两个元素自由", k1.m_intrusiveSetHeight == 0 && k2.m_intrusiveSetHeight == 0);

    item q1{ 1 };
    item q2{ 2 };
    item q3{ 3 };
    item_set cleared;
    cleared.insert(q1);
    cleared.insert(q2);
    cleared.insert(q3);
    cleared.clear();
    check_bool("clear 后为空", cleared.empty() && cleared.size() == 0);
    check_bool(
        "clear 只摘链：三个元素都自由",
        q1.m_intrusiveSetHeight == 0 && q2.m_intrusiveSetHeight == 0 && q3.m_intrusiveSetHeight == 0
    );
    cleared.insert(q3);
    cleared.insert(q1);
    check_values("clear 后复用元素", cleared, { 1, 3 });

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
    check_values("multiset erase(key) 删除全部相等键", multi, { 1, 3, 4 });
    check_size("multiset erase(key) 未命中返回 0", multi.erase(9), 0);
    auto one = multi.find(1);
    multi.erase(one);
    check_size("multiset erase(iterator) 只删一个", multi.size(), 2);
}

void test_address_compare()
{
    section("5. 按地址比较 ==，与按值比较 <=> 的差异");
    item a{ 1 };
    item b{ 2 };
    item c{ 1 };
    item d{ 2 };
    item_set lhs;
    lhs.insert(a);
    lhs.insert(b);
    item_set rhs;
    rhs.insert(c);
    rhs.insert(d);
    check_bool("不同对象、相同值：== 为假（按地址）", !(lhs == rhs));
    check_bool("不同对象、相同值：<=> 为 0（按元素值）", (lhs <=> rhs) == 0);
    check_bool("同一容器与自身：== 为真", lhs == lhs);
    check_bool("同一容器与自身：<=> 为 0", (lhs <=> lhs) == 0);
    item_set fewer;
    item e{ 1 };
    fewer.insert(e);
    check_bool("size 不同：== 为假", !(lhs == fewer));
    check_bool("size 不同：<=> 不为 0", (lhs <=> fewer) != 0);
}

void test_descending_compare()
{
    section("6. 自定义 Compare（降序）");
    item a{ 3 };
    item b{ 1 };
    item c{ 4 };
    item d{ 1 };
    item e{ 5 };
    item f{ 9 };
    item g{ 2 };
    item h{ 6 };
    desc_set set;
    set.insert(a);
    set.insert(b);
    set.insert(c);
    set.insert(d);
    set.insert(e);
    set.insert(f);
    set.insert(g);
    set.insert(h);
    check_size("降序 set 去重 size()", set.size(), 7);
    check_values("降序 set 遍历", set, { 9, 6, 5, 4, 3, 2, 1 });
    check_bool("key_comp 为降序", set.key_comp()(item{ 9 }, item{ 1 }) && !set.key_comp()(item{ 1 }, item{ 9 }));
    check_bool("value_comp 与 key_comp 一致", set.value_comp()(item{ 9 }, item{ 1 }));
    check_int("降序 upper_bound(4)", set.upper_bound(4)->value, 3);
    desc_multiset multi;
    item m1{ 1 };
    item m2{ 3 };
    item m3{ 1 };
    multi.insert(m2);
    multi.insert(m1);
    multi.insert(m3);
    check_values("降序 multiset 重复键相邻", multi, { 3, 1, 1 });
    check_size("降序 multiset erase(key) 计数", multi.erase(1), 2);
    multi.clear();
}

void test_dual_hook()
{
    section("7. 双 hook 多重归属：同一元素同时进 set 与 intrusive_list");
    dual_item x{ 1 };
    dual_item y{ 2 };
    utl::intrusive_set<dual_item> by_value;
    utl::intrusive_list<dual_item, list_hook> by_tag;
    by_value.insert(x);
    by_value.insert(y);
    by_tag.push_back(y);
    check_size("两个容器各自持有元素", by_value.size() + by_tag.size(), 3);
    check_bool(
        "x 只进 set",
        x.m_intrusiveSetLeft != nullptr || x.m_intrusiveSetHeight != 0
    );
    check_bool(
        "y 同时挂在 set 与 list",
        y.m_intrusiveSetHeight != 0 && static_cast<list_hook&>(y).m_intrusiveListNext != nullptr
    );
    by_value.clear();
    check_bool(
        "清一个容器不影响另一个",
        by_tag.size() == 1 && std::addressof(by_tag.front()) == std::addressof(y)
    );
    check_bool("清 set 后 y 的 set hook 归零", y.m_intrusiveSetHeight == 0);
    check_bool(
        "y 的 list hook 仍成链",
        static_cast<list_hook&>(y).m_intrusiveListPrev != nullptr &&
        static_cast<list_hook&>(y).m_intrusiveListNext != nullptr
    );
    by_tag.clear();
}

void test_constexpr_cases()
{
    section("8. constexpr 用例（栈数组）");
    check_bool("constexpr_set_ops() 返回 true", constexpr_set_ops());
    check_bool("constexpr_set_order_and_compare() 返回 true", constexpr_set_order_and_compare());
}

void test_contract()
{
    section("9. 契约：无拷贝/移动、无 emplace、hook 平凡析构");
    check_bool("容器不可拷贝 / 不可移动", !std::is_copy_constructible_v<item_set> && !std::is_move_constructible_v<item_set>);
    check_bool("容器不提供 emplace / assign / operator[]", !has_emplace<item_set> && !has_assign<item_set> && !has_subscript<item_set>);
    check_bool("hook 可平凡继承", std::is_trivially_destructible_v<utl::intrusive_set_node_t>);
    check_bool("容器析构为平凡（不做任何事）", std::is_trivially_destructible_v<item_set>);
    check_bool(
        "size / empty / clear / swap 为 noexcept",
        noexcept(std::declval<const item_set&>().size()) &&
        noexcept(std::declval<const item_set&>().empty()) &&
        noexcept(std::declval<item_set&>().clear()) &&
        noexcept(std::declval<item_set&>().swap(std::declval<item_set&>()))
    );
    check_bool("multiset insert 返回 iterator", std::is_same_v<decltype(std::declval<item_multiset&>().insert(std::declval<item&>())), item_multiset::iterator>);
    check_bool("set insert 返回 pair<iterator, bool>", std::is_same_v<decltype(std::declval<item_set&>().insert(std::declval<item&>())), std::pair<item_set::iterator, bool>>);
    check_bool("hook 字段带族前缀", std::is_same_v<decltype(item::m_intrusiveSetHeight), unsigned char>);
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_14_intrusive_set: intrusive_set / intrusive_multiset 的侵入式 hook、AVL 中序迭代与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(intrusive_set<item>) = %zu, sizeof(item) = %zu\n",
        sizeof(item_set), sizeof(item)
    );

    test_insert();
    test_iteration();
    test_lookup();
    test_erase_and_reuse();
    test_address_compare();
    test_descending_compare();
    test_dual_hook();
    test_constexpr_cases();
    test_contract();

    printf(
        "\n  契约提示：元素被销毁时仍挂在树上属于 UB；库不做 auto_unlink，析构里也没有 assert。\n"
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
