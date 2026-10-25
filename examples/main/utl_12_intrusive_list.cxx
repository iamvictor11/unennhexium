// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_12_intrusive_list —— 检验 kawaii::utl::intrusive_list 的侵入式 hook、跨容器 splice / merge 与 constexpr 支持
//
//   1. push_back / push_front / pop_* / front / back / size
//   2. insert / erase（含区间）/ clear 后元素仍在（可复用）
//   3. reverse / remove / remove_if / unique / sort
//   4. 跨容器 splice / merge（与 fixed_list 的关键差异）
//   5. 迭代器遍历与 --
//   6. swap
//   7. 自定义 hook 派生类型：一个元素同时进两个容器
//   8. constexpr 用例
//   9. 契约：不做 auto_unlink，析构无 assert（不写会 UB 的用例）

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_intrusive_list.hxx"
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

struct widget : utl::intrusive_list_node
{
    int value{ 0 };
    constexpr widget() noexcept = default;
    constexpr widget(int v) noexcept : value{ v } {}
    friend constexpr bool operator==(const widget& lhs, const widget& rhs) noexcept { return lhs.value == rhs.value; }
    friend constexpr bool operator<(const widget& lhs, const widget& rhs) noexcept { return lhs.value < rhs.value; }
};

namespace
{
using widget_list = utl::intrusive_list<widget>;

template <typename List>
concept has_emplace_front = requires (List& list) { list.emplace_front(); };

template <typename List>
concept has_emplace_back = requires (List& list) { list.emplace_back(); };

template <typename List>
concept has_assign = requires (List& list, std::size_t count, typename List::value_type& value) { list.assign(count, value); };

template <typename List>
concept has_resize = requires (List& list, std::size_t count) { list.resize(count); };

constexpr bool constexpr_intrusive_list_ops() noexcept
{
    widget items[4]{ { 2 }, { 1 }, { 4 }, { 3 } };
    utl::intrusive_list<widget> list;
    list.push_back(items[0]);
    list.push_back(items[1]);
    list.push_front(items[2]);
    list.push_front(items[3]);
    if (list.size() != 4 || list.front().value != 3 || list.back().value != 1)
        return false;
    list.sort();
    if (list.front().value != 1 || list.back().value != 4)
        return false;
    list.reverse();
    if (list.front().value != 4 || list.back().value != 1)
        return false;
    auto position = list.begin();
    ++position;
    ++position;
    list.erase(position);
    if (list.size() != 3 || list.back().value != 1)
        return false;
    widget extra{ 9 };
    list.insert(list.begin(), extra);
    if (list.size() != 4 || list.front().value != 9)
        return false;
    widget others[2]{ { 0 }, { 5 } };
    utl::intrusive_list<widget> other;
    other.push_back(others[0]);
    other.push_back(others[1]);
    list.splice(list.end(), other);
    if (list.size() != 6 || !other.empty() || list.back().value != 5)
        return false;
    int values[6]{};
    int count = 0;
    for (auto it = list.begin(); it != list.end(); ++it)
        values[count++] = it->value;
    if (count != 6 || values[0] != 9 || values[1] != 4 || values[2] != 3 || values[3] != 1 || values[4] != 0 || values[5] != 5)
        return false;
    list.clear();
    return list.empty() && list.size() == 0;
}

static_assert(std::is_same_v<widget_list::value_type, widget>);
static_assert(std::is_same_v<widget_list::node_type, utl::intrusive_list_node>);
static_assert(std::is_same_v<widget_list::size_type, std::size_t>);
static_assert(std::is_same_v<widget_list::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<widget_list::reference, widget&>);
static_assert(std::is_same_v<widget_list::const_reference, const widget&>);
static_assert(std::is_same_v<widget_list::pointer, widget*>);
static_assert(std::is_same_v<widget_list::const_pointer, const widget*>);
static_assert(std::is_same_v<widget_list::reverse_iterator, std::reverse_iterator<widget_list::iterator> >);
static_assert(std::is_same_v<widget_list::const_reverse_iterator, std::reverse_iterator<widget_list::const_iterator> >);
static_assert(std::bidirectional_iterator<widget_list::iterator>);
static_assert(std::bidirectional_iterator<widget_list::const_iterator>);
static_assert(std::convertible_to<widget_list::iterator, widget_list::const_iterator>);
static_assert(std::is_nothrow_default_constructible_v<widget_list>);
static_assert(!std::is_copy_constructible_v<widget_list>);
static_assert(!std::is_move_constructible_v<widget_list>);
static_assert(std::is_trivially_destructible_v<widget_list>);
static_assert(!has_emplace_front<widget_list> && !has_emplace_back<widget_list>);
static_assert(!has_assign<widget_list> && !has_resize<widget_list>);
static_assert(noexcept(std::declval<widget_list&>().push_back(std::declval<widget&>())));
static_assert(noexcept(std::declval<widget_list&>().push_front(std::declval<widget&>())));
static_assert(noexcept(std::declval<widget_list&>().pop_front()));
static_assert(noexcept(std::declval<widget_list&>().pop_back()));
static_assert(noexcept(std::declval<widget_list&>().clear()));
static_assert(noexcept(std::declval<widget_list&>().reverse()));
static_assert(noexcept(std::declval<widget_list&>().erase(std::declval<widget_list::const_iterator>())));
static_assert(noexcept(std::declval<widget_list&>().insert(
    std::declval<widget_list::const_iterator>(),
    std::declval<widget&>()
)));
static_assert(noexcept(std::declval<widget_list&>().swap(std::declval<widget_list&>())));
static_assert(noexcept(std::declval<widget_list&>().splice(
    std::declval<widget_list::const_iterator>(),
    std::declval<widget_list&>()
)));
static_assert(noexcept(std::declval<widget_list&>().splice(
    std::declval<widget_list::const_iterator>(),
    std::declval<widget_list&>(),
    std::declval<widget_list::const_iterator>()
)));
static_assert(noexcept(std::declval<widget_list&>().splice(
    std::declval<widget_list::const_iterator>(),
    std::declval<widget_list&>(),
    std::declval<widget_list::const_iterator>(),
    std::declval<widget_list::const_iterator>()
)));
static_assert(noexcept(std::declval<widget_list&>().merge(std::declval<widget_list&>())));
static_assert(!noexcept(std::declval<widget_list&>().merge(
    std::declval<widget_list&>(),
    [](const widget&, const widget&) { return false; }
)));
static_assert(requires (widget_list list) { list.splice(list.begin(), list); });
static_assert(requires (widget_list list) { list.splice(list.begin(), list, list.begin()); });
static_assert(requires (widget_list list) { list.splice(list.begin(), list, list.begin(), list.end()); });
static_assert(requires (widget_list list) { list.remove(list.front()); });
static_assert(constexpr_intrusive_list_ops());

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

void test_push_pop()
{
    section("1. push_back / push_front / pop_* / front / back / size");
    widget a{ 1 };
    widget b{ 2 };
    widget c{ 3 };
    utl::intrusive_list<widget> list;
    check_bool("空容器 empty / size", list.empty() && list.size() == 0);
    list.push_back(a);
    list.push_back(c);
    list.push_front(b);
    check_list("push_back ×2 + push_front", list, { 2, 1, 3 });
    check_int("front()", list.front().value, 2);
    check_int("back()", list.back().value, 3);
    check_size("size()", list.size(), 3);
    list.pop_front();
    check_list("pop_front", list, { 1, 3 });
    list.push_back(b);
    check_bool(
        "pop_front 后 b 可重新插入",
        list.size() == 3 && std::addressof(list.back()) == std::addressof(b)
    );
    list.pop_back();
    list.pop_back();
    check_list("pop_back", list, { 1 });
    check_size("pop_back 后 size()", list.size(), 1);
    check_bool("容器只存视图（front 地址即外部对象）", std::addressof(list.front()) == std::addressof(a));

    widget items[3]{ { 4 }, { 5 }, { 6 } };
    {
        utl::intrusive_list<widget> ranged{ items, items + 3 };
        check_list("(first, last) 构造：不复制元素", ranged, { 4, 5, 6 });
        check_bool("区间构造逐个 push_back", ranged.size() == 3 && std::addressof(ranged.front()) == std::addressof(items[0]));
    }
}

void test_insert_erase_clear()
{
    section("2. insert / erase（含区间）/ clear 后元素仍在");
    widget a{ 1 };
    widget b{ 2 };
    widget c{ 3 };
    widget d{ 4 };
    widget e{ 5 };
    utl::intrusive_list<widget> list;
    list.push_back(a);
    list.push_back(d);
    auto position = list.begin();
    ++position;
    auto inserted = list.insert(position, b);
    check_int("insert 返回新元素的迭代器", inserted->value, 2);
    check_list("insert(pos, value)", list, { 1, 2, 4 });
    auto next = list.erase(inserted);
    check_int("erase(pos) 返回下一元素", next->value, 4);
    list.push_back(b);
    check_bool(
        "erase 后 b 可重新插入",
        list.size() == 3 && std::addressof(list.back()) == std::addressof(b)
    );
    list.pop_back();
    list.push_back(c);
    list.push_back(e);
    check_list("push_back c / e", list, { 1, 4, 3, 5 });
    auto first = list.begin();
    ++first;
    auto last = first;
    ++last;
    ++last;
    auto after = list.erase(first, last);
    check_int("erase(first, last) 返回 last", after->value, 5);
    check_list("erase(first, last)", list, { 1, 5 });
    list.push_back(c);
    list.push_back(d);
    check_list("区间 erase 后 c / d 可重新插入", list, { 1, 5, 3, 4 });
    list.pop_back();
    list.pop_back();
    list.clear();
    check_bool("clear 后为空", list.empty() && list.size() == 0);
    list.push_back(a);
    list.push_back(e);
    check_list("clear 后复用被摘下的元素", list, { 1, 5 });
}

void test_algorithms()
{
    section("3. reverse / remove / remove_if / unique / sort");
    widget a{ 1 };
    widget b{ 2 };
    widget c{ 3 };
    widget d{ 4 };
    utl::intrusive_list<widget> list;
    list.push_back(a);
    list.push_back(b);
    list.push_back(c);
    list.push_back(d);
    list.reverse();
    check_list("reverse", list, { 4, 3, 2, 1 });
    list.reverse();
    check_list("reverse 两次还原", list, { 1, 2, 3, 4 });
    list.remove(c);
    check_list("remove(c) 按地址摘除", list, { 1, 2, 4 });
    list.push_back(c);
    check_bool(
        "remove 后 c 可重新插入",
        list.size() == 4 && std::addressof(list.back()) == std::addressof(c)
    );
    list.remove(c);
    list.remove_if([](const widget& value) { return value.value % 2 != 0; });
    check_list("remove_if(odd)", list, { 2, 4 });

    widget x{ 1 };
    widget y{ 1 };
    widget z{ 2 };
    utl::intrusive_list<widget> repeated;
    repeated.push_back(x);
    repeated.push_back(y);
    repeated.push_back(z);
    repeated.unique();
    check_list("unique()", repeated, { 1, 2 });

    widget p{ 5 };
    widget q{ 1 };
    widget r{ 4 };
    widget s{ 2 };
    widget t{ 8 };
    widget u{ 0 };
    widget v{ 3 };
    utl::intrusive_list<widget> unsorted;
    unsorted.push_back(p);
    unsorted.push_back(q);
    unsorted.push_back(r);
    unsorted.push_back(s);
    unsorted.push_back(t);
    unsorted.push_back(u);
    unsorted.push_back(v);
    unsorted.sort();
    check_list("sort()", unsorted, { 0, 1, 2, 3, 4, 5, 8 });
    unsorted.sort([](const widget& lhs, const widget& rhs) { return lhs.value > rhs.value; });
    check_list("sort(greater)", unsorted, { 8, 5, 4, 3, 2, 1, 0 });

    widget single{ 7 };
    utl::intrusive_list<widget> one;
    one.push_back(single);
    one.sort();
    check_list("单元素 sort", one, { 7 });
    utl::intrusive_list<widget> nothing;
    nothing.sort();
    check_bool("空容器 sort", nothing.empty());
}

void test_splice_merge()
{
    section("4. 跨容器 splice / merge（与 fixed_list 的关键差异）");
    widget a{ 1 };
    widget c{ 3 };
    widget e{ 5 };
    widget b{ 2 };
    widget d{ 4 };
    widget f{ 6 };
    utl::intrusive_list<widget> left;
    utl::intrusive_list<widget> right;
    left.push_back(a);
    left.push_back(c);
    left.push_back(e);
    right.push_back(b);
    right.push_back(d);
    right.push_back(f);

    left.splice(left.end(), right);
    check_list("splice(pos, other) 整容器", left, { 1, 3, 5, 2, 4, 6 });
    check_bool("整容器 splice 后 other 为空", right.empty() && right.size() == 0);
    auto fourth = left.begin();
    ++fourth;
    ++fourth;
    ++fourth;
    check_bool("splice 不复制元素（b 地址不变）", std::addressof(*fourth) == std::addressof(b));

    auto middle = left.begin();
    ++middle;
    right.splice(right.end(), left, middle);
    check_list("单元素 splice 到另一容器", right, { 3 });
    check_list("单元素 splice 后源容器", left, { 1, 5, 2, 4, 6 });
    check_bool("单元素 splice 后仍指向原对象", std::addressof(right.front()) == std::addressof(c));

    auto first = left.begin();
    ++first;
    auto last = first;
    ++last;
    ++last;
    right.splice(right.end(), left, first, last);
    check_list("区间 splice", right, { 3, 5, 2 });
    check_list("区间 splice 后源容器", left, { 1, 4, 6 });
    check_size("跨容器 splice 后两侧 size", left.size() + right.size(), 6);

    widget m1{ 1 };
    widget m2{ 5 };
    widget m3{ 9 };
    widget n1{ 2 };
    widget n2{ 3 };
    widget n3{ 7 };
    utl::intrusive_list<widget> odds;
    utl::intrusive_list<widget> evens;
    odds.push_back(m1);
    odds.push_back(m2);
    odds.push_back(m3);
    evens.push_back(n1);
    evens.push_back(n2);
    evens.push_back(n3);
    odds.merge(evens);
    check_list("merge(other) 跨容器", odds, { 1, 2, 3, 5, 7, 9 });
    check_bool("merge 后 other 为空", evens.empty() && evens.size() == 0);
    check_size("merge 后 size()", odds.size(), 6);
    check_bool("merge 复用原节点（m3 地址仍在）", std::addressof(odds.back()) == std::addressof(m3));

    widget g1{ 9 };
    widget g2{ 4 };
    widget g3{ 6 };
    widget g4{ 1 };
    utl::intrusive_list<widget> lhs;
    utl::intrusive_list<widget> rhs;
    lhs.push_back(g1);
    lhs.push_back(g2);
    rhs.push_back(g3);
    rhs.push_back(g4);
    lhs.merge(rhs, [](const widget& x, const widget& y) { return x.value > y.value; });
    check_list("merge(other, greater)", lhs, { 9, 6, 4, 1 });
    check_bool("merge(comp) 后 other 为空", rhs.empty());
}

void test_iterators()
{
    section("5. 迭代器遍历与 --");
    widget a{ 1 };
    widget b{ 2 };
    widget c{ 3 };
    utl::intrusive_list<widget> list;
    list.push_back(a);
    list.push_back(b);
    list.push_back(c);
    int sum = 0;
    for (auto it = list.begin(); it != list.end(); ++it)
        sum += it->value;
    check_int("迭代器遍历求和", sum, 6);
    auto it = list.end();
    --it;
    check_int("--end() 指向末元素", it->value, 3);
    --it;
    check_int("再 -- 指向中间元素", it->value, 2);
    auto rit = list.rbegin();
    check_int("rbegin()", rit->value, 3);
    ++rit;
    check_int("++rbegin()", rit->value, 2);
    check_size("std::distance", std::size_t(std::distance(list.begin(), list.end())), 3);
    const auto& const_ref = list;
    check_int("const_iterator 解引用", const_ref.begin()->value, 1);
    check_int("crbegin() 指向末元素", const_ref.crbegin()->value, 3);
    check_size(
        "crbegin() / crend() 距离",
        std::size_t(std::distance(const_ref.crbegin(), const_ref.crend())),
        3
    );
}

void test_swap()
{
    section("6. swap");
    widget a{ 1 };
    widget b{ 2 };
    widget c{ 3 };
    widget d{ 4 };
    utl::intrusive_list<widget> lhs;
    utl::intrusive_list<widget> rhs;
    lhs.push_back(a);
    lhs.push_back(b);
    rhs.push_back(c);
    rhs.push_back(d);
    lhs.swap(rhs);
    check_list("swap 后 lhs", lhs, { 3, 4 });
    check_list("swap 后 rhs", rhs, { 1, 2 });
    check_size("swap 后 size", lhs.size(), 2);
    check_bool(
        "swap 后元素仍归各自容器",
        std::addressof(lhs.front()) == std::addressof(c) && std::addressof(rhs.front()) == std::addressof(a)
    );
    using std::swap;
    swap(lhs, rhs);
    check_list("ADL swap 还原 lhs", lhs, { 1, 2 });
    check_list("ADL swap 还原 rhs", rhs, { 3, 4 });
    utl::intrusive_list<widget> empty_side;
    lhs.swap(empty_side);
    check_bool("swap 空与非空（空侧）", lhs.empty() && lhs.size() == 0);
    check_list("swap 空与非空（非空侧）", empty_side, { 1, 2 });
    rhs.swap(rhs);
    check_bool("swap 同一对象无操作", rhs.size() == 2);
}

void test_custom_hook()
{
    section("7. 自定义 hook 派生类型：一个元素同时进两个容器");
    struct value_hook : utl::intrusive_list_node {};
    struct tag_hook : utl::intrusive_list_node {};
    struct item : value_hook, tag_hook
    {
        int value{ 0 };
        constexpr item() noexcept = default;
        explicit constexpr item(int v) noexcept : value{ v } {}
    };
    item one{ 1 };
    item two{ 2 };
    utl::intrusive_list<item, value_hook> by_value;
    utl::intrusive_list<item, tag_hook> by_tag;
    by_value.push_back(one);
    by_value.push_back(two);
    by_tag.push_back(two);
    check_size("两个容器各自持有元素", by_value.size() + by_tag.size(), 3);
    check_bool(
        "one 只进 value 容器",
        by_value.size() == 2 && std::addressof(by_value.front()) == std::addressof(one) &&
        std::addressof(by_value.back()) == std::addressof(two)
    );
    check_bool(
        "two 同时挂在两个容器",
        std::addressof(by_value.back()) == std::addressof(two) &&
        std::addressof(by_tag.front()) == std::addressof(two)
    );
    by_value.clear();
    check_bool(
        "清一个容器不影响另一个",
        by_tag.size() == 1 && std::addressof(by_tag.front()) == std::addressof(two)
    );
    by_value.push_back(two);
    check_bool(
        "clear 后 value hook 可复用",
        by_value.size() == 1 && std::addressof(by_value.front()) == std::addressof(two)
    );
}

void test_constexpr_cases()
{
    section("8. constexpr 用例");
    check_bool("constexpr_intrusive_list_ops() 返回 true", constexpr_intrusive_list_ops());
    check_bool("迭代器 / 容器声明为 constexpr", std::bidirectional_iterator<widget_list::iterator>);
}

void test_contract()
{
    section("9. 契约：不做 auto_unlink，析构无 assert");
    check_bool("容器析构为平凡（不做任何事）", std::is_trivially_destructible_v<widget_list>);
    check_bool(
        "容器不拷贝 / 不移动元素",
        !std::is_copy_constructible_v<widget_list> && !std::is_move_constructible_v<widget_list>
    );
    check_bool(
        "没有 emplace / assign / resize",
        !has_emplace_front<widget_list> && !has_assign<widget_list> && !has_resize<widget_list>
    );
    check_bool("hook 无虚析构（可平凡继承）", std::is_trivially_destructible_v<utl::intrusive_list_node>);
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_12_intrusive_list: intrusive_list 的侵入式 hook、跨容器 splice / merge 与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(intrusive_list<widget>) = %zu, sizeof(widget) = %zu\n",
        sizeof(widget_list), sizeof(widget)
    );

    test_push_pop();
    test_insert_erase_clear();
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
