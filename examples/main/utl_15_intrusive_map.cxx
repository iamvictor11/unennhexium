// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_15_intrusive_map —— 检验 kawaii::utl::intrusive_map / intrusive_multimap 的 KeyOfValue 取键、AVL 中序迭代与 constexpr 支持
//
//   1. KeyOfValue 从元素取键（functor 与 lambda 两种形态）
//   2. 中序 + it-> 访问元素成员 + -- 回退
//   3. multimap 重复键与 equal_range
//   4. erase（迭代器 / 键，含双孩子根）/ clear 后元素复用
//   5. 自定义 Compare（降序）
//   6. 按地址比较 ==，与按值比较 <=> 的差异
//   7. constexpr 用例（栈数组）
//   8. 契约：无 operator[] / at / try_emplace / insert_or_assign、无拷贝/移动

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_intrusive_map.hxx"
#include "kawaii/utl/kawaii_utl_intrusive_multimap.hxx"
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

struct entry : utl::intrusive_map_node
{
    int key{ 0 };
    int value{ 0 };
    constexpr entry() noexcept = default;
    constexpr entry(int k, int v) noexcept : key{ k }, value{ v } {}
    friend constexpr bool operator==(const entry& lhs, const entry& rhs) noexcept
    {
        return lhs.key == rhs.key;
    }
    friend constexpr auto operator<=>(const entry& lhs, const entry& rhs) noexcept
    {
        return lhs.key <=> rhs.key;
    }
    friend constexpr bool operator<(const entry& lhs, const entry& rhs) noexcept { return lhs.key < rhs.key; }
};

struct key_of_entry
{
    using key_type = int;
    constexpr const int& operator()(const entry& value) const noexcept { return value.key; }
};

constexpr auto key_of_entry_lambda = [](const entry& value) -> const int& { return value.key; };

struct entry_desc
{
    constexpr bool operator()(int lhs, int rhs) const noexcept { return lhs > rhs; }
};

namespace
{
using entry_map      = utl::intrusive_map<entry, key_of_entry>;
using entry_multimap = utl::intrusive_multimap<entry, key_of_entry>;
using lambda_map     = utl::intrusive_map<entry, decltype(key_of_entry_lambda)>;
using desc_map       = utl::intrusive_map<entry, key_of_entry, entry_desc>;
using desc_multimap  = utl::intrusive_multimap<entry, key_of_entry, entry_desc>;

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
    entry items[5]{ entry{ 3, 30 }, entry{ 1, 10 }, entry{ 3, 31 }, entry{ 2, 20 }, entry{ 4, 40 } };
    utl::intrusive_map<entry, key_of_entry> map;
    if (!map.insert(items[0]).second || !map.insert(items[1]).second)
        return false;
    if (map.insert(items[2]).second || map.size() != 2)
        return false;
    utl::intrusive_map<entry, key_of_entry> free_probe;
    if (!free_probe.insert(items[2]).second || free_probe.erase(3) != 1)
        return false;
    map.insert(items[3]);
    map.insert(items[4]);
    if (map.size() != 4 || !map.contains(2) || map.contains(9))
        return false;
    if (map.count(3) != 1 || map.count(9) != 0)
        return false;
    if (map.find(3)->value != 30 || map.find(9) != map.end())
        return false;
    if (map.lower_bound(2)->key != 2 || map.upper_bound(2)->key != 3)
        return false;
    if (map.lower_bound(9) != map.end())
        return false;
    int keys[4]{};
    int count = 0;
    for (const entry& value : map)
        keys[count++] = value.key;
    if (count != 4 || keys[0] != 1 || keys[1] != 2 || keys[2] != 3 || keys[3] != 4)
        return false;
    auto next = map.erase(map.find(2));
    if (map.size() != 3 || next->key != 3 || map.contains(2))
        return false;
    if (!map.insert(items[3]).second || map.size() != 4)
        return false;
    map.clear();
    if (!map.empty() || map.begin() != map.end())
        return false;
    utl::intrusive_multimap<entry, key_of_entry> multi;
    multi.insert(items[0]);
    multi.insert(items[2]);
    multi.insert(items[1]);
    if (multi.size() != 3 || multi.count(3) != 2)
        return false;
    const auto range = multi.equal_range(3);
    if (std::distance(range.first, range.second) != 2)
        return false;
    if (multi.erase(3) != 2 || multi.size() != 1 || multi.contains(3))
        return false;
    return multi.contains(1);
}

constexpr bool constexpr_lambda_key_of() noexcept
{
    entry a{ 1, 10 };
    entry b{ 2, 20 };
    utl::intrusive_map<entry, decltype(key_of_entry_lambda)> map;
    if (!map.insert(a).second || !map.insert(b).second)
        return false;
    return map.size() == 2 && map.contains(1) && map.find(2)->value == 20;
}

constexpr bool constexpr_map_order_and_compare() noexcept
{
    entry a{ 2, 20 };
    entry b{ 1, 10 };
    entry c{ 2, 21 };
    entry d{ 1, 11 };
    entry_map lhs;
    lhs.insert(a);
    lhs.insert(b);
    entry_map rhs;
    rhs.insert(c);
    rhs.insert(d);
    if (lhs == rhs)
        return false;
    if ((lhs <=> rhs) != 0)
        return false;
    return lhs == lhs && (lhs <=> lhs) == 0;
}

static_assert(std::is_same_v<entry_map::key_type, int>);
static_assert(std::is_same_v<entry_map::value_type, entry>);
static_assert(std::is_same_v<lambda_map::key_type, int>);
static_assert(std::is_same_v<entry_map::size_type, std::size_t>);
static_assert(std::is_same_v<entry_map::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<entry_map::key_compare, std::less<int>>);
static_assert(std::is_same_v<entry_map::reference, entry&>);
static_assert(std::is_same_v<entry_map::const_reference, const entry&>);
static_assert(std::is_same_v<entry_map::node_type, utl::intrusive_map_node>);
static_assert(std::is_same_v<entry_multimap::node_type, utl::intrusive_multimap_node>);
static_assert(std::bidirectional_iterator<entry_map::iterator>);
static_assert(std::bidirectional_iterator<entry_map::const_iterator>);
static_assert(std::convertible_to<entry_map::iterator, entry_map::const_iterator>);
static_assert(!std::is_same_v<entry_map::iterator, entry_map::const_iterator>);
static_assert(std::is_same_v<
    std::iterator_traits<entry_map::iterator>::iterator_category,
    std::bidirectional_iterator_tag
>);
static_assert(std::is_nothrow_default_constructible_v<entry_map>);
static_assert(!std::is_copy_constructible_v<entry_map>);
static_assert(!std::is_move_constructible_v<entry_map>);
static_assert(std::is_trivially_destructible_v<entry_map>);
static_assert(!has_subscript<entry_map>);
static_assert(!has_at<entry_map>);
static_assert(!has_try_emplace<entry_map>);
static_assert(!has_insert_or_assign<entry_map>);
static_assert(noexcept(std::declval<entry_map&>().clear()));
static_assert(noexcept(std::declval<entry_map&>().swap(std::declval<entry_map&>())));
static_assert(constexpr_map_ops());
static_assert(constexpr_lambda_key_of());
static_assert(constexpr_map_order_and_compare());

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
std::vector<std::pair<int, int>> collect_pairs(const Map& map)
{
    std::vector<std::pair<int, int>> entries;
    for (const auto& value : map)
        entries.emplace_back(value.key, value.value);
    return entries;
}

template <typename Map>
void check_map(const char* label, const Map& map, std::initializer_list<std::pair<int, int>> want)
{
    const std::vector<std::pair<int, int>> got = collect_pairs(map);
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

void test_key_of_value()
{
    section("1. KeyOfValue 从元素取键");
    entry a{ 10, 100 };
    entry b{ 20, 200 };
    entry c{ 30, 300 };
    entry_map map;
    const auto inserted = map.insert(a);
    map.insert(b);
    map.insert(c);
    check_bool("insert 返回 (iterator, true)", inserted.second && inserted.first->key == 10);
    check_size("map size()", map.size(), 3);
    check_bool("find(20) 通过 KeyOfValue 取键", map.find(20) != map.end() && map.find(20)->value == 200);
    check_bool("find(99) 未命中", map.find(99) == map.end());
    check_bool("contains 命中 / 未命中", map.contains(30) && !map.contains(35));
    check_size("count 命中 / 未命中", map.count(10), 1);
    check_size("count 未命中", map.count(15), 0);
    check_int("begin()->key 最小键", map.begin()->key, 10);
    check_int("begin()->value 对应值", map.begin()->value, 100);
    check_bool("key_comp 为升序", map.key_comp()(10, 20) && !map.key_comp()(20, 10));

    entry x{ 1, 10 };
    entry y{ 2, 20 };
    lambda_map by_lambda;
    by_lambda.insert(x);
    by_lambda.insert(y);
    check_bool("lambda KeyOfValue 取键", by_lambda.find(2)->value == 20 && by_lambda.contains(1));
}

void test_iteration()
{
    section("2. 中序 + it-> 访问元素成员 + -- 回退");
    entry a{ 3, 30 };
    entry b{ 1, 10 };
    entry c{ 2, 20 };
    entry_map map;
    map.insert(a);
    map.insert(b);
    map.insert(c);
    int key_sum = 0;
    int value_sum = 0;
    for (auto it = map.begin(); it != map.end(); ++it)
    {
        key_sum += it->key;
        value_sum += it->value;
    }
    check_int("it->key 求和", key_sum, 6);
    check_int("it->value 求和", value_sum, 60);
    check_size("std::distance", std::size_t(std::distance(map.begin(), map.end())), 3);
    auto last = map.end();
    --last;
    check_int("--end() 为最大键", last->key, 3);
    --last;
    check_int("再 -- 退一位", last->key, 2);
    const entry_map& const_ref = map;
    check_int("const_iterator 解引用", const_ref.begin()->key, 1);
    check_int("const --end()", (--const_ref.end())->key, 3);
    check_map("升序键值", map, { { 1, 10 }, { 2, 20 }, { 3, 30 } });
}

void test_multimap()
{
    section("3. multimap 重复键与 equal_range");
    entry a{ 1, 10 };
    entry b{ 2, 20 };
    entry c{ 1, 11 };
    entry d{ 1, 12 };
    entry_multimap multi;
    multi.insert(a);
    multi.insert(b);
    multi.insert(c);
    multi.insert(d);
    check_size("multimap 允许重复键 size()", multi.size(), 4);
    check_size("multimap count(1)", multi.count(1), 3);
    check_map("multimap 等键按插入序", multi, { { 1, 10 }, { 1, 11 }, { 1, 12 }, { 2, 20 } });
    const auto range = multi.equal_range(1);
    check_size("equal_range 长度", std::size_t(std::distance(range.first, range.second)), 3);
    check_int("equal_range 首元素", range.first->value, 10);
    int sum = 0;
    for (auto it = range.first; it != range.second; ++it)
        sum += it->value;
    check_int("equal_range 求和", sum, 33);
    check_int("lower_bound(1)", multi.lower_bound(1)->value, 10);
    check_int("upper_bound(1) 越过重复段", multi.upper_bound(1)->key, 2);
    check_int("lower_bound(2)", multi.lower_bound(2)->value, 20);
}

void test_erase_and_reuse()
{
    section("4. erase（迭代器 / 键）/ clear 后元素复用");
    entry a{ 1, 10 };
    entry b{ 2, 20 };
    entry c{ 3, 30 };
    entry d{ 4, 40 };
    entry_map map;
    map.insert(a);
    map.insert(b);
    map.insert(c);
    map.insert(d);
    auto position = map.erase(map.find(2));
    check_size("erase(iterator) 后 size()", map.size(), 3);
    check_int("erase(iterator) 返回后继", position->key, 3);
    const auto reused = map.insert(b);
    check_bool("被摘下的元素可再次 insert", reused.second && map.size() == 4);
    check_map("复用后内容", map, { { 1, 10 }, { 2, 20 }, { 3, 30 }, { 4, 40 } });

    entry r2{ 2, 20 };
    entry r1{ 1, 10 };
    entry r3{ 3, 30 };
    entry r4{ 4, 40 };
    entry_map root_erase;
    root_erase.insert(r2);
    root_erase.insert(r1);
    root_erase.insert(r3);
    root_erase.insert(r4);
    check_size("erase 根（双孩子）返回 1", root_erase.erase(2), 1);
    check_map("erase 根（双孩子）后中序", root_erase, { { 1, 10 }, { 3, 30 }, { 4, 40 } });
    const auto r2_reused = root_erase.insert(r2);
    check_bool("被删根元素可重新插入", r2_reused.second && root_erase.size() == 4);
    check_bool("后继元素地址不变", std::addressof(*root_erase.find(3)) == std::addressof(r3));

    check_size("erase(key) 命中返回 1", map.erase(4), 1);
    check_size("erase(key) 未命中返回 0", map.erase(99), 0);
    check_bool("erase(key) 后不再包含", !map.contains(4));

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
        q1_reused.second && q2_reused.second && q3_reused.second && cleared.size() == 3
    );
    check_map("clear 后复用元素", cleared, { { 1, 10 }, { 2, 20 }, { 3, 30 } });
}

void test_descending_compare()
{
    section("5. 自定义 Compare（降序）");
    entry a{ 3, 30 };
    entry b{ 1, 10 };
    entry c{ 4, 40 };
    entry d{ 1, 11 };
    entry e{ 5, 50 };
    entry f{ 9, 90 };
    entry g{ 2, 20 };
    entry h{ 6, 60 };
    desc_map map;
    map.insert(a);
    map.insert(b);
    map.insert(c);
    map.insert(d);
    map.insert(e);
    map.insert(f);
    map.insert(g);
    map.insert(h);
    check_map(
        "降序 map 遍历",
        map,
        { { 9, 90 }, { 6, 60 }, { 5, 50 }, { 4, 40 }, { 3, 30 }, { 2, 20 }, { 1, 10 } }
    );
    check_bool("key_comp 为降序", map.key_comp()(9, 1) && !map.key_comp()(1, 9));
    check_int("降序 upper_bound(4)", map.upper_bound(4)->key, 3);
    desc_multimap multi;
    entry m1{ 1, 10 };
    entry m2{ 3, 30 };
    entry m3{ 1, 11 };
    multi.insert(m2);
    multi.insert(m1);
    multi.insert(m3);
    check_size("降序 multimap 重复键 size()", multi.size(), 3);
    check_size("降序 multimap erase(key) 计数", multi.erase(1), 2);
    multi.clear();
}

void test_address_compare()
{
    section("6. 按地址比较 ==，与按值比较 <=> 的差异");
    entry a{ 1, 10 };
    entry b{ 2, 20 };
    entry c{ 1, 10 };
    entry d{ 2, 20 };
    entry_map lhs;
    lhs.insert(a);
    lhs.insert(b);
    entry_map rhs;
    rhs.insert(c);
    rhs.insert(d);
    check_bool("不同对象、相同键值：== 为假（按地址）", !(lhs == rhs));
    check_bool("不同对象、相同键值：<=> 为 0（按键）", (lhs <=> rhs) == 0);
    check_bool("同一容器与自身：== 为真", lhs == lhs);
    entry_map fewer;
    entry e{ 1, 10 };
    fewer.insert(e);
    check_bool("size 不同：== 为假", !(lhs == fewer));
}

void test_constexpr_cases()
{
    section("7. constexpr 用例（栈数组）");
    check_bool("constexpr_map_ops() 返回 true", constexpr_map_ops());
    check_bool("constexpr_lambda_key_of() 返回 true", constexpr_lambda_key_of());
    check_bool("constexpr_map_order_and_compare() 返回 true", constexpr_map_order_and_compare());
}

void test_contract()
{
    section("8. 契约：无 operator[] / at / try_emplace / insert_or_assign");
    check_bool("容器不可拷贝 / 不可移动", !std::is_copy_constructible_v<entry_map> && !std::is_move_constructible_v<entry_map>);
    check_bool("无 operator[]", !has_subscript<entry_map>);
    check_bool("无 at()", !has_at<entry_map>);
    check_bool("无 try_emplace()", !has_try_emplace<entry_map>);
    check_bool("无 insert_or_assign()", !has_insert_or_assign<entry_map>);
    check_bool("hook 可平凡继承", std::is_trivially_destructible_v<utl::intrusive_map_node>);
    check_bool("容器析构为平凡（不做任何事）", std::is_trivially_destructible_v<entry_map>);
    check_bool(
        "size / empty / clear / swap 为 noexcept",
        noexcept(std::declval<const entry_map&>().size()) &&
        noexcept(std::declval<const entry_map&>().empty()) &&
        noexcept(std::declval<entry_map&>().clear()) &&
        noexcept(std::declval<entry_map&>().swap(std::declval<entry_map&>()))
    );
    check_bool("map insert 返回 pair<iterator, bool>", std::is_same_v<decltype(std::declval<entry_map&>().insert(std::declval<entry&>())), std::pair<entry_map::iterator, bool>>);
    check_bool("multimap insert 返回 iterator", std::is_same_v<decltype(std::declval<entry_multimap&>().insert(std::declval<entry&>())), entry_multimap::iterator>);
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_15_intrusive_map: intrusive_map / intrusive_multimap 的 KeyOfValue 取键、AVL 中序迭代与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(intrusive_map<entry, key_of_entry>) = %zu, sizeof(entry) = %zu\n",
        sizeof(entry_map), sizeof(entry)
    );

    test_key_of_value();
    test_iteration();
    test_multimap();
    test_erase_and_reuse();
    test_descending_compare();
    test_address_compare();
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
