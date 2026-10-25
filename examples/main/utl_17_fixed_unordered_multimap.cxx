// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_17_fixed_unordered_multimap —— 检验 kawaii::utl::fixed_unordered_multimap 的多值语义、equal_range / erase(key) 计数与 constexpr 支持
//
//   1. 同键多值（insert / emplace / size / count）
//   2. equal_range 遍历全部值
//   3. erase(key) 返回删除个数
//   4. 迭代与 it->second
//   5. 拷贝 / 移动 / 交换 / 比较
//   6. 桶信息
//   7. constexpr 用例

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_fixed_unordered_map.hxx"
#include "kawaii/utl/kawaii_utl_fixed_unordered_multimap.hxx"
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

struct constexpr_hash
{
    constexpr std::size_t operator()(int value) const noexcept
    {
        return static_cast<std::size_t>(value) * 2654435761u;
    }
};

template <
    typename K,
    typename V,
    std::size_t N,
    typename Hash = std::hash<K>,
    typename KeyEqual = std::equal_to<K>
> using fixed_map = utl::fixed_unordered_multimap<K, V, N, Hash, KeyEqual>;

namespace
{
using int_multimap    = fixed_map<int, int, 8>;
using hashed_multimap = utl::fixed_unordered_multimap<int, int, 8, constexpr_hash>;

constexpr auto make_constexpr_multimap() noexcept
{
    hashed_multimap map;
    map.insert(std::pair<const int, int>{ 1, 10 });
    map.insert(std::pair<const int, int>{ 1, 11 });
    map.insert(std::pair<const int, int>{ 2, 20 });
    return map;
}

constexpr bool constexpr_multimap_ops() noexcept
{
    hashed_multimap map;
    map.insert(std::pair<const int, int>{ 1, 10 });
    map.insert(std::pair<const int, int>{ 1, 11 });
    map.insert(std::pair<const int, int>{ 2, 20 });
    if (map.size() != 3 || map.count(1) != 2)
        return false;
    const auto range = map.equal_range(1);
    if (std::distance(range.first, range.second) != 2)
        return false;
    int sum = 0;
    for (auto it = range.first; it != range.second; ++it)
        sum += it->second;
    if (sum != 21)
        return false;
    if (map.erase(1) != 2 || map.contains(1) || map.size() != 1)
        return false;
    map.clear();
    return map.empty() && map.begin() == map.end();
}

constexpr bool constexpr_multimap_copy_and_compare() noexcept
{
    const hashed_multimap a{ { 1, 10 }, { 1, 11 }, { 2, 20 } };
    const hashed_multimap b{ { 2, 20 }, { 1, 11 }, { 1, 10 } };
    const hashed_multimap c{ { 1, 10 }, { 1, 11 }, { 2, 21 } };
    if (!(a == b) || a == c || !(a != c))
        return false;
    hashed_multimap d{ a };
    if (!(d == a))
        return false;
    hashed_multimap e{ std::move(d) };
    if (!(e == a) || !d.empty())
        return false;
    hashed_multimap f;
    f.insert(std::pair<const int, int>{ 9, 90 });
    e.swap(f);
    if (e.size() != 1 || e.find(9) == e.end() || e.find(9)->second != 90)
        return false;
    if (f.size() != 3 || f.count(1) != 2)
        return false;
    return true;
}

static_assert(std::is_same_v<int_multimap::key_type, int>);
static_assert(std::is_same_v<int_multimap::mapped_type, int>);
static_assert(std::is_same_v<int_multimap::value_type, std::pair<const int, int>>);
static_assert(std::is_same_v<int_multimap::size_type, std::size_t>);
static_assert(std::is_same_v<int_multimap::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<int_multimap::reference, std::pair<const int, int>&>);
static_assert(std::is_same_v<int_multimap::hasher, std::hash<int>>);
static_assert(std::is_same_v<int_multimap::key_equal, std::equal_to<int>>);
static_assert(std::forward_iterator<int_multimap::iterator>);
static_assert(std::forward_iterator<int_multimap::const_iterator>);
static_assert(std::convertible_to<int_multimap::iterator, int_multimap::const_iterator>);
static_assert(
    std::is_same_v<
        decltype(std::declval<int_multimap&>().insert(std::declval<std::pair<const int, int>>())),
        int_multimap::iterator
    >
);
static_assert(std::is_nothrow_default_constructible_v<int_multimap>);
static_assert(std::is_nothrow_move_constructible_v<int_multimap>);
static_assert(constexpr_multimap_ops());
static_assert(constexpr_multimap_copy_and_compare());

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
    std::sort(entries.begin(), entries.end());
    return entries;
}

template <typename Map>
void check_map(const char* label, const Map& map, std::initializer_list<std::pair<int, int>> want)
{
    const std::vector<std::pair<int, int>> got = collect(map);
    std::vector<std::pair<int, int>> expected(want.begin(), want.end());
    std::sort(expected.begin(), expected.end());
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

void test_multi_insert()
{
    section("1. 同键多值（insert / emplace / size / count）");
    int_multimap map;
    map.insert(std::pair<const int, int>{ 1, 10 });
    map.insert(std::pair<const int, int>{ 1, 11 });
    map.insert(std::pair<const int, int>{ 2, 20 });
    check_size("同键多值 size()", map.size(), 3);
    check_size("count(1) > 1", map.count(1), 2);
    check_size("count(2)", map.count(2), 1);
    check_size("count 未命中", map.count(9), 0);

    const auto emplaced = map.emplace(1, 12);
    check_int("emplace 同键再插入", emplaced->second, 12);
    check_size("emplace 后 count(1)", map.count(1), 3);

    map.insert({ { 3, 30 }, { 3, 31 } });
    check_size("insert(initializer_list) 同键", map.count(3), 2);
    check_size("全部插入后 size()", map.size(), 6);
    const int_multimap& const_ref = map;
    check_size("const count(1)", const_ref.count(1), 3);
    check_bool("const contains", const_ref.contains(2) && !const_ref.contains(4));
}

void test_equal_range()
{
    section("2. equal_range 遍历全部值");
    int_multimap map;
    map.insert({ { 1, 10 }, { 1, 11 }, { 1, 12 }, { 2, 20 } });
    const auto range = map.equal_range(1);
    check_size(
        "equal_range 长度等于 count",
        std::size_t(std::distance(range.first, range.second)),
        map.count(1)
    );
    int sum = 0;
    bool keys_ok = true;
    for (auto it = range.first; it != range.second; ++it)
    {
        sum += it->second;
        if (it->first != 1) keys_ok = false;
    }
    check_int("equal_range 值求和", sum, 33);
    check_bool("equal_range 全部为等键", keys_ok);
    check_bool("equal_range 之后不再有等键", range.second == map.end() || range.second->first != 1);
    const auto missing = map.equal_range(9);
    check_bool("equal_range 未命中为空区间", missing.first == map.end() && missing.second == map.end());

    const int_multimap& const_ref = map;
    const auto const_range = const_ref.equal_range(1);
    check_size("const equal_range 长度", std::size_t(std::distance(const_range.first, const_range.second)), 3);
}

void test_erase_key()
{
    section("3. erase(key) 返回删除个数");
    int_multimap map;
    map.insert({ { 1, 10 }, { 1, 11 }, { 2, 20 }, { 1, 12 }, { 3, 30 } });
    check_size("erase(key) 返回等键个数", map.erase(1), 3);
    check_size("erase(key) 后 size()", map.size(), 2);
    check_size("erase(key) 未命中返回 0", map.erase(9), 0);
    check_bool("erase(key) 后不含该键", !map.contains(1));

    map.insert(std::pair<const int, int>{ 1, 13 });
    check_size("erase 后可再插入同键", map.count(1), 1);

    auto position = map.erase(map.find(2));
    check_size("erase(iterator) 只删一个", map.size(), 2);
    check_bool("erase(iterator) 返回有效迭代器", position == map.end() || map.contains(position->first));

    map.clear();
    check_bool("clear 后 empty()", map.empty() && map.size() == 0);
}

void test_iteration()
{
    section("4. 迭代与 it->second");
    int_multimap map;
    map.insert({ { 1, 10 }, { 2, 20 }, { 1, 11 } });
    int key_sum = 0;
    int value_sum = 0;
    std::size_t count = 0;
    for (auto it = map.begin(); it != map.end(); ++it)
    {
        key_sum += it->first;
        value_sum += it->second;
        ++count;
    }
    check_int("it->first 求和", key_sum, 4);
    check_int("it->second 求和", value_sum, 41);
    check_size("迭代计数", count, 3);
    check_bool(
        "operator* 返回 value_type&",
        std::is_same_v<decltype(*map.begin()), std::pair<const int, int>&>
    );

    int sum = 0;
    for (const auto& entry : map)
        sum += entry.second;
    check_int("范围 for 的 second 求和", sum, 41);
    check_size("std::distance", std::size_t(std::distance(map.begin(), map.end())), 3);

    const int_multimap& const_ref = map;
    check_size("const 迭代", std::size_t(std::distance(const_ref.begin(), const_ref.end())), 3);
    check_bool("const cbegin 可解引用", const_ref.cbegin()->second > 0);
    check_bool("find 命中", map.find(2) != map.end() && map.find(2)->second == 20);
}

void test_copy_move_swap()
{
    section("5. 拷贝 / 移动 / 交换 / 比较");
    int_multimap a;
    a.insert({ { 1, 10 }, { 1, 11 }, { 2, 20 } });
    int_multimap b;
    b.insert({ { 2, 20 }, { 1, 11 }, { 1, 10 } });
    int_multimap c;
    c.insert({ { 1, 10 }, { 1, 12 }, { 2, 20 } });
    check_bool("operator== 无序等价（含重数）", a == b);
    check_bool("operator!= 值不同", a != c);
    check_bool("operator!= size 不同", a != int_multimap{ { 1, 10 } });

    int_multimap copy{ a };
    check_map("拷贝构造", copy, { { 1, 10 }, { 1, 11 }, { 2, 20 } });
    int_multimap assigned;
    assigned = a;
    check_bool("拷贝赋值", assigned == a);

    int_multimap moved{ std::move(copy) };
    check_bool("移动构造", moved == a);
    check_bool("移动构造后源为空", copy.empty());
    int_multimap move_assigned;
    move_assigned = std::move(moved);
    check_bool("移动赋值", move_assigned == a);
    check_bool("移动赋值后源为空", moved.empty());

    int_multimap lhs;
    lhs.insert(std::pair<const int, int>{ 9, 90 });
    lhs.swap(b);
    check_bool("swap 本侧得到对方内容", lhs == a);
    check_bool("swap 对方得到本侧内容", b.size() == 1 && b.contains(9));
    using std::swap;
    swap(lhs, b);
    check_bool("ADL swap 还原本侧", lhs.size() == 1 && lhs.contains(9));
    check_bool("ADL swap 还原对方", b == a);
}

void test_buckets()
{
    section("6. 桶信息");
    fixed_map<int, int, 16> map;
    map.insert({ { 1, 10 }, { 2, 20 }, { 1, 11 } });
    check_size("bucket_count == capacity", map.bucket_count(), 16);
    check_bool("bucket(key) 在范围内", map.bucket(1) < map.bucket_count());
    check_bool("load_factor == size / capacity", map.load_factor() == 3.0f / 16.0f);
    check_bool("max_load_factor 固定为 1.0", map.max_load_factor() == 1.0f);
    check_bool("hash_function 可用", map.hash_function()(1) == std::hash<int>{}(1));
    check_bool("key_eq 可用", map.key_eq()(1, 1) && !map.key_eq()(1, 2));
    fixed_map<int, int, 4> none;
    check_bool("空容器 begin() == end()", none.begin() == none.end());
    check_bool("空容器 load_factor 为 0", none.load_factor() == 0.0f);
}

void test_constexpr_cases()
{
    section("7. constexpr 用例（int + 自定义 constexpr_hash）");
    check_bool("constexpr_multimap_ops() 返回 true", constexpr_multimap_ops());
    check_bool("constexpr_multimap_copy_and_compare() 返回 true", constexpr_multimap_copy_and_compare());
    check_size("constexpr 结果 size()", make_constexpr_multimap().size(), 3);
    check_map("constexpr 结果内容", make_constexpr_multimap(), { { 1, 10 }, { 1, 11 }, { 2, 20 } });
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_17_fixed_unordered_multimap: fixed_unordered_multimap 的多值语义、equal_range / erase(key) 计数与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(fixed_unordered_multimap<int, int, 4>) = %zu, sizeof(fixed_unordered_multimap<int, int, 16>) = %zu\n",
        sizeof(fixed_map<int, int, 4>), sizeof(fixed_map<int, int, 16>)
    );

    test_multi_insert();
    test_equal_range();
    test_erase_key();
    test_iteration();
    test_copy_move_swap();
    test_buckets();
    test_constexpr_cases();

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
