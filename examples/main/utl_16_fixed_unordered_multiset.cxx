// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_16_fixed_unordered_multiset —— 检验 kawaii::utl::fixed_unordered_multiset 的 multi 语义、equal_range / erase(key) 计数与 constexpr 支持
//
//   1. 同键多次插入（size 增长、count(key) > 1）
//   2. equal_range 返回全部等键元素
//   3. erase(key) 返回删除个数
//   4. find / contains / 桶信息
//   5. 拷贝 / 移动 / 交换 / 比较
//   6. constexpr 用例（int + 自定义 constexpr_hash）

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_fixed_unordered_set.hxx"
#include "kawaii/utl/kawaii_utl_fixed_unordered_multiset.hxx"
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

struct colliding_hash
{
    constexpr std::size_t operator()(int value) const noexcept
    {
        return static_cast<std::size_t>(value) % 3;
    }
};

template <
    typename T,
    std::size_t N,
    typename Hash = std::hash<T>,
    typename KeyEqual = std::equal_to<T>
> using fixed_multiset = utl::fixed_unordered_multiset<T, N, Hash, KeyEqual>;

namespace
{
using int_multiset    = fixed_multiset<int, 8>;
using hashed_multiset = utl::fixed_unordered_multiset<int, 8, constexpr_hash>;

constexpr auto make_constexpr_multiset() noexcept
{
    hashed_multiset set;
    set.insert(30);
    set.insert(30);
    set.insert(10);
    return set;
}

constexpr bool constexpr_multiset_ops() noexcept
{
    hashed_multiset set;
    for (int i = 0; i < 3; ++i)
        set.insert(5);
    if (set.size() != 3 || set.count(5) != 3)
        return false;
    const auto range = set.equal_range(5);
    if (std::distance(range.first, range.second) != 3)
        return false;
    if (set.erase(5) != 3 || !set.empty())
        return false;
    set.insert(1);
    set.insert(1);
    set.insert(2);
    if (set.size() != 3 || set.count(1) != 2 || set.count(2) != 1)
        return false;
    int sum = 0;
    for (int value : set)
        sum += value;
    if (sum != 4)
        return false;
    if (set.erase(1) != 2 || set.size() != 1 || set.contains(1))
        return false;
    set.clear();
    return set.empty() && set.begin() == set.end();
}

constexpr bool constexpr_multiset_copy_and_compare() noexcept
{
    const hashed_multiset a{ 1, 1, 2 };
    const hashed_multiset b{ 2, 1, 1 };
    const hashed_multiset c{ 1, 2, 2 };
    if (!(a == b) || a == c || !(a != c))
        return false;
    hashed_multiset d{ a };
    if (!(d == a))
        return false;
    hashed_multiset e{ std::move(d) };
    if (!(e == a) || !d.empty())
        return false;
    hashed_multiset f;
    f.insert(9);
    e.swap(f);
    if (e.size() != 1 || !e.contains(9) || f.size() != 3 || f.count(1) != 2)
        return false;
    return true;
}

static_assert(std::is_same_v<int_multiset::key_type, int>);
static_assert(std::is_same_v<int_multiset::value_type, int>);
static_assert(std::is_same_v<int_multiset::size_type, std::size_t>);
static_assert(std::is_same_v<int_multiset::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<int_multiset::reference, int&>);
static_assert(std::is_same_v<int_multiset::const_reference, const int&>);
static_assert(std::is_same_v<int_multiset::hasher, std::hash<int>>);
static_assert(std::is_same_v<int_multiset::key_equal, std::equal_to<int>>);
static_assert(std::forward_iterator<int_multiset::iterator>);
static_assert(std::forward_iterator<int_multiset::const_iterator>);
static_assert(std::convertible_to<int_multiset::iterator, int_multiset::const_iterator>);
static_assert(
    std::is_same_v<
        decltype(std::declval<int_multiset&>().insert(0)),
        int_multiset::iterator
    >
);
static_assert(std::is_nothrow_default_constructible_v<int_multiset>);
static_assert(std::is_nothrow_move_constructible_v<int_multiset>);
static_assert(constexpr_multiset_ops());
static_assert(constexpr_multiset_copy_and_compare());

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

template <typename Multiset>
std::vector<int> collect(const Multiset& multiset)
{
    std::vector<int> values;
    for (int value : multiset)
        values.push_back(value);
    std::sort(values.begin(), values.end());
    return values;
}

template <typename Multiset>
void check_multiset(const char* label, const Multiset& multiset, std::initializer_list<int> want)
{
    const std::vector<int> got = collect(multiset);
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

void test_repeated_insert()
{
    section("1. 同键多次插入（size 增长、count(key) > 1）");
    int_multiset set;
    const auto first = set.insert(7);
    check_bool("insert 同键首次返回有效迭代器", *first == 7);
    set.insert(7);
    set.insert(7);
    check_size("同键三次插入后 size()", set.size(), 3);
    check_size("count(7) > 1", set.count(7), 3);
    set.insert(5);
    set.insert(7);
    check_size("再次插入同键 size()", set.size(), 5);
    check_size("count(7) 继续增长", set.count(7), 4);
    check_multiset("插入内容（含重复）", set, { 5, 7, 7, 7, 7 });
    const int_multiset& const_ref = set;
    check_size("const count", const_ref.count(7), 4);
    check_bool("const contains", const_ref.contains(5) && !const_ref.contains(9));
}

void test_equal_range()
{
    section("2. equal_range 返回全部等键元素");
    int_multiset set{ 2, 1, 2, 3, 2 };
    const auto range = set.equal_range(2);
    check_size(
        "equal_range 长度等于 count",
        std::size_t(std::distance(range.first, range.second)),
        set.count(2)
    );
    int sum = 0;
    bool all_equal = true;
    for (auto it = range.first; it != range.second; ++it)
    {
        sum += *it;
        if (*it != 2) all_equal = false;
    }
    check_int("equal_range 求和", sum, 6);
    check_bool("equal_range 全部为等键", all_equal);
    check_bool("equal_range 之后不再有等键", range.second == set.end() || *range.second != 2);
    const auto missing = set.equal_range(9);
    check_bool("equal_range 未命中为空区间", missing.first == set.end() && missing.second == set.end());
}

void test_erase_key()
{
    section("3. erase(key) 返回删除个数");
    int_multiset set{ 1, 2, 2, 3, 2, 4 };
    check_size("erase(key) 返回等键个数", set.erase(2), 3);
    check_size("erase(key) 后 size()", set.size(), 3);
    check_size("erase(key) 未命中返回 0", set.erase(9), 0);
    check_multiset("erase(key) 后其余元素", set, { 1, 3, 4 });
    check_size("erase(key) 后 count 为 0", set.count(2), 0);
    set.insert(3);
    check_size("erase 后可再插入同键", set.count(3), 2);
    check_size("再次 erase(key)", set.erase(3), 2);

    fixed_multiset<int, 8, colliding_hash> chained;
    chained.insert(1);
    chained.insert(4);
    chained.insert(7);
    chained.insert(4);
    check_size("同桶链 size()", chained.size(), 4);
    check_size("同桶链 count(4)", chained.count(4), 2);
    check_size("同桶链 erase(4)", chained.erase(4), 2);
    check_bool("同桶链删除后其余键仍可达", chained.contains(1) && chained.contains(7));
}

void test_lookup_and_buckets()
{
    section("4. find / contains / 桶信息");
    int_multiset set{ 3, 3, 1, 2 };
    const auto found = set.find(3);
    check_bool("find 命中", found != set.end() && *found == 3);
    check_bool("find 未命中返回 end()", set.find(9) == set.end());
    check_size("bucket_count == capacity", set.bucket_count(), 8);
    check_bool("bucket(key) 在范围内", set.bucket(3) < set.bucket_count());
    check_bool("load_factor == size / capacity", set.load_factor() == 4.0f / 8.0f);
    check_bool("max_load_factor 固定为 1.0", set.max_load_factor() == 1.0f);
    check_bool("hash_function 可用", set.hash_function()(3) == std::hash<int>{}(3));
    check_bool("key_eq 可用", set.key_eq()(3, 3) && !set.key_eq()(3, 4));
    check_size("迭代遍历计数", std::size_t(std::distance(set.begin(), set.end())), set.size());
    fixed_multiset<int, 8> none;
    check_bool("空容器 begin() == end()", none.begin() == none.end());
    check_size("空容器 count 为 0", none.count(1), 0);
}

void test_copy_move_swap()
{
    section("5. 拷贝 / 移动 / 交换 / 比较");
    const int_multiset a{ 1, 1, 2 };
    const int_multiset b{ 2, 1, 1 };
    const int_multiset c{ 1, 2, 2 };
    check_bool("operator== 无序等价（含重数）", a == b);
    check_bool("operator!= 重数不同", a != c);
    check_bool("operator!= size 不同", a != int_multiset{ 1, 2 });

    int_multiset copy{ a };
    check_multiset("拷贝构造保留重复", copy, { 1, 1, 2 });
    int_multiset assigned;
    assigned = a;
    check_multiset("拷贝赋值保留重复", assigned, { 1, 1, 2 });

    int_multiset moved{ std::move(copy) };
    check_multiset("移动构造", moved, { 1, 1, 2 });
    check_bool("移动构造后源为空", copy.empty());
    int_multiset move_assigned{ 9 };
    move_assigned = std::move(moved);
    check_multiset("移动赋值", move_assigned, { 1, 1, 2 });
    check_bool("移动赋值后源为空", moved.empty());

    int_multiset lhs{ 1, 1 };
    int_multiset rhs{ 2, 2, 3 };
    lhs.swap(rhs);
    check_multiset("swap 本侧得到对方内容", lhs, { 2, 2, 3 });
    check_multiset("swap 对方得到本侧内容", rhs, { 1, 1 });
    using std::swap;
    swap(lhs, rhs);
    check_multiset("ADL swap 还原本侧", lhs, { 1, 1 });
    check_multiset("ADL swap 还原对方", rhs, { 2, 2, 3 });
}

void test_constexpr_cases()
{
    section("6. constexpr 用例（int + 自定义 constexpr_hash）");
    check_bool("constexpr_multiset_ops() 返回 true", constexpr_multiset_ops());
    check_bool("constexpr_multiset_copy_and_compare() 返回 true", constexpr_multiset_copy_and_compare());
    check_size("constexpr 结果 size()", make_constexpr_multiset().size(), 3);
    check_multiset("constexpr 结果内容", make_constexpr_multiset(), { 10, 30, 30 });
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_16_fixed_unordered_multiset: fixed_unordered_multiset 的 multi 语义、equal_range / erase(key) 计数与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(fixed_unordered_multiset<int, 4>) = %zu, sizeof(fixed_unordered_multiset<int, 16>) = %zu\n",
        sizeof(fixed_multiset<int, 4>), sizeof(fixed_multiset<int, 16>)
    );

    test_repeated_insert();
    test_equal_range();
    test_erase_key();
    test_lookup_and_buckets();
    test_copy_move_swap();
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
