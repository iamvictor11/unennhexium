// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_09_fixed_set —— 检验 kawaii::utl::fixed_set / fixed_multiset 的 std::set / std::multiset 兼容接口、AVL 树与 constexpr 支持
//
//   1. insert 去重 / multiset 允许重复
//   2. 有序遍历（含 reverse_iterator）
//   3. find / count / lower_bound / upper_bound / equal_range
//   4. erase（迭代器 / 区间 / 键；multiset 的 erase(key) 计数）
//   5. 拷贝 / 移动 / 交换 / 比较
//   6. 自定义 Compare（降序）
//   7. constexpr 用例（int + constexpr_compare）
//   8. 契约装饰：满容量 / 外来迭代器为 assert + UB

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_fixed_set.hxx"
#include "kawaii/utl/kawaii_utl_fixed_multiset.hxx"
#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

struct constexpr_compare
{
    constexpr bool operator()(int lhs, int rhs) const noexcept { return lhs < rhs; }
};

struct descending_compare
{
    constexpr bool operator()(int lhs, int rhs) const noexcept { return lhs > rhs; }
};

template <typename T, std::size_t N, typename Compare = std::less<T>>
using fixed_set = utl::fixed_set<T, N, Compare>;

template <typename T, std::size_t N, typename Compare = std::less<T>>
using fixed_multiset = utl::fixed_multiset<T, N, Compare>;

namespace
{
using int_set         = fixed_set<int, 8>;
using int_multiset    = fixed_multiset<int, 8>;
using expr_set        = utl::fixed_set<int, 8, constexpr_compare>;
using expr_multiset   = utl::fixed_multiset<int, 8, constexpr_compare>;
using desc_set        = utl::fixed_set<int, 8, descending_compare>;
using desc_multiset   = utl::fixed_multiset<int, 8, descending_compare>;

constexpr auto make_constexpr_set() noexcept
{
    expr_set set;
    set.insert(30);
    set.insert(10);
    set.insert(20);
    return set;
}

constexpr bool constexpr_set_ops() noexcept
{
    expr_set set;
    for (int i = 5; i > 0; --i)
        set.insert(i * 10);
    if (set.empty() || set.size() != 5 || set.capacity() != 8 || set.max_size() != 8)
        return false;
    if (!set.contains(30) || set.contains(35) || set.count(30) != 1 || set.count(35) != 0)
        return false;
    if (set.insert(30).second || set.size() != 5)
        return false;
    const auto added = set.insert(25);
    if (!added.second || *added.first != 25 || set.size() != 6)
        return false;
    if (set.erase(25) != 1 || set.contains(25))
        return false;
    if (*set.lower_bound(30) != 30 || *set.upper_bound(30) != 40)
        return false;
    if (set.find(20) == set.end() || *set.find(20) != 20)
        return false;
    if (set.lower_bound(60) != set.end())
        return false;
    int sum = 0;
    for (int value : set)
        sum += value;
    if (sum != 150)
        return false;
    auto position = set.find(40);
    position = set.erase(position);
    if (set.size() != 4 || set.contains(40) || *position != 50)
        return false;
    set.clear();
    return set.empty() && set.begin() == set.end();
}

constexpr bool constexpr_multiset_ops() noexcept
{
    expr_multiset multi;
    multi.insert(2);
    multi.insert(1);
    multi.insert(2);
    if (multi.size() != 3 || multi.count(2) != 2 || multi.count(3) != 0)
        return false;
    const auto range = multi.equal_range(2);
    if (range.first == range.second || *range.first != 2)
        return false;
    if (multi.erase(2) != 2 || multi.size() != 1)
        return false;
    return multi.contains(1);
}

constexpr bool constexpr_set_copy_and_compare() noexcept
{
    const expr_set a{ 1, 2, 3 };
    const expr_set b{ 3, 2, 1 };
    const expr_set c{ 1, 2, 4 };
    if (!(a == b) || a == c || !(a != c))
        return false;
    if (!(a < c) || (c < a) || !((a <=> c) < 0))
        return false;
    expr_set d{ a };
    if (!(d == a))
        return false;
    expr_set e{ std::move(d) };
    if (!(e == a) || !d.empty())
        return false;
    expr_set f;
    f.insert(7);
    e.swap(f);
    if (e.size() != 1 || !e.contains(7) || f.size() != 3 || !f.contains(1))
        return false;
    return true;
}

static_assert(std::is_same_v<int_set::key_type, int>);
static_assert(std::is_same_v<int_set::value_type, int>);
static_assert(std::is_same_v<int_set::size_type, std::size_t>);
static_assert(std::is_same_v<int_set::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<int_set::reference, int&>);
static_assert(std::is_same_v<int_set::const_reference, const int&>);
static_assert(std::is_same_v<int_set::pointer, int*>);
static_assert(std::is_same_v<int_set::const_pointer, const int*>);
static_assert(std::is_same_v<int_set::key_compare, std::less<int>>);
static_assert(std::is_same_v<int_set::value_compare, std::less<int>>);
static_assert(std::bidirectional_iterator<int_set::iterator>);
static_assert(std::bidirectional_iterator<int_set::const_iterator>);
static_assert(std::convertible_to<int_set::iterator, int_set::const_iterator>);
static_assert(!std::is_same_v<int_set::iterator, int_set::const_iterator>);
static_assert(std::is_same_v<std::iterator_traits<int_set::iterator>::iterator_category, std::bidirectional_iterator_tag>);
static_assert(std::is_same_v<std::iterator_traits<int_set::iterator>::value_type, int>);
static_assert(std::is_same_v<int_set::reverse_iterator, std::reverse_iterator<int_set::iterator>>);
static_assert(std::is_same_v<int_set::const_reverse_iterator, std::reverse_iterator<int_set::const_iterator>>);
static_assert(std::is_nothrow_default_constructible_v<int_set>);
static_assert(!std::is_trivially_copyable_v<int_set>);
static_assert(std::is_nothrow_move_constructible_v<int_set> && std::is_nothrow_move_assignable_v<int_set>);
static_assert(noexcept(std::declval<int_set&>().swap(std::declval<int_set&>())));
static_assert(constexpr_set_ops());
static_assert(constexpr_multiset_ops());
static_assert(constexpr_set_copy_and_compare());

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

template <typename Set>
std::vector<int> collect(const Set& set)
{
    std::vector<int> values;
    for (int value : set)
        values.push_back(value);
    return values;
}

template <typename Set>
void check_values(const char* label, const Set& set, std::initializer_list<int> want)
{
    const std::vector<int> got = collect(set);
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
    const fixed_set<int, 8> values{ 3, 1, 2, 3, 1 };
    check_size("set initializer_list 去重 size()", values.size(), 3);
    check_values("set initializer_list 升序内容", values, { 1, 2, 3 });

    fixed_set<int, 8> set;
    check_bool("默认构造为空", set.empty() && set.size() == 0);
    const auto inserted = set.insert(42);
    check_bool("set insert 返回 (iterator, true)", inserted.second && *inserted.first == 42);
    const auto duplicate = set.insert(42);
    check_bool("set insert 重复返回 (existing, false)", !duplicate.second && *duplicate.first == 42);
    check_size("set insert 重复不增长", set.size(), 1);

    const auto emplaced = set.emplace(7);
    check_bool("set emplace 插入", emplaced.second && *emplaced.first == 7);
    check_bool("set emplace 重复返回 false", !set.emplace(7).second && set.size() == 2);

    set.insert({ 8, 9, 8 });
    check_values("set insert(initializer_list)", set, { 7, 8, 9, 42 });

    const std::vector<int> tail{ 10, 11, 12 };
    set.insert(tail.begin(), tail.end());
    check_values("set insert(first, last)", set, { 7, 8, 9, 10, 11, 12, 42 });

    const fixed_multiset<int, 8> dup{ 3, 1, 3, 2, 3 };
    check_size("multiset 允许重复 size()", dup.size(), 5);
    check_values("multiset 升序内容（重复相邻）", dup, { 1, 2, 3, 3, 3 });

    fixed_multiset<int, 8> multi;
    const auto first = multi.insert(5);
    check_int("multiset insert 返回 iterator", *first, 5);
    const auto again = multi.insert(5);
    check_bool("multiset 重复 insert 返回 iterator", *again == 5 && multi.size() == 2);
    multi.insert({ 5, 6 });
    check_values("multiset insert(initializer_list)", multi, { 5, 5, 5, 6 });
    check_int("multiset emplace(args)", *multi.emplace(7), 7);
}

void test_iteration()
{
    section("2. 有序遍历（含 reverse_iterator）");
    fixed_set<int, 16> set{ 5, 3, 8, 1, 9, 2 };
    check_values("中序遍历升序", set, { 1, 2, 3, 5, 8, 9 });

    int sum = 0;
    int count = 0;
    for (int value : set)
    {
        sum += value;
        ++count;
    }
    check_int("范围 for 求和", sum, 28);
    check_int("范围 for 计数", count, 6);
    check_size("std::distance", std::size_t(std::distance(set.begin(), set.end())), 6);
    check_int("begin() 为首元素", *set.begin(), 1);

    auto last = set.end();
    --last;
    check_int("--end() 为末元素", *last, 9);
    auto backward = last;
    --backward;
    check_int("--iterator 退一位", *backward, 8);

    std::vector<int> reversed;
    for (auto it = set.rbegin(); it != set.rend(); ++it)
        reversed.push_back(*it);
    check_bool("reverse_iterator 降序", reversed == std::vector<int>{ 9, 8, 5, 3, 2, 1 });

    const fixed_set<int, 16>& const_ref = set;
    std::vector<int> const_reversed;
    for (auto it = const_ref.crbegin(); it != const_ref.crend(); ++it)
        const_reversed.push_back(*it);
    check_bool("const reverse_iterator 降序", const_reversed == reversed);
    check_size("cbegin / cend 覆盖全部元素", std::size_t(std::distance(const_ref.cbegin(), const_ref.cend())), 6);

    fixed_set<int, 4> none;
    check_bool("空容器 begin() == end()", none.begin() == none.end());
    check_bool("空容器 rbegin() == rend()", none.rbegin() == none.rend());
    fixed_multiset<int, 8> multi{ 4, 4, 4 };
    check_size("multiset 迭代元素数", std::size_t(std::distance(multi.begin(), multi.end())), 3);
}

void test_lookup()
{
    section("3. find / count / lower_bound / upper_bound / equal_range");
    const fixed_set<int, 8> set{ 10, 20, 30, 40 };
    const auto found = set.find(30);
    check_bool("find 命中", found != set.end() && *found == 30);
    check_bool("find 未命中返回 end()", set.find(35) == set.end());
    check_bool("contains 命中 / 未命中", set.contains(40) && !set.contains(45));
    check_size("count 命中", set.count(10), 1);
    check_size("count 未命中", set.count(15), 0);

    check_int("lower_bound 精确命中", *set.lower_bound(20), 20);
    check_int("lower_bound 未命中返回后继", *set.lower_bound(25), 30);
    check_bool("lower_bound 超过最大值返回 end()", set.lower_bound(50) == set.end());
    check_int("upper_bound 精确命中返回后继", *set.upper_bound(20), 30);
    check_int("upper_bound 未命中返回后继", *set.upper_bound(25), 30);
    check_bool("upper_bound 最大值返回 end()", set.upper_bound(40) == set.end());

    const auto range = set.equal_range(30);
    check_bool("equal_range 命中非空", range.first != range.second && *range.first == 30);
    const auto missing = set.equal_range(35);
    check_bool("equal_range 未命中为空区间", missing.first == missing.second && *missing.first == 40);

    const fixed_set<int, 8>& const_ref = set;
    check_bool("const find 命中", const_ref.find(10) != const_ref.end() && *const_ref.find(10) == 10);
    check_size("const count", const_ref.count(20), 1);
    check_size("const lower_bound 解引用", *const_ref.lower_bound(30), 30);

    const fixed_multiset<int, 8> multi{ 1, 2, 2, 2, 3 };
    check_size("multiset count 重复键", multi.count(2), 3);
    check_size("multiset count 未命中", multi.count(9), 0);
    const auto dup_range = multi.equal_range(2);
    check_size(
        "multiset equal_range 长度",
        std::size_t(std::distance(dup_range.first, dup_range.second)),
        3
    );
    check_int(
        "multiset find 返回第一个相等元素",
        std::distance(multi.begin(), multi.find(2)),
        1
    );
    check_int("multiset lower_bound", *multi.lower_bound(2), 2);
    check_int("multiset upper_bound 越过重复段", *multi.upper_bound(2), 3);
}

void test_erase()
{
    section("4. erase（迭代器 / 区间 / 键；multiset 的 erase(key) 计数）");
    fixed_set<int, 8> set{ 1, 2, 3, 4, 5 };
    auto position = set.erase(set.find(3));
    check_size("erase(iterator) 后 size()", set.size(), 4);
    check_int("erase(iterator) 返回后继", *position, 4);
    check_values("erase(iterator) 后内容", set, { 1, 2, 4, 5 });

    fixed_set<int, 8> root{ 2, 1, 3, 4 };
    check_size("erase(根，双孩子) 返回 1", root.erase(2), 1);
    check_values("erase(根，双孩子) 后中序", root, { 1, 3, 4 });

    fixed_set<int, 8> single{ 7 };
    single.erase(single.begin());
    check_bool("erase 唯一节点后为空", single.empty() && single.begin() == single.end());
    check_bool("空容器 erase 后仍可插入", single.insert(1).second && single.size() == 1);

    auto stop = set.begin();
    ++stop;
    ++stop;
    set.erase(set.begin(), stop);
    check_values("erase(first, last) 后内容", set, { 4, 5 });

    fixed_set<int, 8> keyed{ 10, 20, 30 };
    check_size("set erase(key) 命中返回 1", keyed.erase(20), 1);
    check_size("set erase(key) 未命中返回 0", keyed.erase(99), 0);
    check_values("set erase(key) 后内容", keyed, { 10, 30 });

    fixed_multiset<int, 8> multi{ 1, 2, 2, 2, 3, 4 };
    check_size("multiset erase(key) 返回计数", multi.erase(2), 3);
    check_values("multiset erase(key) 删除全部相等键", multi, { 1, 3, 4 });
    check_size("multiset erase(key) 未命中返回 0", multi.erase(9), 0);

    fixed_multiset<int, 8> dup{ 5, 5, 5 };
    auto one = dup.find(5);
    dup.erase(one);
    check_size("multiset erase(iterator) 只删一个", dup.size(), 2);
    check_values("multiset erase(iterator) 保留重复", dup, { 5, 5 });

    fixed_set<int, 8> cleared{ 1, 2, 3 };
    cleared.clear();
    check_bool("clear 后 empty()", cleared.empty() && cleared.size() == 0);
    check_bool("clear 后可再次插入", cleared.insert(4).second && cleared.size() == 1);
    check_bool("clear 后 begin() == end()", cleared.size() == 1 && ++cleared.begin() == cleared.end());
}

void test_copy_move_swap()
{
    section("5. 拷贝 / 移动 / 交换 / 比较");
    const fixed_set<int, 8> a{ 1, 2, 3 };
    const fixed_set<int, 8> b{ 3, 2, 1 };
    const fixed_set<int, 8> c{ 1, 2, 4 };
    check_bool("operator== 序列相等", a == b);
    check_bool("operator!= 元素不同", a != c);
    check_bool("operator!= size 不同", a != fixed_set<int, 8>{ 1, 2 });
    check_bool("operator< 字典序", a < c && !(c < a) && a < fixed_set<int, 8>{ 1, 2, 3, 4 });
    check_bool("operator<=> 词典序比较", (a <=> b) == 0 && (a <=> c) < 0);

    fixed_set<int, 8> copy{ a };
    check_values("拷贝构造", copy, { 1, 2, 3 });
    fixed_set<int, 8> assigned;
    assigned = a;
    check_values("拷贝赋值", assigned, { 1, 2, 3 });

    fixed_set<int, 8> moved{ std::move(copy) };
    check_values("移动构造", moved, { 1, 2, 3 });
    check_bool("移动构造后源为空", copy.empty());
    fixed_set<int, 8> move_assigned{ 9 };
    move_assigned = std::move(moved);
    check_values("移动赋值", move_assigned, { 1, 2, 3 });
    check_bool("移动赋值后源为空", moved.empty());

    fixed_set<int, 8> lhs{ 1, 2 };
    fixed_set<int, 8> rhs{ 3, 4, 5 };
    lhs.swap(rhs);
    check_values("swap 本侧得到对方内容", lhs, { 3, 4, 5 });
    check_values("swap 对方得到本侧内容", rhs, { 1, 2 });
    using std::swap;
    swap(lhs, rhs);
    check_values("ADL swap 还原本侧", lhs, { 1, 2 });
    check_values("ADL swap 还原对方", rhs, { 3, 4, 5 });

    fixed_set<int, 8> empty_side;
    fixed_set<int, 8> filled{ 7, 8 };
    empty_side.swap(filled);
    check_bool("swap 空与非空", empty_side.size() == 2 && filled.empty());

    const fixed_multiset<int, 8> multi_a{ 1, 2, 2, 3 };
    const fixed_multiset<int, 8> multi_b{ 1, 2, 2, 3 };
    check_bool("multiset operator==", multi_a == multi_b);
    check_bool("multiset operator!=", multi_a != fixed_multiset<int, 8>{ 1, 2, 3 });
}

void test_custom_compare()
{
    section("6. 自定义 Compare（降序）");
    const desc_set set{ 3, 1, 4, 1, 5, 9, 2, 6 };
    check_size("降序 set 去重 size()", set.size(), 7);
    check_values("降序 set 遍历", set, { 9, 6, 5, 4, 3, 2, 1 });
    check_bool("降序 set find 命中", set.find(5) != set.end() && *set.find(5) == 5);
    check_int("降序 set upper_bound(4)", *set.upper_bound(4), 3);
    check_bool("key_comp 为降序", set.key_comp()(9, 1) && !set.key_comp()(1, 9));
    check_bool("value_comp 与 key_comp 一致", set.value_comp()(9, 1) && !set.value_comp()(1, 9));

    desc_multiset multi{ 2, 3, 2 };
    check_values("降序 multiset 重复键相邻", multi, { 3, 2, 2 });
    check_size("降序 multiset erase(key) 计数", multi.erase(2), 2);

    const desc_set explicit_comp(descending_compare{});
    check_bool("带 Compare 的构造为空", explicit_comp.empty());
    desc_set rebuilt{ 1, 2, 3 };
    desc_set other(descending_compare{});
    other = rebuilt;
    check_values("Compare 状态随拷贝赋值传递", other, { 3, 2, 1 });
}

void test_constexpr_cases()
{
    section("7. constexpr 用例（int + constexpr_compare）");
    check_bool("constexpr_set_ops() 返回 true", constexpr_set_ops());
    check_bool("constexpr_multiset_ops() 返回 true", constexpr_multiset_ops());
    check_bool("constexpr_set_copy_and_compare() 返回 true", constexpr_set_copy_and_compare());
    check_size("constexpr 结果 size()", make_constexpr_set().size(), 3);
    check_values("constexpr 结果内容", make_constexpr_set(), { 10, 20, 30 });
}

void test_contract_decorations()
{
    section("8. 契约装饰：满容量 / 外来迭代器为 assert + UB");
    check_bool("iterator 是 bidirectional_iterator", std::bidirectional_iterator<int_set::iterator>);
    check_bool("const_iterator 是 bidirectional_iterator", std::bidirectional_iterator<int_set::const_iterator>);
    check_bool(
        "iterator 可隐式转为 const_iterator",
        std::convertible_to<int_set::iterator, int_set::const_iterator>
    );
    check_bool(
        "size / empty / capacity / max_size 为 noexcept",
        noexcept(std::declval<const int_set&>().size()) &&
        noexcept(std::declval<const int_set&>().empty()) &&
        noexcept(std::declval<const int_set&>().capacity()) &&
        noexcept(std::declval<const int_set&>().max_size())
    );
    check_bool("容量语义：capacity == max_size", int_set{}.capacity() == int_set{}.max_size());
    check_bool("节点池内联（sizeof 随容量增长）", sizeof(fixed_set<int, 16>) > sizeof(fixed_set<int, 8>));
    check_bool("iterator 与 const_iterator 不同型", !std::is_same_v<int_set::iterator, int_set::const_iterator>);
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_09_fixed_set: fixed_set / fixed_multiset 的 std::set 兼容接口、AVL 树与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(fixed_set<int, 4>) = %zu, sizeof(fixed_set<int, 16>) = %zu\n",
        sizeof(fixed_set<int, 4>), sizeof(fixed_set<int, 16>)
    );

    test_insert();
    test_iteration();
    test_lookup();
    test_erase();
    test_copy_move_swap();
    test_custom_compare();
    test_constexpr_cases();
    test_contract_decorations();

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
