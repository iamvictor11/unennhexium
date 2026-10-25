// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_06_fixed_forward_list —— 检验 kawaii::utl::fixed_forward_list 的 std::forward_list 兼容接口、内联节点池与 constexpr 支持
//
//   1. before_begin / insert_after / erase_after
//   2. push_front / pop_front / front（含 std::string）
//   3. reverse / remove / unique / sort
//   4. 拷贝 / 移动 / 交换 / 比较
//   5. constexpr 用例
//   6. size() 与 splice_after / merge（同池：仅同一对象）

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_fixed_forward_list.hxx"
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

template <typename T, std::size_t N> using fixed_forward_list = utl::fixed_forward_list<T, N>;

namespace
{
using int_forward_list = fixed_forward_list<int, 8>;

constexpr auto make_int_forward_list() noexcept
{
    int_forward_list list;
    list.push_front(3);
    list.push_front(2);
    list.push_front(1);
    return list;
}

template <typename List>
constexpr std::size_t count_of(const List& list) noexcept
{
    std::size_t count = 0;
    for (auto it = list.begin(); it != list.end(); ++it)
        ++count;
    return count;
}

constexpr bool constexpr_forward_list_ops() noexcept
{
    auto list = make_int_forward_list();
    if (list.empty() || list.size() != 3 || list.capacity() != 8 || list.max_size() != 8)
        return false;
    if (list.front() != 1 || count_of(list) != 3)
        return false;

    list.insert_after(list.before_begin(), 0);
    if (list.front() != 0 || count_of(list) != 4)
        return false;

    auto position = list.before_begin();
    ++position;
    ++position;
    if (*position != 1)
        return false;
    list.insert_after(position, 9);
    auto inserted = position;
    ++inserted;
    if (*inserted != 9 || count_of(list) != 5)
        return false;
    inserted = list.erase_after(position);
    if (*inserted != 2 || count_of(list) != 4)
        return false;

    list.push_front(-1);
    if (list.front() != -1 || count_of(list) != 5)
        return false;
    list.pop_front();
    if (list.front() != 0 || count_of(list) != 4)
        return false;

    list.reverse();
    if (list.front() != 3)
        return false;
    list.sort();
    if (list.front() != 0)
        return false;
    list.remove(2);
    if (count_of(list) != 3)
        return false;
    list.unique();
    if (count_of(list) != 3)
        return false;
    list.clear();
    return list.empty() && list.size() == 0;
}

constexpr bool constexpr_forward_list_copy_and_compare() noexcept
{
    const int_forward_list a{ 1, 2, 3 };
    const int_forward_list b{ 1, 2, 3 };
    const int_forward_list c{ 1, 2, 4 };
    if (!(a == b) || a == c)
        return false;
    if (!(a < c) || !(c > a) || !(a <= b) || (a >= c))
        return false;
    int_forward_list d{ a };
    if (!(d == a))
        return false;
    int_forward_list e{ std::move(d) };
    if (!(e == a) || !d.empty())
        return false;
    return true;
}

constexpr bool constexpr_forward_list_splice_and_merge() noexcept
{
    int_forward_list list{ 1, 2, 3, 4, 5 };
    if (list.size() != 5)
        return false;
    auto before_last = list.begin();
    ++before_last;
    ++before_last;
    ++before_last;
    list.splice_after(list.before_begin(), list, before_last);
    if (list.size() != 5 || list.front() != 5)
        return false;
    list.splice_after(list.before_begin(), list);
    if (list.size() != 5 || list.front() != 5)
        return false;
    int_forward_list sorted{ 1, 3, 5, 7 };
    sorted.merge(sorted);
    sorted.merge(sorted, std::less<int>{});
    return sorted.size() == 4 && sorted.front() == 1;
}

static_assert(std::is_same_v<int_forward_list::value_type, int>);
static_assert(std::is_same_v<int_forward_list::size_type, std::size_t>);
static_assert(std::is_same_v<int_forward_list::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<int_forward_list::reference, int&>);
static_assert(std::is_same_v<int_forward_list::const_reference, const int&>);
static_assert(std::is_same_v<int_forward_list::pointer, int*>);
static_assert(std::is_same_v<int_forward_list::const_pointer, const int*>);
static_assert(std::forward_iterator<int_forward_list::iterator>);
static_assert(std::forward_iterator<int_forward_list::const_iterator>);
static_assert(!std::bidirectional_iterator<int_forward_list::iterator>);
static_assert(std::convertible_to<int_forward_list::iterator, int_forward_list::const_iterator>);
static_assert(std::is_same_v<std::iterator_traits<int_forward_list::iterator>::iterator_category, std::forward_iterator_tag>);
static_assert(std::is_same_v<std::iterator_traits<int_forward_list::iterator>::value_type, int>);
static_assert(std::is_nothrow_default_constructible_v<int_forward_list>);
static_assert(!std::is_trivially_copyable_v<int_forward_list>);
static_assert(requires (int_forward_list list) { list.size(); });
template <typename List>
concept has_back_member = requires (List& list) { list.back(); };

template <typename List>
concept has_push_back_member = requires (List& list, int value) { list.push_back(value); };

template <typename List>
concept has_erase_member = requires (List& list, typename List::const_iterator position) { list.erase(position); };

static_assert(!has_back_member<int_forward_list>);
static_assert(!has_push_back_member<int_forward_list>);
static_assert(!has_erase_member<int_forward_list>);
static_assert(requires (int_forward_list list) { list.splice_after(list.before_begin(), list); });
static_assert(requires (int_forward_list list) { list.splice_after(list.before_begin(), list, list.before_begin()); });
static_assert(requires (int_forward_list list) { list.splice_after(list.before_begin(), list, list.before_begin(), list.end()); });
static_assert(requires (int_forward_list list) { list.merge(list); });
static_assert(requires (int_forward_list list) { list.merge(list, std::less<int>{}); });
static_assert(noexcept(std::declval<int_forward_list&>().merge(std::declval<int_forward_list&>())));
static_assert(constexpr_forward_list_ops());
static_assert(constexpr_forward_list_copy_and_compare());
static_assert(constexpr_forward_list_splice_and_merge());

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
void check_forward_list(const char* label, const List& list, std::initializer_list<int> want)
{
    std::vector<int> got;
    for (const auto& value : list)
        got.push_back(int(value));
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
    fixed_forward_list<int, 12> list;
    check_bool("空容器 begin() == end()", list.begin() == list.end());
    check_bool("空容器 before_begin() != begin()", list.before_begin() != list.begin());

    list.insert_after(list.before_begin(), 2);
    list.insert_after(list.before_begin(), 1);
    check_forward_list("insert_after(before_begin) 两次", list, { 1, 2 });

    auto position = list.begin();
    list.insert_after(position, 3);
    check_forward_list("insert_after(begin())", list, { 1, 3, 2 });

    auto last_inserted = list.insert_after(position, std::size_t{ 2 }, 4);
    check_int("insert_after(pos, count, value) 返回末位", *++last_inserted, 3);
    check_forward_list("insert_after(pos, count, value)", list, { 1, 4, 4, 3, 2 });

    list.insert_after(position, { 7, 8 });
    check_forward_list("insert_after(pos, initializer_list)", list, { 1, 7, 8, 4, 4, 3, 2 });

    const std::vector<int> tail{ 30, 31 };
    list.insert_after(list.begin(), tail.begin(), tail.end());
    check_forward_list("insert_after(pos, first, last)", list, { 1, 30, 31, 7, 8, 4, 4, 3, 2 });

    auto erased = list.erase_after(list.before_begin());
    check_int("erase_after(before_begin()) 返回下一元素", *erased, 30);
    check_forward_list("erase_after(before_begin())", list, { 30, 31, 7, 8, 4, 4, 3, 2 });

    auto first = list.begin();
    auto last = first;
    ++last;
    ++last;
    list.erase_after(first, last);
    check_forward_list("erase_after(first, last)", list, { 30, 7, 8, 4, 4, 3, 2 });

    list.erase_after(list.begin());
    check_forward_list("erase_after(pos)", list, { 30, 8, 4, 4, 3, 2 });

    const std::size_t total = count_of(list);
    check_size("遍历计数", total, 6);
}

void test_front_ops()
{
    section("2. push_front / pop_front / front（含 std::string）");
    fixed_forward_list<int, 8> list;
    for (int value = 1; value <= 5; ++value)
        list.push_front(value);
    check_forward_list("push_front 五次", list, { 5, 4, 3, 2, 1 });
    check_int("front()", list.front(), 5);

    list.pop_front();
    check_forward_list("pop_front", list, { 4, 3, 2, 1 });
    check_int("pop_front 后 front()", list.front(), 4);

    list.emplace_front(9);
    check_forward_list("emplace_front", list, { 9, 4, 3, 2, 1 });

    list.resize(3);
    check_forward_list("resize 变小", list, { 9, 4, 3 });
    check_size("resize 变小后元素个数", count_of(list), 3);
    list.resize(5, 6);
    check_forward_list("resize 变大（带值）", list, { 9, 4, 3, 6, 6 });

    list.assign(std::size_t{ 2 }, 8);
    check_forward_list("assign(count, value)", list, { 8, 8 });
    list.assign({ 1, 2, 3 });
    check_forward_list("assign(initializer_list)", list, { 1, 2, 3 });
    const std::vector<int> source{ 4, 5 };
    list.assign(source.begin(), source.end());
    check_forward_list("assign(first, last)", list, { 4, 5 });

    fixed_forward_list<std::string, 4> names;
    names.push_front(std::string{ "b" });
    names.push_front(std::string{ "a" });
    check_bool("string push_front / front", names.front() == "a");
    names.emplace_front(3, 'x');
    check_bool("string emplace_front", names.front() == "xxx");
    names.pop_front();
    check_bool("string pop_front", names.front() == "a");
    names.insert_after(names.before_begin(), std::string{ "z" });
    check_bool("string insert_after", names.front() == "z");
    names.clear();
    check_bool("string clear", names.empty());
}

void test_algorithms()
{
    section("3. reverse / remove / unique / sort");
    fixed_forward_list<int, 8> list{ 1, 2, 3, 4 };
    list.reverse();
    check_forward_list("reverse", list, { 4, 3, 2, 1 });
    list.reverse();
    check_forward_list("reverse 两次还原", list, { 1, 2, 3, 4 });

    fixed_forward_list<int, 8> repeated{ 1, 1, 2, 2, 2, 3 };
    repeated.unique();
    check_forward_list("unique()", repeated, { 1, 2, 3 });
    repeated.assign({ 1, 2, 4, 5, 7 });
    repeated.unique([](int lhs, int rhs) { return rhs - lhs <= 1; });
    check_forward_list("unique(pred)", repeated, { 1, 4, 7 });

    fixed_forward_list<int, 8> values{ 1, 2, 3, 2, 4 };
    values.remove(2);
    check_forward_list("remove(2)", values, { 1, 3, 4 });
    values.remove_if([](int value) { return value % 2 != 0; });
    check_forward_list("remove_if(odd)", values, { 4 });

    fixed_forward_list<int, 12> unsorted{ 5, 1, 4, 2, 8, 0, 3 };
    unsorted.sort();
    check_forward_list("sort()", unsorted, { 0, 1, 2, 3, 4, 5, 8 });
    unsorted.sort([](int lhs, int rhs) { return lhs > rhs; });
    check_forward_list("sort(greater)", unsorted, { 8, 5, 4, 3, 2, 1, 0 });

    fixed_forward_list<int, 4> single{ 7 };
    single.sort();
    check_forward_list("单元素 sort", single, { 7 });
    fixed_forward_list<int, 4> nothing;
    nothing.sort();
    check_forward_list("空列表 sort", nothing, {});
}

void test_copy_move_swap()
{
    section("4. 拷贝 / 移动 / 交换 / 比较");
    fixed_forward_list<int, 4> a{ 1, 2, 3 };
    fixed_forward_list<int, 4> b{ 1, 2, 3 };
    fixed_forward_list<int, 4> c{ 4, 5 };
    check_bool("拷贝构造相等", fixed_forward_list<int, 4>{ a } == a);
    check_bool("operator== 相等", a == b);
    check_bool("operator!= 不等", a != c);
    check_bool("operator< 字典序", !(c < a) && (a < c));

    b = c;
    check_forward_list("拷贝赋值", b, { 4, 5 });
    fixed_forward_list<int, 4> d{ 9 };
    d = std::move(b);
    check_forward_list("移动赋值搬走内容", d, { 4, 5 });
    check_bool("移动赋值后源为空", b.empty());

    fixed_forward_list<int, 4> e{ 1, 2, 3 };
    fixed_forward_list<int, 4> f{ 7 };
    e.swap(f);
    check_forward_list("swap 短的一方", f, { 1, 2, 3 });
    check_forward_list("swap 长的一方", e, { 7 });
    using std::swap;
    swap(e, f);
    check_forward_list("ADL swap 还原", e, { 1, 2, 3 });
    check_forward_list("ADL swap 另一方", f, { 7 });

    fixed_forward_list<int, 4> empty_side;
    fixed_forward_list<int, 4> three{ 1, 2, 3 };
    empty_side.swap(three);
    check_forward_list("swap 空与非空（空侧）", empty_side, { 1, 2, 3 });
    check_bool("swap 空与非空（非空侧变空）", three.empty());

    check_bool("capacity / max_size", a.capacity() == 4 && a.max_size() == 4);
    check_bool("empty() 与 front() 一致性", !a.empty() && a.front() == 1);
}

void test_constexpr_cases()
{
    section("5. constexpr 用例（int）");
    check_size("constexpr 结果元素个数", count_of(make_int_forward_list()), 3);
    check_forward_list("constexpr 结果内容", make_int_forward_list(), { 1, 2, 3 });
    check_bool("constexpr_forward_list_ops() 返回 true", constexpr_forward_list_ops());
    check_bool(
        "constexpr_forward_list_copy_and_compare() 返回 true",
        constexpr_forward_list_copy_and_compare()
    );
    check_bool(
        "before_begin / cbefore_begin / end 为 noexcept",
        noexcept(std::declval<int_forward_list&>().before_begin()) &&
        noexcept(std::declval<const int_forward_list&>().cbefore_begin()) &&
        noexcept(std::declval<const int_forward_list&>().end())
    );
    check_bool(
        "push_front / pop_front / front 为 noexcept 接口",
        noexcept(std::declval<int_forward_list&>().pop_front()) &&
        noexcept(std::declval<int_forward_list&>().front()) &&
        noexcept(std::declval<int_forward_list&>().clear())
    );
    check_bool("节点池内联（sizeof 随容量增长）",
        sizeof(fixed_forward_list<int, 16>) > sizeof(fixed_forward_list<int, 8>));
}

void test_size_and_splice()
{
    section("6. size() 与 splice_after / merge（同对象）");
    fixed_forward_list<int, 8> list{ 1, 2, 3, 4, 5 };
    check_size("size()", list.size(), 5);
    check_bool("size() 与遍历计数一致", list.size() == count_of(list) && !list.empty());

    auto before_last = list.begin();
    ++before_last;
    ++before_last;
    ++before_last;
    list.splice_after(list.before_begin(), list, before_last);
    check_forward_list("splice_after 单元素到开头", list, { 5, 1, 2, 3, 4 });
    check_size("splice_after 单元素后 size()", list.size(), 5);

    auto first = list.begin();
    ++first;
    auto last = first;
    ++last;
    ++last;
    list.splice_after(list.before_begin(), list, first, last);
    check_forward_list("splice_after 区间到开头", list, { 2, 5, 1, 3, 4 });

    auto stable = list.begin();
    ++stable;
    auto predecessor = list.before_begin();
    ++predecessor;
    list.splice_after(list.before_begin(), list, predecessor);
    check_int("splice_after 后迭代器仍有效", *stable, 5);
    check_forward_list("splice_after 移动迭代器所指元素", list, { 5, 2, 1, 3, 4 });

    fixed_forward_list<int, 8> snapshot{ list };
    list.splice_after(list.before_begin(), list);
    check_bool("splice_after 整容器同对象无操作", list == snapshot);

    fixed_forward_list<int, 8> sorted{ 1, 3, 5, 7 };
    sorted.merge(sorted);
    check_forward_list("merge 同对象无操作", sorted, { 1, 3, 5, 7 });
    sorted.merge(sorted, [](int lhs, int rhs) { return lhs < rhs; });
    check_forward_list("merge(comp) 同对象无操作", sorted, { 1, 3, 5, 7 });

    check_bool(
        "size / splice_after / merge 为 noexcept",
        noexcept(std::declval<const int_forward_list&>().size()) &&
        noexcept(std::declval<int_forward_list&>().splice_after(
            std::declval<int_forward_list::const_iterator>(),
            std::declval<int_forward_list&>()
        )) &&
        noexcept(std::declval<int_forward_list&>().splice_after(
            std::declval<int_forward_list::const_iterator>(),
            std::declval<int_forward_list&>(),
            std::declval<int_forward_list::const_iterator>()
        )) &&
        noexcept(std::declval<int_forward_list&>().splice_after(
            std::declval<int_forward_list::const_iterator>(),
            std::declval<int_forward_list&>(),
            std::declval<int_forward_list::const_iterator>(),
            std::declval<int_forward_list::const_iterator>()
        )) &&
        noexcept(std::declval<int_forward_list&>().merge(std::declval<int_forward_list&>()))
    );
    check_bool(
        "merge(Compare) 的 noexcept 随比较器",
        !noexcept(std::declval<int_forward_list&>().merge(std::declval<int_forward_list&>(), [](int, int) { return false; }))
    );
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_06_fixed_forward_list: fixed_forward_list 的 std::forward_list 兼容接口、内联节点池与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(fixed_forward_list<int, 4>) = %zu, sizeof(fixed_forward_list<std::string, 4>) = %zu\n",
        sizeof(fixed_forward_list<int, 4>), sizeof(fixed_forward_list<std::string, 4>)
    );

    test_insert_erase_after();
    test_front_ops();
    test_algorithms();
    test_copy_move_swap();
    test_constexpr_cases();
    test_size_and_splice();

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
