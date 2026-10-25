// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_10_fixed_map —— 检验 kawaii::utl::fixed_map / fixed_multimap 的 std::map / std::multimap 兼容接口、AVL 树与 constexpr 支持
//
//   1. operator[] / at（含越界抛异常）/ try_emplace / insert_or_assign
//   2. 有序遍历与 it->first / it->second
//   3. multimap 的重复键与 equal_range
//   4. erase / clear
//   5. 拷贝 / 移动 / 交换 / 比较
//   6. constexpr 用例（int + constexpr_compare）
//   7. 契约装饰：满容量 / 外来迭代器为 assert + UB

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_fixed_map.hxx"
#include "kawaii/utl/kawaii_utl_fixed_multimap.hxx"
#include <concepts>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

struct constexpr_compare
{
    constexpr bool operator()(int lhs, int rhs) const noexcept { return lhs < rhs; }
};

template <typename K, typename V, std::size_t N, typename Compare = std::less<K>>
using fixed_map = utl::fixed_map<K, V, N, Compare>;

template <typename K, typename V, std::size_t N, typename Compare = std::less<K>>
using fixed_multimap = utl::fixed_multimap<K, V, N, Compare>;

namespace
{
using int_map       = fixed_map<int, int, 8>;
using int_multimap  = fixed_multimap<int, int, 16>;
using expr_map      = utl::fixed_map<int, int, 8, constexpr_compare>;
using expr_multimap = utl::fixed_multimap<int, int, 8, constexpr_compare>;

constexpr auto make_constexpr_map() noexcept
{
    expr_map map;
    map[3] = 30;
    map[1] = 10;
    map[2] = 20;
    return map;
}

constexpr bool constexpr_map_ops() noexcept
{
    expr_map map;
    map[1] = 10;
    map[1] = 11;
    if (map.size() != 1 || map.at(1) != 11)
        return false;
    const int zero = map[2];
    if (zero != 0 || map.size() != 2 || map.at(2) != 0)
        return false;
    const auto inserted = map.try_emplace(3, 30);
    if (!inserted.second || inserted.first->second != 30 || map.size() != 3)
        return false;
    if (map.try_emplace(3, 99).second || map.at(3) != 30)
        return false;
    if (map.insert_or_assign(3, 33).second || map.at(3) != 33)
        return false;
    if (!map.insert_or_assign(4, 40).second || map.at(4) != 40)
        return false;
    if (!map.contains(4) || map.count(4) != 1 || map.count(9) != 0)
        return false;
    const auto range = map.equal_range(1);
    if (range.first == map.end() || range.first->second != 11)
        return false;
    if (map.erase(2) != 1 || map.contains(2))
        return false;
    map.clear();
    return map.empty();
}

constexpr bool constexpr_map_order() noexcept
{
    const expr_map map = make_constexpr_map();
    int expected = 1;
    for (auto it = map.begin(); it != map.end(); ++it)
    {
        if (it->first != expected || it->second != expected * 10)
            return false;
        ++expected;
    }
    return expected == 4 && map.begin()->first == 1;
}

constexpr bool constexpr_multimap_ops() noexcept
{
    expr_multimap multi;
    multi.insert(std::pair<const int, int>{ 1, 10 });
    multi.insert(std::pair<const int, int>{ 1, 11 });
    multi.insert(std::pair<const int, int>{ 2, 20 });
    if (multi.size() != 3 || multi.count(1) != 2 || multi.count(9) != 0)
        return false;
    const auto range = multi.equal_range(1);
    if (std::distance(range.first, range.second) != 2)
        return false;
    if (multi.erase(1) != 2 || multi.size() != 1)
        return false;
    return multi.contains(2);
}

constexpr bool constexpr_map_copy_and_compare() noexcept
{
    const expr_map a{ { 1, 10 }, { 2, 20 } };
    const expr_map b{ { 2, 20 }, { 1, 10 } };
    const expr_map c{ { 1, 10 }, { 2, 21 } };
    if (!(a == b) || a == c || !(a != c))
        return false;
    if (!(a < c) || (c < a))
        return false;
    expr_map d{ a };
    if (!(d == a))
        return false;
    expr_map e{ std::move(d) };
    if (!(e == a) || !d.empty())
        return false;
    expr_map f;
    f.try_emplace(9, 90);
    e.swap(f);
    if (e.size() != 1 || e.at(9) != 90 || f.size() != 2 || !f.contains(1))
        return false;
    return true;
}

static_assert(std::is_same_v<int_map::key_type, int>);
static_assert(std::is_same_v<int_map::mapped_type, int>);
static_assert(std::is_same_v<int_map::value_type, std::pair<const int, int>>);
static_assert(std::is_same_v<int_map::size_type, std::size_t>);
static_assert(std::is_same_v<int_map::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<int_map::reference, std::pair<const int, int>&>);
static_assert(std::is_same_v<int_map::const_reference, const std::pair<const int, int>&>);
static_assert(std::is_same_v<int_map::key_compare, std::less<int>>);
static_assert(std::bidirectional_iterator<int_map::iterator>);
static_assert(std::bidirectional_iterator<int_map::const_iterator>);
static_assert(std::convertible_to<int_map::iterator, int_map::const_iterator>);
static_assert(!std::is_same_v<int_map::iterator, int_map::const_iterator>);
static_assert(std::is_same_v<std::iterator_traits<int_map::iterator>::iterator_category, std::bidirectional_iterator_tag>);
static_assert(std::is_same_v<std::iterator_traits<int_map::iterator>::value_type, std::pair<const int, int>>);
static_assert(std::is_nothrow_default_constructible_v<int_map>);
static_assert(!std::is_trivially_copyable_v<int_map>);
static_assert(std::is_nothrow_move_constructible_v<int_map> && std::is_nothrow_move_assignable_v<int_map>);
static_assert(noexcept(std::declval<int_map&>().swap(std::declval<int_map&>())));
static_assert(constexpr_map_ops());
static_assert(constexpr_map_order());
static_assert(constexpr_multimap_ops());
static_assert(constexpr_map_copy_and_compare());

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

void print_pairs(const std::vector<std::pair<int, int>>& entries)
{
    printf("{");
    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        if (i != 0) printf(", ");
        printf("%d: %d", entries[i].first, entries[i].second);
    }
    printf("}");
}

template <typename Map>
std::vector<std::pair<int, int>> collect(const Map& map)
{
    std::vector<std::pair<int, int>> entries;
    for (const auto& entry : map)
        entries.emplace_back(entry.first, entry.second);
    return entries;
}

template <typename Map>
void check_map(const char* label, const Map& map, std::initializer_list<std::pair<int, int>> want)
{
    const std::vector<std::pair<int, int>> got = collect(map);
    const std::vector<std::pair<int, int>> expected(want.begin(), want.end());
    record(got == expected, label);
    printf("got ");
    print_pairs(got);
    printf(" want ");
    print_pairs(expected);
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

void test_access()
{
    section("1. operator[] / at / try_emplace / insert_or_assign");
    fixed_map<int, int, 8> map;
    map[1] = 10;
    check_size("operator[] 插入后 size()", map.size(), 1);
    map[1] = 11;
    check_int("operator[] 覆盖已有键", map.at(1), 11);
    check_size("operator[] 覆盖不增长", map.size(), 1);
    map[2];
    check_int("operator[] 默认插入 0", map.at(2), 0);

    const auto inserted = map.try_emplace(3, 30);
    check_bool("try_emplace 返回 true 与迭代器", inserted.second && inserted.first->second == 30);
    check_bool("try_emplace 重复返回 false", !map.try_emplace(3, 99).second);
    check_int("try_emplace 重复不覆盖", map.at(3), 30);

    const auto assigned = map.insert_or_assign(3, 33);
    check_bool("insert_or_assign 覆盖返回 false", !assigned.second);
    check_int("insert_or_assign 覆盖值", map.at(3), 33);
    const auto created = map.insert_or_assign(4, 40);
    check_bool("insert_or_assign 新建返回 true", created.second && created.first->second == 40);
    check_size("insert_or_assign 后 size()", map.size(), 4);

    const auto pair_inserted = map.insert(std::pair<const int, int>{ 5, 50 });
    check_bool("insert(value_type) 新建", pair_inserted.second && map.at(5) == 50);
    check_bool("insert 重复返回 false", !map.insert(std::pair<const int, int>{ 5, 55 }).second);
    check_int("insert 重复不覆盖", map.at(5), 50);

    map.insert({ { 6, 60 }, { 7, 61 } });
    check_size("insert(initializer_list)", map.size(), 7);
    check_map(
        "有序内容一致",
        map,
        { { 1, 11 }, { 2, 0 }, { 3, 33 }, { 4, 40 }, { 5, 50 }, { 6, 60 }, { 7, 61 } }
    );

    bool threw = false;
    try
    {
        (void)map.at(99);
    }
    catch (const std::out_of_range&)
    {
        threw = true;
    }
    check_bool("at 未命中抛 std::out_of_range", threw);
    check_int("at 命中", map.at(6), 60);
    check_int("const at 命中", static_cast<const fixed_map<int, int, 8>&>(map).at(7), 61);
    check_bool("key_comp 为升序", map.key_comp()(1, 2) && !map.key_comp()(2, 1));
    check_bool(
        "value_comp 只比较键",
        map.value_comp()(std::pair<const int, int>{ 1, 99 }, std::pair<const int, int>{ 2, 0 }) &&
        !map.value_comp()(std::pair<const int, int>{ 2, 0 }, std::pair<const int, int>{ 1, 99 })
    );
}

void test_iteration()
{
    section("2. 有序遍历与 it->first / it->second");
    fixed_map<int, int, 8> map;
    map.insert({ { 3, 30 }, { 1, 10 }, { 2, 20 } });
    int key_sum = 0;
    int value_sum = 0;
    std::size_t count = 0;
    for (auto it = map.begin(); it != map.end(); ++it)
    {
        key_sum += it->first;
        value_sum += it->second;
        ++count;
    }
    check_int("it->first 求和", key_sum, 6);
    check_int("it->second 求和", value_sum, 60);
    check_size("迭代计数", count, 3);
    check_bool(
        "operator* 返回 value_type&",
        std::is_same_v<decltype(*map.begin()), std::pair<const int, int>&>
    );
    check_int("begin() 为最小键", map.begin()->first, 1);
    check_int("rbegin() 为最大键", map.rbegin()->first, 3);
    check_int("--end() 为最大键", (--map.end())->first, 3);
    check_map("升序键值", map, { { 1, 10 }, { 2, 20 }, { 3, 30 } });
    check_size("std::distance", std::size_t(std::distance(map.begin(), map.end())), 3);

    int sum = 0;
    for (const auto& item : map)
        sum += item.second;
    check_int("范围 for 的 second 求和", sum, 60);

    const fixed_map<int, int, 8>& const_ref = map;
    check_size("const 迭代", std::size_t(std::distance(const_ref.begin(), const_ref.end())), 3);
    check_bool("const cbegin 可解引用", const_ref.cbegin()->second > 0);
    check_bool("find 命中", map.find(2) != map.end() && map.find(2)->second == 20);
    check_bool("find 未命中", map.find(9) == map.end());
    check_size("count", map.count(3), 1);
    check_bool("lower_bound(2) 命中", map.lower_bound(2)->first == 2);
    check_bool("upper_bound(2) 为 3", map.upper_bound(2)->first == 3);
    const auto range = map.equal_range(2);
    check_bool("equal_range 单键区间", std::distance(range.first, range.second) == 1);
}

void test_multimap()
{
    section("3. multimap 的重复键与 equal_range");
    fixed_multimap<int, int, 16> multi;
    multi.insert(std::pair<const int, int>{ 1, 10 });
    multi.insert(std::pair<const int, int>{ 2, 20 });
    multi.insert(std::pair<const int, int>{ 1, 11 });
    multi.insert(std::pair<const int, int>{ 1, 12 });
    check_size("multimap 允许重复键 size()", multi.size(), 4);
    check_size("multimap count(1)", multi.count(1), 3);
    check_size("multimap count(2)", multi.count(2), 1);
    check_map("multimap 有序内容（等键按插入序）", multi, { { 1, 10 }, { 1, 11 }, { 1, 12 }, { 2, 20 } });

    const auto range = multi.equal_range(1);
    check_size("multimap equal_range 长度", std::size_t(std::distance(range.first, range.second)), 3);
    check_int("multimap equal_range 首元素", range.first->second, 10);
    int sum = 0;
    for (auto it = range.first; it != range.second; ++it)
        sum += it->second;
    check_int("multimap equal_range 求和", sum, 33);

    const auto emplaced = multi.emplace(3, 30);
    check_int("multimap emplace 返回 iterator", emplaced->second, 30);
    check_map(
        "multimap emplace 后内容",
        multi,
        { { 1, 10 }, { 1, 11 }, { 1, 12 }, { 2, 20 }, { 3, 30 } }
    );
    check_size("multimap erase(key) 计数", multi.erase(1), 3);
    check_map("multimap erase(key) 后内容", multi, { { 2, 20 }, { 3, 30 } });
}

void test_erase_and_clear()
{
    section("4. erase / clear");
    fixed_map<int, int, 8> map;
    map.insert({ { 1, 10 }, { 2, 20 }, { 3, 30 }, { 4, 40 } });
    check_size("erase(key) 命中返回 1", map.erase(2), 1);
    check_size("erase(key) 未命中返回 0", map.erase(99), 0);
    check_bool("erase(key) 后 contains", !map.contains(2) && map.contains(3));

    auto position = map.erase(map.find(3));
    check_size("erase(iterator) 后 size()", map.size(), 2);
    check_int("erase(iterator) 返回后继", position->first, 4);

    auto stop = map.begin();
    ++stop;
    map.erase(map.begin(), stop);
    check_size("erase(first, last) 后 size()", map.size(), 1);
    check_bool("erase(first, last) 后剩余末元素", map.begin()->first == 4);

    map.clear();
    check_bool("clear 后 empty()", map.empty() && map.size() == 0);
    check_bool("clear 后可再次插入", map.try_emplace(5, 50).second && map.at(5) == 50);

    fixed_map<int, int, 8> single;
    single.try_emplace(1, 10);
    single.erase(single.begin());
    check_bool("erase 唯一节点后为空", single.empty() && single.begin() == single.end());
}

void test_copy_move_swap()
{
    section("5. 拷贝 / 移动 / 交换 / 比较");
    fixed_map<int, int, 8> a;
    a.insert({ { 1, 10 }, { 2, 20 } });
    fixed_map<int, int, 8> b;
    b.insert({ { 2, 20 }, { 1, 10 } });
    fixed_map<int, int, 8> c;
    c.insert({ { 1, 10 }, { 2, 21 } });
    check_bool("operator== 序列相等", a == b);
    check_bool("operator!= 值不同", a != c);
    check_bool("operator!= size 不同", a != fixed_map<int, int, 8>{ { 1, 10 } });
    check_bool("operator< 字典序", a < c && !(c < a));
    check_bool("operator<=> 词典序比较", (a <=> b) == 0 && (a <=> c) < 0);

    fixed_map<int, int, 8> copy{ a };
    check_map("拷贝构造", copy, { { 1, 10 }, { 2, 20 } });
    fixed_map<int, int, 8> assigned;
    assigned = a;
    check_bool("拷贝赋值", assigned == a);

    fixed_map<int, int, 8> moved{ std::move(copy) };
    check_bool("移动构造", moved == a);
    check_bool("移动构造后源为空", copy.empty());
    fixed_map<int, int, 8> move_assigned;
    move_assigned = std::move(moved);
    check_bool("移动赋值", move_assigned == a);
    check_bool("移动赋值后源为空", moved.empty());

    fixed_map<int, int, 8> lhs;
    lhs.try_emplace(9, 90);
    lhs.swap(b);
    check_bool("swap 本侧得到对方内容", lhs == a);
    check_bool("swap 对方得到本侧内容", b.size() == 1 && b.at(9) == 90);
    using std::swap;
    swap(lhs, b);
    check_bool("ADL swap 还原本侧", lhs.size() == 1 && lhs.at(9) == 90);
    check_bool("ADL swap 还原对方", b == a);

    fixed_map<int, int, 8> empty_side;
    fixed_map<int, int, 8> filled;
    filled.try_emplace(7, 70);
    empty_side.swap(filled);
    check_bool("swap 空与非空", empty_side.size() == 1 && filled.empty());

    const int_multimap multi_a{ { 1, 10 }, { 1, 11 } };
    const int_multimap multi_b{ { 1, 10 }, { 1, 11 } };
    check_bool("multimap operator==", multi_a == multi_b);
    check_bool("multimap operator!=", multi_a != int_multimap{ { 1, 10 } });
}

void test_constexpr_cases()
{
    section("6. constexpr 用例（int + constexpr_compare）");
    check_bool("constexpr_map_ops() 返回 true", constexpr_map_ops());
    check_bool("constexpr_map_order() 返回 true", constexpr_map_order());
    check_bool("constexpr_multimap_ops() 返回 true", constexpr_multimap_ops());
    check_bool("constexpr_map_copy_and_compare() 返回 true", constexpr_map_copy_and_compare());
    check_size("constexpr 结果 size()", make_constexpr_map().size(), 3);
    check_map("constexpr 结果内容", make_constexpr_map(), { { 1, 10 }, { 2, 20 }, { 3, 30 } });
}

void test_contract_decorations()
{
    section("7. 契约装饰：满容量 / 外来迭代器为 assert + UB");
    check_bool("iterator 是 bidirectional_iterator", std::bidirectional_iterator<int_map::iterator>);
    check_bool("const_iterator 是 bidirectional_iterator", std::bidirectional_iterator<int_map::const_iterator>);
    check_bool(
        "iterator 可隐式转为 const_iterator",
        std::convertible_to<int_map::iterator, int_map::const_iterator>
    );
    check_bool(
        "value_type 是 pair<const Key, T>",
        std::is_same_v<int_map::value_type, std::pair<const int, int>>
    );
    check_bool(
        "size / empty / capacity / max_size 为 noexcept",
        noexcept(std::declval<const int_map&>().size()) &&
        noexcept(std::declval<const int_map&>().empty()) &&
        noexcept(std::declval<const int_map&>().capacity()) &&
        noexcept(std::declval<const int_map&>().max_size())
    );
    check_bool("容量语义：capacity == max_size", int_map{}.capacity() == int_map{}.max_size());
    check_bool(
        "节点池内联（sizeof 随容量增长）",
        sizeof(fixed_map<int, int, 16>) > sizeof(fixed_map<int, int, 8>)
    );
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_10_fixed_map: fixed_map / fixed_multimap 的 std::map 兼容接口、AVL 树与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(fixed_map<int, int, 4>) = %zu, sizeof(fixed_map<int, int, 16>) = %zu\n",
        sizeof(fixed_map<int, int, 4>), sizeof(fixed_map<int, int, 16>)
    );

    test_access();
    test_iteration();
    test_multimap();
    test_erase_and_clear();
    test_copy_move_swap();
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
