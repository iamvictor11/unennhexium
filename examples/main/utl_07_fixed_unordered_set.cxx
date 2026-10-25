// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_07_fixed_unordered_set —— 检验 kawaii::utl::fixed_unordered_set 的 std::unordered_set 兼容接口、链地址法与 constexpr 支持
//
//   1. 构造 / insert 去重 / size
//   2. find / contains / count / equal_range
//   3. erase（单元素 / 区间 / 键）
//   4. 拷贝 / 移动 / 交换 / 比较
//   5. 迭代遍历与桶信息
//   6. int 与 std::string
//   7. constexpr 用例
//   8. 契约装饰：满容量 / 外来迭代器为 assert + UB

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
#include <string>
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
> using fixed_set = utl::fixed_unordered_set<T, N, Hash, KeyEqual>;

namespace
{
using int_set    = fixed_set<int, 8>;
using hashed_set = utl::fixed_unordered_set<int, 8, constexpr_hash>;

constexpr auto make_constexpr_set() noexcept
{
    hashed_set set;
    set.insert(30);
    set.insert(10);
    set.insert(20);
    return set;
}

constexpr bool constexpr_set_ops() noexcept
{
    hashed_set set;
    for (int i = 0; i < 5; ++i)
        set.insert(i * 3);
    if (set.empty() || set.size() != 5 || set.capacity() != 8 || set.max_size() != 8)
        return false;
    if (!set.contains(6) || set.contains(7))
        return false;
    if (set.insert(6).second || set.size() != 5)
        return false;
    const auto added = set.insert(15);
    if (!added.second || *added.first != 15 || set.size() != 6)
        return false;
    if (set.count(3) != 1 || set.count(4) != 0)
        return false;
    if (set.erase(15) != 1 || set.contains(15))
        return false;
    auto position = set.find(6);
    if (position == set.end())
        return false;
    position = set.erase(position);
    if (set.size() != 4 || set.contains(6))
        return false;
    int sum = 0;
    for (auto it = set.begin(); it != set.end(); ++it)
        sum += *it;
    if (sum != 24)
        return false;
    const auto range = set.equal_range(9);
    if (range.first == set.end() || *range.first != 9)
        return false;
    set.clear();
    return set.empty();
}

constexpr bool constexpr_set_copy_and_compare() noexcept
{
    const hashed_set a{ 1, 2, 3 };
    const hashed_set b{ 3, 2, 1 };
    const hashed_set c{ 1, 2, 4 };
    if (!(a == b) || a == c || !(a != c))
        return false;
    hashed_set d{ a };
    if (!(d == a))
        return false;
    hashed_set e{ std::move(d) };
    if (!(e == a) || !d.empty())
        return false;
    hashed_set f;
    f.insert(7);
    e.swap(f);
    if (e.size() != 1 || !e.contains(7) || !f.contains(1) || f.size() != 3)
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
static_assert(std::is_same_v<int_set::hasher, std::hash<int>>);
static_assert(std::is_same_v<int_set::key_equal, std::equal_to<int>>);
static_assert(std::forward_iterator<int_set::iterator>);
static_assert(std::forward_iterator<int_set::const_iterator>);
static_assert(std::convertible_to<int_set::iterator, int_set::const_iterator>);
static_assert(!std::is_same_v<int_set::iterator, int_set::const_iterator>);
static_assert(std::is_same_v<std::iterator_traits<int_set::iterator>::iterator_category, std::forward_iterator_tag>);
static_assert(std::is_same_v<std::iterator_traits<int_set::iterator>::value_type, int>);
static_assert(std::is_nothrow_default_constructible_v<int_set>);
static_assert(!std::is_trivially_copyable_v<int_set>);
static_assert(
    std::is_nothrow_move_constructible_v<int_set> && std::is_nothrow_move_assignable_v<int_set>
);
static_assert(noexcept(std::declval<int_set&>().swap(std::declval<int_set&>())));
static_assert(constexpr_set_ops());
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
    std::sort(values.begin(), values.end());
    return values;
}

template <typename Set>
void check_set(const char* label, const Set& set, std::initializer_list<int> want)
{
    const std::vector<int> got = collect(set);
    std::vector<int> expected(want.begin(), want.end());
    std::sort(expected.begin(), expected.end());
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

void test_construct_and_insert()
{
    section("1. 构造 / insert 去重 / size");
    const fixed_set<int, 8> values{ 1, 2, 3, 2, 1 };
    check_size("initializer_list 构造去重 size()", values.size(), 3);
    check_set("initializer_list 内容", values, { 1, 2, 3 });
    check_bool(
        "capacity / max_size / max_load_factor",
        values.capacity() == 8 && values.max_size() == 8 && values.max_load_factor() == 1.0f
    );

    const int raw[] = { 4, 5, 4 };
    const fixed_set<int, 8> from_range{ raw, raw + 3 };
    check_size("迭代器区间构造去重", from_range.size(), 2);
    check_set("迭代器区间内容", from_range, { 4, 5 });

    fixed_set<int, 8> set;
    check_bool("默认构造为空", set.empty() && set.size() == 0);

    const auto inserted = set.insert(42);
    check_bool("insert(value) 返回 (iterator, true)", inserted.second && *inserted.first == 42);
    const auto duplicate = set.insert(42);
    check_bool("insert 重复返回 (existing, false)", !duplicate.second && *duplicate.first == 42);
    check_size("insert 重复不增长", set.size(), 1);

    const auto emplaced = set.emplace(7);
    check_bool("emplace(args) 插入", emplaced.second && *emplaced.first == 7);
    check_bool("emplace 重复返回 false", !set.emplace(7).second && set.size() == 2);

    set.insert({ 8, 9, 8 });
    check_set("insert(initializer_list)", set, { 7, 8, 9, 42 });

    const std::vector<int> tail{ 10, 11, 12 };
    set.insert(tail.begin(), tail.end());
    check_set("insert(first, last)", set, { 7, 8, 9, 10, 11, 12, 42 });
    check_size("满容量前 size()", set.size(), 7);
}

void test_lookup()
{
    section("2. find / contains / count / equal_range");
    const fixed_set<int, 8> set{ 2, 4, 6, 8 };
    const auto found = set.find(6);
    check_bool("find 命中", found != set.end() && *found == 6);
    check_bool("find 未命中返回 end()", set.find(5) == set.end());
    check_bool("contains 命中 / 未命中", set.contains(8) && !set.contains(9));
    check_size("count 命中", set.count(4), 1);
    check_size("count 未命中", set.count(11), 0);

    const auto range = set.equal_range(4);
    check_bool("equal_range 指向该键", range.first != set.end() && *range.first == 4);
    check_bool("equal_range 首尾不同", range.first != range.second);
    const auto missing = set.equal_range(5);
    check_bool("equal_range 未命中返回空区间", missing.first == set.end() && missing.second == set.end());

    const fixed_set<int, 8>& const_ref = set;
    const auto const_found = const_ref.find(2);
    check_bool("const find", const_found != const_ref.end() && *const_found == 2);
    check_bool("const contains", const_ref.contains(6));
    check_size("cbegin / cend 覆盖全部元素", std::size_t(std::distance(const_ref.cbegin(), const_ref.cend())), 4);
}

void test_erase()
{
    section("3. erase（单元素 / 区间 / 键）");
    fixed_set<int, 8> set{ 1, 2, 3, 4, 5 };
    auto position = set.find(3);
    position = set.erase(position);
    check_size("erase(iterator) 后 size()", set.size(), 4);
    check_bool("erase(iterator) 移除该键", !set.contains(3));
    check_bool("erase(iterator) 返回可解引用的后继", position == set.end() || set.contains(*position));

    auto stop = set.begin();
    ++stop;
    ++stop;
    set.erase(set.begin(), stop);
    check_size("erase(first, last) 后 size()", set.size(), 2);

    fixed_set<int, 8> keyed{ 10, 20, 30 };
    check_size("erase(key) 命中返回 1", keyed.erase(20), 1);
    check_size("erase(key) 未命中返回 0", keyed.erase(99), 0);
    check_set("erase(key) 后内容", keyed, { 10, 30 });

    fixed_set<int, 8> cleared{ 1, 2, 3 };
    cleared.clear();
    check_bool("clear 后 empty()", cleared.empty() && cleared.size() == 0);
    check_bool("clear 后可再次插入", cleared.insert(4).second && cleared.size() == 1);

    fixed_set<int, 8, colliding_hash> chained;
    chained.insert(1);
    chained.insert(4);
    chained.insert(7);
    check_size("同桶链 size()", chained.size(), 3);
    check_size("同桶链中段 erase", chained.erase(4), 1);
    check_bool(
        "同桶链删除后其余键仍可达",
        chained.contains(1) && chained.contains(7) && !chained.contains(4)
    );
    check_size("同桶链遍历计数", std::size_t(std::distance(chained.begin(), chained.end())), 2);
}

void test_copy_move_swap()
{
    section("4. 拷贝 / 移动 / 交换 / 比较");
    const fixed_set<int, 8> a{ 1, 2, 3 };
    const fixed_set<int, 8> b{ 3, 2, 1 };
    const fixed_set<int, 8> c{ 1, 2, 4 };
    check_bool("operator== 无序等价", a == b);
    check_bool("operator!= 元素不同", a != c);
    check_bool("operator!= size 不同", a != fixed_set<int, 8>{ 1, 2 });

    fixed_set<int, 8> copy{ a };
    check_set("拷贝构造", copy, { 1, 2, 3 });
    fixed_set<int, 8> assigned;
    assigned = a;
    check_set("拷贝赋值", assigned, { 1, 2, 3 });

    fixed_set<int, 8> moved{ std::move(copy) };
    check_set("移动构造", moved, { 1, 2, 3 });
    check_bool("移动构造后源为空", copy.empty());
    fixed_set<int, 8> move_assigned{ 9 };
    move_assigned = std::move(moved);
    check_set("移动赋值", move_assigned, { 1, 2, 3 });
    check_bool("移动赋值后源为空", moved.empty());

    fixed_set<int, 8> lhs{ 1, 2 };
    fixed_set<int, 8> rhs{ 3, 4, 5 };
    lhs.swap(rhs);
    check_set("swap 本侧得到对方内容", lhs, { 3, 4, 5 });
    check_set("swap 对方得到本侧内容", rhs, { 1, 2 });
    using std::swap;
    swap(lhs, rhs);
    check_set("ADL swap 还原本侧", lhs, { 1, 2 });
    check_set("ADL swap 还原对方", rhs, { 3, 4, 5 });

    fixed_set<int, 8> empty_side;
    fixed_set<int, 8> filled{ 7, 8 };
    empty_side.swap(filled);
    check_bool("swap 空与非空", empty_side.size() == 2 && filled.empty());
}

void test_iteration_and_buckets()
{
    section("5. 迭代遍历与桶信息");
    fixed_set<int, 16> set{ 1, 2, 3, 4, 5 };
    int sum = 0;
    int count = 0;
    for (int value : set)
    {
        sum += value;
        ++count;
    }
    check_int("范围 for 求和", sum, 15);
    check_int("范围 for 计数", count, 5);
    check_size("std::distance", std::size_t(std::distance(set.begin(), set.end())), 5);
    check_size("bucket_count == capacity", set.bucket_count(), 16);
    check_bool("bucket(key) 在范围内", set.bucket(7) < set.bucket_count());
    check_bool("load_factor == size / capacity", set.load_factor() == 5.0f / 16.0f);
    check_bool("max_load_factor 固定为 1.0", set.max_load_factor() == 1.0f);
    check_bool("hash_function 可用", set.hash_function()(7) == std::hash<int>{}(7));
    check_bool("key_eq 可用", set.key_eq()(3, 3) && !set.key_eq()(3, 4));
    check_bool("iterator 可转为 const_iterator", set.cbegin() == set.begin());

    fixed_set<int, 4> none;
    check_bool("空容器 begin() == end()", none.begin() == none.end());
    set.clear();
    check_bool("clear 后 begin() == end()", set.begin() == set.end());
    check_bool("clear 后 load_factor 为 0", set.load_factor() == 0.0f);
}

void test_string_elements()
{
    section("6. int 与 std::string");
    fixed_set<std::string, 8> names{ "kawaii", "utl", "kawaii" };
    check_size("string 去重 size()", names.size(), 2);
    check_bool("string contains", names.contains("kawaii") && !names.contains("fixed"));
    check_bool("string insert 返回 true", names.insert("set").second);
    check_bool("string insert 重复返回 false", !names.insert(std::string{ "set" }).second);
    check_bool("string emplace(count, char)", names.emplace(3, 'x').second);
    check_size("string size() 增加到 4", names.size(), 4);
    check_size("string erase(key)", names.erase(std::string{ "utl" }), 1);
    check_bool("string erase 后内容", names.contains("kawaii") && !names.contains("utl"));
    check_size("string count", names.count("kawaii"), 1);
    check_size("string 遍历元素数", std::size_t(std::distance(names.begin(), names.end())), names.size());
    check_bool("string find 命中", names.find(std::string{ "xxx" }) != names.end());

    const fixed_set<int, 8> numbers{ -3, 7, 0, 7 };
    check_size("int 负数去重", numbers.size(), 3);
    check_bool("int 负数 contains", numbers.contains(-3) && numbers.contains(0));
}

void test_constexpr_cases()
{
    section("7. constexpr 用例（int）");
    check_bool("constexpr_set_ops() 返回 true", constexpr_set_ops());
    check_bool("constexpr_set_copy_and_compare() 返回 true", constexpr_set_copy_and_compare());
    check_size("constexpr 结果 size()", make_constexpr_set().size(), 3);
    check_set("constexpr 结果内容", make_constexpr_set(), { 10, 20, 30 });
}

void test_contract_decorations()
{
    section("8. 契约装饰：满容量 / 外来迭代器为 assert + UB");
    check_bool("iterator 是 forward_iterator", std::forward_iterator<int_set::iterator>);
    check_bool("const_iterator 是 forward_iterator", std::forward_iterator<int_set::const_iterator>);
    check_bool(
        "iterator 可隐式转为 const_iterator",
        std::convertible_to<int_set::iterator, int_set::const_iterator>
    );
    check_bool(
        "size / empty / bucket_count / load_factor 为 noexcept",
        noexcept(std::declval<const int_set&>().size()) &&
        noexcept(std::declval<const int_set&>().empty()) &&
        noexcept(std::declval<const int_set&>().bucket_count()) &&
        noexcept(std::declval<const int_set&>().load_factor()) &&
        noexcept(std::declval<const int_set&>().max_load_factor())
    );
    check_bool("容量语义：capacity == max_size", int_set{}.capacity() == int_set{}.max_size());
    check_bool("节点池 + 桶数组内联（sizeof 随容量增长）", sizeof(fixed_set<int, 16>) > sizeof(fixed_set<int, 8>));
    check_bool("桶数恒等于容量", int_set{}.bucket_count() == int_set{}.capacity());
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_07_fixed_unordered_set: fixed_unordered_set 的 std::unordered_set 兼容接口、链地址法与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(fixed_unordered_set<int, 4>) = %zu, sizeof(fixed_unordered_set<std::string, 4>) = %zu\n",
        sizeof(fixed_set<int, 4>), sizeof(fixed_set<std::string, 4>)
    );

    test_construct_and_insert();
    test_lookup();
    test_erase();
    test_copy_move_swap();
    test_iteration_and_buckets();
    test_string_elements();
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
