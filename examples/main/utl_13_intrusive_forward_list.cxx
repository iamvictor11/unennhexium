// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_13_intrusive_forward_list —— 检验 kawaii::utl::intrusive_forward_list 的侵入式 hook、跨容器 splice_after / merge 与 constexpr 支持
//
//   1. before_begin / insert_after / erase_after
//   2. push_front / pop_front / front / empty / size
//   3. reverse / remove / remove_if / unique / sort
//   4. 跨容器 splice_after / merge（与 fixed_forward_list 的关键差异）
//   5. 迭代器遍历（forward iterator，无 --）
//   6. swap
//   7. 自定义 hook 派生类型：一个元素同时进两个容器
//   8. constexpr 用例
//   9. 契约：不做 auto_unlink，析构无 assert（不写会 UB 的用例）

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_intrusive_forward_list.hxx"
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

struct widget : utl::intrusive_forward_list_node
{
    int value{ 0 };
    constexpr widget() noexcept = default;
    constexpr widget(int v) noexcept : value{ v } {}
    friend constexpr bool operator==(const widget& lhs, const widget& rhs) noexcept { return lhs.value == rhs.value; }
    friend constexpr bool operator<(const widget& lhs, const widget& rhs) noexcept { return lhs.value < rhs.value; }
};

namespace
{
using widget_forward_list = utl::intrusive_forward_list<widget>;

template <typename List>
concept has_back = requires (List& list) { list.back(); };

template <typename List>
concept has_push_back = requires (List& list, typename List::value_type& value) { list.push_back(value); };

template <typename List>
concept has_pop_back = requires (List& list) { list.pop_back(); };

template <typename List>
concept has_erase = requires (List& list, typename List::const_iterator position) { list.erase(position); };

template <typename List>
concept has_emplace_after = requires (List& list, typename List::const_iterator position) { list.emplace_after(position); };

template <typename List>
concept has_rbegin = requires (List& list) { list.rbegin(); };

template <typename List>
concept has_reverse_iterator = requires { typename List::reverse_iterator; };

constexpr bool constexpr_intrusive_forward_list_ops() noexcept
{
    widget items[3]{ { 3 }, { 2 }, { 1 } };
    utl::intrusive_forward_list<widget> list;
    list.push_front(items[0]);
    list.push_front(items[1]);
    list.push_front(items[2]);
    if (list.size() != 3 || list.front().value != 1)
        return false;
    list.reverse();
    if (list.front().value != 3)
        return false;
    list.sort();
    if (list.front().value != 1 || list.size() != 3)
        return false;
    widget extra{ 0 };
    list.insert_after(list.before_begin(), extra);
    if (list.front().value != 0 || list.size() != 4)
        return false;
    auto position = list.begin();
    ++position;
    auto erased = list.erase_after(position);
    if (erased->value != 3 || list.size() != 3)
        return false;
    widget others[2]{ { 8 }, { 9 } };
    utl::intrusive_forward_list<widget> other;
    other.push_front(others[1]);
    other.push_front(others[0]);
    list.splice_after(list.before_begin(), other);
    if (list.size() != 5 || !other.empty())
        return false;
    int values[5]{};
    int count = 0;
    for (auto it = list.begin(); it != list.end(); ++it)
        values[count++] = it->value;
    if (count != 5 || values[0] != 8 || values[1] != 9 || values[2] != 0 || values[3] != 1 || values[4] != 3)
        return false;
    list.clear();
    return list.empty() && list.size() == 0;
}

static_assert(std::is_same_v<widget_forward_list::value_type, widget>);
static_assert(std::is_same_v<widget_forward_list::node_type, utl::intrusive_forward_list_node>);
static_assert(std::is_same_v<widget_forward_list::size_type, std::size_t>);
static_assert(std::is_same_v<widget_forward_list::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<widget_forward_list::reference, widget&>);
static_assert(std::is_same_v<widget_forward_list::const_reference, const widget&>);
static_assert(std::is_same_v<widget_forward_list::pointer, widget*>);
static_assert(std::is_same_v<widget_forward_list::const_pointer, const widget*>);
static_assert(std::forward_iterator<widget_forward_list::iterator>);
static_assert(std::forward_iterator<widget_forward_list::const_iterator>);
static_assert(!std::bidirectional_iterator<widget_forward_list::iterator>);
static_assert(std::convertible_to<widget_forward_list::iterator, widget_forward_list::const_iterator>);
static_assert(std::is_same_v<std::iterator_traits<widget_forward_list::iterator>::iterator_category, std::forward_iterator_tag>);
static_assert(std::is_nothrow_default_constructible_v<widget_forward_list>);
static_assert(!std::is_copy_constructible_v<widget_forward_list>);
static_assert(!std::is_move_constructible_v<widget_forward_list>);
static_assert(std::is_trivially_destructible_v<widget_forward_list>);
static_assert(!has_back<widget_forward_list> && !has_push_back<widget_forward_list> && !has_pop_back<widget_forward_list>);
static_assert(!has_erase<widget_forward_list> && !has_emplace_after<widget_forward_list>);
static_assert(!has_rbegin<widget_forward_list> && !has_reverse_iterator<widget_forward_list>);
static_assert(noexcept(std::declval<widget_forward_list&>().push_front(std::declval<widget&>())));
static_assert(noexcept(std::declval<widget_forward_list&>().pop_front()));
static_assert(noexcept(std::declval<widget_forward_list&>().clear()));
static_assert(noexcept(std::declval<widget_forward_list&>().reverse()));
static_assert(noexcept(std::declval<widget_forward_list&>().insert_after(
    std::declval<widget_forward_list::const_iterator>(),
    std::declval<widget&>()
)));
static_assert(noexcept(std::declval<widget_forward_list&>().erase_after(
    std::declval<widget_forward_list::const_iterator>()
)));
static_assert(noexcept(std::declval<widget_forward_list&>().swap(std::declval<widget_forward_list&>())));
static_assert(noexcept(std::declval<widget_forward_list&>().splice_after(
    std::declval<widget_forward_list::const_iterator>(),
    std::declval<widget_forward_list&>()
)));
static_assert(noexcept(std::declval<widget_forward_list&>().splice_after(
    std::declval<widget_forward_list::const_iterator>(),
    std::declval<widget_forward_list&>(),
    std::declval<widget_forward_list::const_iterator>()
)));
static_assert(noexcept(std::declval<widget_forward_list&>().splice_after(
    std::declval<widget_forward_list::const_iterator>(),
    std::declval<widget_forward_list&>(),
    std::declval<widget_forward_list::const_iterator>(),
    std::declval<widget_forward_list::const_iterator>()
)));
static_assert(noexcept(std::declval<widget_forward_list&>().merge(std::declval<widget_forward_list&>())));
static_assert(!noexcept(std::declval<widget_forward_list&>().merge(
    std::declval<widget_forward_list&>(),
    [](const widget&, const widget&) { return false; }
)));
static_assert(requires (widget_forward_list list, widget& value) { list.insert_after(list.before_begin(), value); });
static_assert(requires (widget_forward_list list, widget* first, widget* last) { list.insert_after(list.before_begin(), first, last); });
static_assert(requires (widget_forward_list list) { list.erase_after(list.before_begin()); });
static_assert(requires (widget_forward_list list) { list.erase_after(list.before_begin(), list.end()); });
static_assert(requires (widget_forward_list list) { list.splice_after(list.before_begin(), list); });
static_assert(requires (widget_forward_list list) { list.splice_after(list.before_begin(), list, list.before_begin()); });
static_assert(requires (widget_forward_list list) { list.splice_after(list.before_begin(), list, list.before_begin(), list.end()); });
static_assert(constexpr_intrusive_forward_list_ops());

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

template <typename List>
void check_list(const char* label, const List& list, std::initializer_list<int> want)
{
    std::vector<int> got;
    for (const auto& value : list)
        got.push_back(int(value.value));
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

void test_insert_erase_after()
{
    section("1. before_begin / insert_after / erase_after");
    widget a{ 1 };
    widget b{ 2 };
    widget c{ 3 };
    widget f{ 6 };
    widget g{ 7 };
    utl::intrusive_forward_list<widget> list;
    check_bool("空容器 begin() == end()", list.begin() == list.end());
    list.insert_after(list.before_begin(), a);
    list.insert_after(list.before_begin(), b);
    check_list("insert_after(before_begin)", list, { 2, 1 });
    auto position = list.begin();
    auto inserted = list.insert_after(position, c);
    check_int("insert_after 返回新元素的迭代器", inserted->value, 3);
    check_list("insert_after(pos, value)", list, { 2, 3, 1 });
    widget range_items[2]{ { 4 }, { 5 } };
    list.insert_after(list.begin(), range_items, range_items + 2);
    check_list("insert_after(pos, first, last)", list, { 2, 4, 5, 3, 1 });
    list.insert_after(list.before_begin(), { &f, &g });
    check_list("insert_after(pos, initializer_list)", list, { 6, 7, 2, 4, 5, 3, 1 });
    auto erased = list.erase_after(list.before_begin());
    check_int("erase_after(before_begin) 返回下一元素", erased->value, 7);
    list.insert_after(list.before_begin(), f);
    check_bool(
        "erase_after 后 f 可重新插入",
        list.size() == 7 && std::addressof(list.front()) == std::addressof(f)
    );
    list.erase_after(list.before_begin());
    check_list("erase_after(before_begin)", list, { 7, 2, 4, 5, 3, 1 });
    auto first = list.begin();
    auto last = first;
    ++last;
    ++last;
    ++last;
    auto after = list.erase_after(first, last);
    check_int("erase_after(first, last) 返回 last", after->value, 5);
    check_list("erase_after(first, last)", list, { 7, 5, 3, 1 });
    check_size("erase_after 后 size()", list.size(), 4);
}

void test_front_ops()
{
    section("2. push_front / pop_front / front / empty / size");
    widget a{ 1 };
    widget b{ 2 };
    widget c{ 3 };
    utl::intrusive_forward_list<widget> list;
    check_bool("空容器 empty / size", list.empty() && list.size() == 0);
    list.push_front(a);
    list.push_front(b);
    list.push_front(c);
    check_list("push_front ×3", list, { 3, 2, 1 });
    check_int("front()", list.front().value, 3);
    check_size("size()", list.size(), 3);
    list.pop_front();
    check_list("pop_front", list, { 2, 1 });
    list.push_front(c);
    check_bool(
        "pop_front 后 c 可重新插入",
        list.size() == 3 && std::addressof(list.front()) == std::addressof(c)
    );
    list.pop_front();
    check_bool("容器只存视图（front 地址即外部对象）", std::addressof(list.front()) == std::addressof(b));
    list.clear();
    check_bool("clear 后为空", list.empty() && list.size() == 0);
    list.push_front(b);
    check_bool(
        "clear 后 b 可复用",
        list.size() == 1 && std::addressof(list.front()) == std::addressof(b)
    );
}

void test_algorithms()
{
    section("3. reverse / remove / remove_if / unique / sort");
    widget a{ 1 };
    widget b{ 2 };
    widget c{ 3 };
    widget d{ 4 };
    utl::intrusive_forward_list<widget> list;
    list.push_front(d);
    list.push_front(c);
    list.push_front(b);
    list.push_front(a);
    check_list("push_front 构造顺序", list, { 1, 2, 3, 4 });
    list.reverse();
    check_list("reverse", list, { 4, 3, 2, 1 });
    list.reverse();
    check_list("reverse 两次还原", list, { 1, 2, 3, 4 });
    list.remove(b);
    check_list("remove(b) 按地址摘除", list, { 1, 3, 4 });
    list.push_front(b);
    check_bool(
        "remove 后 b 可重新插入",
        list.size() == 4 && std::addressof(list.front()) == std::addressof(b)
    );
    list.remove(b);
    list.remove_if([](const widget& value) { return value.value % 2 != 0; });
    check_list("remove_if(odd)", list, { 4 });

    widget x{ 1 };
    widget y{ 1 };
    widget z{ 2 };
    utl::intrusive_forward_list<widget> repeated;
    repeated.push_front(z);
    repeated.push_front(y);
    repeated.push_front(x);
    repeated.unique();
    check_list("unique()", repeated, { 1, 2 });

    widget p{ 5 };
    widget q{ 1 };
    widget r{ 4 };
    widget s{ 2 };
    widget t{ 8 };
    widget u{ 0 };
    widget v{ 3 };
    utl::intrusive_forward_list<widget> unsorted;
    unsorted.push_front(v);
    unsorted.push_front(u);
    unsorted.push_front(t);
    unsorted.push_front(s);
    unsorted.push_front(r);
    unsorted.push_front(q);
    unsorted.push_front(p);
    check_list("构造乱序", unsorted, { 5, 1, 4, 2, 8, 0, 3 });
    unsorted.sort();
    check_list("sort()", unsorted, { 0, 1, 2, 3, 4, 5, 8 });
    unsorted.sort([](const widget& lhs, const widget& rhs) { return lhs.value > rhs.value; });
    check_list("sort(greater)", unsorted, { 8, 5, 4, 3, 2, 1, 0 });

    widget single{ 7 };
    utl::intrusive_forward_list<widget> one;
    one.push_front(single);
    one.sort();
    check_list("单元素 sort", one, { 7 });
    utl::intrusive_forward_list<widget> nothing;
    nothing.sort();
    check_bool("空容器 sort", nothing.empty());
}

void test_splice_merge()
{
    section("4. 跨容器 splice_after / merge（与 fixed_forward_list 的关键差异）");
    widget a{ 1 };
    widget b{ 2 };
    widget c{ 3 };
    widget d{ 4 };
    widget e{ 5 };
    widget f{ 6 };
    utl::intrusive_forward_list<widget> left;
    utl::intrusive_forward_list<widget> right;
    left.push_front(c);
    left.push_front(b);
    left.push_front(a);
    right.push_front(f);
    right.push_front(e);
    right.push_front(d);
    auto position = left.begin();
    left.splice_after(position, right);
    check_list("splice_after(pos, other) 整容器", left, { 1, 4, 5, 6, 2, 3 });
    check_bool("整容器 splice_after 后 other 为空", right.empty() && right.size() == 0);
    check_bool(
        "splice_after 不复制元素（d 地址不变）",
        std::addressof(*++left.begin()) == std::addressof(d)
    );

    right.splice_after(right.before_begin(), left, left.before_begin());
    check_list("单元素 splice_after 到另一容器", right, { 1 });
    check_list("单元素 splice_after 后源容器", left, { 4, 5, 6, 2, 3 });
    check_bool("单元素 splice_after 后仍指向原对象", std::addressof(right.front()) == std::addressof(a));

    auto first = left.before_begin();
    auto last = left.begin();
    ++last;
    ++last;
    right.splice_after(right.before_begin(), left, first, last);
    check_list("区间 splice_after", right, { 4, 5, 1 });
    check_list("区间 splice_after 后源容器", left, { 6, 2, 3 });
    check_size("跨容器 splice_after 后两侧 size", left.size() + right.size(), 6);

    widget m1{ 1 };
    widget m2{ 5 };
    widget m3{ 9 };
    widget n1{ 2 };
    widget n2{ 3 };
    widget n3{ 7 };
    utl::intrusive_forward_list<widget> odds;
    utl::intrusive_forward_list<widget> evens;
    odds.push_front(m3);
    odds.push_front(m2);
    odds.push_front(m1);
    evens.push_front(n3);
    evens.push_front(n2);
    evens.push_front(n1);
    odds.merge(evens);
    check_list("merge(other) 跨容器", odds, { 1, 2, 3, 5, 7, 9 });
    check_bool("merge 后 other 为空", evens.empty() && evens.size() == 0);
    check_size("merge 后 size()", odds.size(), 6);
    const widget* merged_last = nullptr;
    for (const widget& value : odds)
        merged_last = std::addressof(value);
    check_bool("merge 复用原节点（9 仍在链上）", merged_last == std::addressof(m3));

    widget g1{ 9 };
    widget g2{ 4 };
    widget g3{ 6 };
    widget g4{ 1 };
    utl::intrusive_forward_list<widget> lhs;
    utl::intrusive_forward_list<widget> rhs;
    lhs.push_front(g2);
    lhs.push_front(g1);
    rhs.push_front(g4);
    rhs.push_front(g3);
    lhs.merge(rhs, [](const widget& x, const widget& y) { return x.value > y.value; });
    check_list("merge(other, greater)", lhs, { 9, 6, 4, 1 });
    check_bool("merge(comp) 后 other 为空", rhs.empty());
}

void test_iterators()
{
    section("5. 迭代器遍历（forward iterator，无 --）");
    widget a{ 1 };
    widget b{ 2 };
    widget c{ 3 };
    utl::intrusive_forward_list<widget> list;
    list.push_front(c);
    list.push_front(b);
    list.push_front(a);
    int sum = 0;
    for (auto it = list.begin(); it != list.end(); ++it)
        sum += it->value;
    check_int("迭代器遍历求和", sum, 6);
    auto it = list.before_begin();
    ++it;
    check_int("before_begin() ++ 指向首元素", it->value, 1);
    check_size("std::distance", std::size_t(std::distance(list.begin(), list.end())), 3);
    const auto& const_ref = list;
    check_int("const_iterator 解引用", const_ref.begin()->value, 1);
    check_bool(
        "cbefore_begin() / cend() 可用",
        const_ref.cbefore_begin() != const_ref.cbegin() && const_ref.cend() != const_ref.cbegin()
    );
}

void test_swap()
{
    section("6. swap");
    widget a{ 1 };
    widget b{ 2 };
    widget c{ 3 };
    widget d{ 4 };
    utl::intrusive_forward_list<widget> lhs;
    utl::intrusive_forward_list<widget> rhs;
    lhs.push_front(b);
    lhs.push_front(a);
    rhs.push_front(d);
    rhs.push_front(c);
    lhs.swap(rhs);
    check_list("swap 后 lhs", lhs, { 3, 4 });
    check_list("swap 后 rhs", rhs, { 1, 2 });
    check_size("swap 后 size", rhs.size(), 2);
    check_bool(
        "swap 后元素仍归各自容器",
        std::addressof(rhs.front()) == std::addressof(a) && std::addressof(lhs.front()) == std::addressof(c)
    );
    using std::swap;
    swap(lhs, rhs);
    check_list("ADL swap 还原 lhs", lhs, { 1, 2 });
    check_list("ADL swap 还原 rhs", rhs, { 3, 4 });
    utl::intrusive_forward_list<widget> empty_side;
    lhs.swap(empty_side);
    check_bool("swap 空与非空（空侧）", lhs.empty() && lhs.size() == 0);
    check_list("swap 空与非空（非空侧）", empty_side, { 1, 2 });
    rhs.swap(rhs);
    check_bool("swap 同一对象无操作", rhs.size() == 2);
}

void test_custom_hook()
{
    section("7. 自定义 hook 派生类型：一个元素同时进两个容器");
    struct value_hook : utl::intrusive_forward_list_node {};
    struct tag_hook : utl::intrusive_forward_list_node {};
    struct item : value_hook, tag_hook
    {
        int value{ 0 };
        constexpr item() noexcept = default;
        explicit constexpr item(int v) noexcept : value{ v } {}
    };
    item one{ 1 };
    item two{ 2 };
    utl::intrusive_forward_list<item, value_hook> by_value;
    utl::intrusive_forward_list<item, tag_hook> by_tag;
    by_value.push_front(two);
    by_value.push_front(one);
    by_tag.push_front(two);
    check_size("两个容器各自持有元素", by_value.size() + by_tag.size(), 3);
    check_bool("one 只进 value 容器", by_value.size() == 2 && std::addressof(by_value.front()) == std::addressof(one));
    check_bool(
        "two 同时挂在两个容器",
        std::addressof(*++by_value.begin()) == std::addressof(two) &&
        std::addressof(by_tag.front()) == std::addressof(two)
    );
    by_value.clear();
    check_bool(
        "清一个容器不影响另一个",
        by_tag.size() == 1 && std::addressof(by_tag.front()) == std::addressof(two)
    );
    by_value.push_front(one);
    check_bool(
        "clear 后 value hook 可复用",
        by_value.size() == 1 && std::addressof(by_value.front()) == std::addressof(one)
    );
}

void test_constexpr_cases()
{
    section("8. constexpr 用例");
    check_bool("constexpr_intrusive_forward_list_ops() 返回 true", constexpr_intrusive_forward_list_ops());
    check_bool("迭代器是 forward_iterator", std::forward_iterator<widget_forward_list::iterator>);
}

void test_contract()
{
    section("9. 契约：不做 auto_unlink，析构无 assert");
    check_bool("容器析构为平凡（不做任何事）", std::is_trivially_destructible_v<widget_forward_list>);
    check_bool(
        "容器不拷贝 / 不移动元素",
        !std::is_copy_constructible_v<widget_forward_list> && !std::is_move_constructible_v<widget_forward_list>
    );
    check_bool(
        "没有 emplace_after / back / push_back / erase",
        !has_emplace_after<widget_forward_list> && !has_back<widget_forward_list> &&
        !has_push_back<widget_forward_list> && !has_erase<widget_forward_list>
    );
    check_bool(
        "hook 无虚析构（可平凡继承）",
        std::is_trivially_destructible_v<utl::intrusive_forward_list_node>
    );
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_13_intrusive_forward_list: intrusive_forward_list 的侵入式 hook、跨容器 splice_after / merge 与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(intrusive_forward_list<widget>) = %zu, sizeof(widget) = %zu\n",
        sizeof(widget_forward_list), sizeof(widget)
    );

    test_insert_erase_after();
    test_front_ops();
    test_algorithms();
    test_splice_merge();
    test_iterators();
    test_swap();
    test_custom_hook();
    test_constexpr_cases();
    test_contract();

    printf(
        "\n  契约提示：元素被销毁时仍挂在链上属于 UB；库不做 auto_unlink，析构里也没有 assert。\n"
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
