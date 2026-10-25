// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_05_fixed_list —— 检验 kawaii::utl::fixed_list 的 std::list 兼容接口、内联节点池与 constexpr 支持
//
//   1. 构造 / 迭代器 / front / back
//   2. insert / erase / emplace
//   3. reverse / remove / unique / sort
//   4. 拷贝 / 移动 / 交换 / 比较
//   5. int 与 std::string 两种元素
//   6. constexpr 用例
//   7. 契约装饰：满容量 / 空容器只能靠 assert
//   8. splice / merge（同池：仅同一对象）

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_fixed_list.hxx"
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

template <typename T, std::size_t N> using fixed_list = utl::fixed_list<T, N>;

namespace
{
using int_list = fixed_list<int, 8>;

constexpr auto make_int_list() noexcept
{
    int_list list;
    list.push_back(1);
    list.push_back(2);
    list.push_back(3);
    return list;
}

constexpr bool constexpr_list_ops() noexcept
{
    auto list = make_int_list();
    if (list.size() != 3 || list.capacity() != 8 || list.empty())
        return false;
    if (list.front() != 1 || list.back() != 3)
        return false;
    list.push_front(0);
    list.emplace_back(4);
    if (list.size() != 5 || list.front() != 0 || list.back() != 4)
        return false;
    auto position = list.begin();
    ++position;
    ++position;
    list.insert(position, 9);
    if (list.size() != 6)
        return false;
    position = list.begin();
    ++position;
    ++position;
    if (*position != 9)
        return false;
    position = list.erase(position);
    if (list.size() != 5 || *position != 2)
        return false;
    list.reverse();
    if (list.front() != 4 || list.back() != 0)
        return false;
    list.sort();
    if (list.front() != 0 || list.back() != 4)
        return false;
    list.unique();
    list.remove(2);
    if (list.size() != 4)
        return false;
    int sum = 0;
    for (auto it = list.begin(); it != list.end(); ++it)
        sum += *it;
    if (sum != 8)
        return false;
    list.clear();
    return list.empty();
}

constexpr bool constexpr_list_copy_and_compare() noexcept
{
    const int_list a{ 1, 2, 3 };
    const int_list b{ 1, 2, 3 };
    const int_list c{ 1, 2, 4 };
    if (!(a == b) || a == c)
        return false;
    if (!(a < c) || !(c > a) || !(a <= b) || (a >= c))
        return false;
    int_list d{ a };
    if (!(d == a))
        return false;
    int_list e{ std::move(d) };
    if (!(e == a) || !d.empty())
        return false;
    return true;
}

constexpr bool constexpr_list_splice_and_merge() noexcept
{
    int_list list{ 1, 2, 3, 4, 5 };
    list.splice(list.begin(), list);
    if (list.size() != 5 || list.front() != 1 || list.back() != 5)
        return false;
    auto last = list.end();
    --last;
    list.splice(list.begin(), list, last);
    if (list.size() != 5 || list.front() != 5)
        return false;
    auto position = list.begin();
    ++position;
    ++position;
    auto first = position;
    ++first;
    ++first;
    list.splice(position, list, first, list.end());
    if (list.size() != 5 || list.front() != 5)
        return false;
    int_list sorted{ 1, 3, 5, 7 };
    sorted.merge(sorted);
    sorted.merge(sorted, std::less<int>{});
    return sorted.size() == 4 && sorted.front() == 1 && sorted.back() == 7;
}

static_assert(std::is_same_v<int_list::value_type, int>);
static_assert(std::is_same_v<int_list::size_type, std::size_t>);
static_assert(std::is_same_v<int_list::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<int_list::reference, int&>);
static_assert(std::is_same_v<int_list::const_reference, const int&>);
static_assert(std::is_same_v<int_list::pointer, int*>);
static_assert(std::is_same_v<int_list::const_pointer, const int*>);
static_assert(std::is_same_v<int_list::reverse_iterator, std::reverse_iterator<int_list::iterator> >);
static_assert(std::is_same_v<int_list::const_reverse_iterator, std::reverse_iterator<int_list::const_iterator> >);
static_assert(std::bidirectional_iterator<int_list::iterator>);
static_assert(std::bidirectional_iterator<int_list::const_iterator>);
static_assert(std::convertible_to<int_list::iterator, int_list::const_iterator>);
static_assert(!std::is_same_v<int_list::iterator, int_list::const_iterator>);
static_assert(std::is_same_v<std::iterator_traits<int_list::iterator>::iterator_category, std::bidirectional_iterator_tag>);
static_assert(std::is_same_v<std::iterator_traits<int_list::iterator>::value_type, int>);
static_assert(std::is_same_v<std::iterator_traits<int_list::iterator>::difference_type, std::ptrdiff_t>);
static_assert(std::is_nothrow_default_constructible_v<int_list>);
static_assert(!std::is_trivially_copyable_v<int_list>);
static_assert(requires (int_list list) { list.splice(list.begin(), list); });
static_assert(requires (int_list list) { list.splice(list.begin(), list, list.begin()); });
static_assert(requires (int_list list) { list.splice(list.begin(), list, list.begin(), list.end()); });
static_assert(requires (int_list list) { list.merge(list); });
static_assert(requires (int_list list) { list.merge(list, std::less<int>{}); });
static_assert(noexcept(std::declval<int_list&>().merge(std::declval<int_list&>())));
static_assert(constexpr_list_ops());
static_assert(constexpr_list_copy_and_compare());
static_assert(constexpr_list_splice_and_merge());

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

void test_constructors()
{
    section("1. 构造 / 迭代器 / front / back");
    const fixed_list<int, 8> ilist{ 1, 2, 3 };
    check_list("initializer_list 构造", ilist, { 1, 2, 3 });
    check_size("size()", ilist.size(), 3);
    check_int("front()", ilist.front(), 1);
    check_int("back()", ilist.back(), 3);

    const fixed_list<int, 4> filled(std::size_t{ 3 }, 7);
    check_list("(count, value) 构造", filled, { 7, 7, 7 });
    const fixed_list<int, 4> zeros(std::size_t{ 2 });
    check_list("(count) 构造", zeros, { 0, 0 });

    const int raw[] = { 4, 5, 6 };
    const fixed_list<int, 8> range{ raw, raw + 3 };
    check_list("迭代器区间构造", range, { 4, 5, 6 });

    int total = 0;
    for (int value : ilist) total += value;
    check_int("范围 for 求和", total, 6);

    auto it = ilist.begin();
    check_int("begin() 指向首元素", *it, 1);
    ++it;
    check_int("++iterator", *it, 2);
    --it;
    check_int("--iterator 回到首元素", *it, 1);
    auto last = ilist.end();
    --last;
    check_int("--end() 指向末元素", *last, 3);
    check_int("反向迭代首元素", *ilist.rbegin(), 3);
    check_size("std::distance", std::size_t(std::distance(ilist.begin(), ilist.end())), 3);

    const fixed_list<int, 8>& const_ref = ilist;
    check_int("const_iterator 解引用", *const_ref.begin(), 1);
}

void test_modifiers()
{
    section("2. insert / erase / emplace");
    fixed_list<int, 12> list;
    list.assign(std::size_t{ 3 }, 2);
    check_list("assign(count, value)", list, { 2, 2, 2 });
    list.assign({ 1, 2, 3, 4 });
    check_list("assign(initializer_list)", list, { 1, 2, 3, 4 });
    const std::vector<int> source{ 8, 9 };
    list.assign(source.begin(), source.end());
    check_list("assign(first, last)", list, { 8, 9 });

    list.resize(4);
    check_list("resize 变大默认构造", list, { 8, 9, 0, 0 });
    list.resize(2);
    check_list("resize 变小丢弃尾部", list, { 8, 9 });
    list.resize(3, 5);
    check_list("resize(count, value)", list, { 8, 9, 5 });

    list.clear();
    list.push_back(1);
    list.emplace_back(3);
    check_list("push_back / emplace_back", list, { 1, 3 });
    list.push_front(0);
    check_list("push_front", list, { 0, 1, 3 });
    list.emplace_front(-1);
    check_list("emplace_front", list, { -1, 0, 1, 3 });

    auto position = list.begin();
    ++position;
    ++position;
    list.insert(position, 2);
    check_list("insert(pos, value)", list, { -1, 0, 2, 1, 3 });

    list.insert(list.begin(), std::size_t{ 2 }, 7);
    check_list("insert(pos, count, value)", list, { 7, 7, -1, 0, 2, 1, 3 });

    list.insert(list.begin(), { 4, 5 });
    check_list("insert(pos, initializer_list)", list, { 4, 5, 7, 7, -1, 0, 2, 1, 3 });

    auto first = list.begin();
    auto stop = first;
    ++stop;
    ++stop;
    list.erase(first, stop);
    check_list("erase(first, last)", list, { 7, 7, -1, 0, 2, 1, 3 });

    list.erase(list.begin());
    check_list("erase(pos)", list, { 7, -1, 0, 2, 1, 3 });

    list.emplace(++list.begin(), 42);
    check_list("emplace(pos, value)", list, { 7, 42, -1, 0, 2, 1, 3 });

    list.pop_back();
    list.pop_front();
    check_list("pop_back / pop_front", list, { 42, -1, 0, 2, 1 });

    const std::vector<int> tail{ 30, 31 };
    list.insert(list.end(), tail.begin(), tail.end());
    check_list("insert(end, first, last)", list, { 42, -1, 0, 2, 1, 30, 31 });
}

void test_algorithms()
{
    section("3. reverse / remove / unique / sort");
    fixed_list<int, 8> list{ 1, 2, 3, 4 };
    list.reverse();
    check_list("reverse", list, { 4, 3, 2, 1 });
    list.reverse();
    check_list("reverse 两次还原", list, { 1, 2, 3, 4 });

    fixed_list<int, 8> repeated{ 1, 1, 2, 2, 2, 3 };
    repeated.unique();
    check_list("unique()", repeated, { 1, 2, 3 });
    repeated.assign({ 1, 2, 4, 5, 7 });
    repeated.unique([](int lhs, int rhs) { return rhs - lhs <= 1; });
    check_list("unique(pred)", repeated, { 1, 4, 7 });

    fixed_list<int, 8> values{ 1, 2, 3, 2, 4 };
    values.remove(2);
    check_list("remove(2)", values, { 1, 3, 4 });
    values.remove_if([](int value) { return value % 2 != 0; });
    check_list("remove_if(odd)", values, { 4 });

    fixed_list<int, 12> unsorted{ 5, 1, 4, 2, 8, 0, 3 };
    unsorted.sort();
    check_list("sort()", unsorted, { 0, 1, 2, 3, 4, 5, 8 });
    unsorted.sort([](int lhs, int rhs) { return lhs > rhs; });
    check_list("sort(greater)", unsorted, { 8, 5, 4, 3, 2, 1, 0 });

    fixed_list<int, 4> single{ 7 };
    single.sort();
    check_list("单元素 sort", single, { 7 });
    fixed_list<int, 4> nothing;
    nothing.sort();
    check_list("空列表 sort", nothing, {});
}

void test_copy_move_swap()
{
    section("4. 拷贝 / 移动 / 交换 / 比较");
    fixed_list<int, 4> a{ 1, 2, 3 };
    fixed_list<int, 4> b{ 1, 2, 3 };
    fixed_list<int, 4> c{ 4, 5 };
    check_bool("拷贝构造相等", fixed_list<int, 4>{ a } == a);
    check_bool("operator== 相等", a == b);
    check_bool("operator!= 不等", a != c);
    check_bool("operator< 字典序", !(c < a) && (a < c));

    b = c;
    check_list("拷贝赋值", b, { 4, 5 });
    fixed_list<int, 4> d{ 9 };
    d = std::move(b);
    check_list("移动赋值搬走内容", d, { 4, 5 });
    check_bool("移动赋值后源为空", b.empty());

    fixed_list<int, 4> e{ 1, 2, 3 };
    fixed_list<int, 4> f{ 7 };
    e.swap(f);
    check_list("swap 短的一方", f, { 1, 2, 3 });
    check_list("swap 长的一方", e, { 7 });
    using std::swap;
    swap(e, f);
    check_list("ADL swap 还原", e, { 1, 2, 3 });
    check_list("ADL swap 另一方", f, { 7 });

    fixed_list<int, 4> empty_side;
    fixed_list<int, 4> three{ 1, 2, 3 };
    empty_side.swap(three);
    check_list("swap 空与非空（空侧）", empty_side, { 1, 2, 3 });
    check_bool("swap 空与非空（非空侧变空）", three.empty());

    check_bool("capacity / max_size", a.capacity() == 4 && a.max_size() == 4);
}

void test_string_elements()
{
    section("5. int 与 std::string 两种元素");
    fixed_list<std::string, 4> names;
    names.emplace_back("kawaii");
    names.emplace_back(3, 'x');
    check_bool(
        "string emplace_back / front / back",
        names.size() == 2 && names.front() == "kawaii" && names.back() == "xxx"
    );

    names.push_front(std::string{ "first" });
    check_bool("string push_front", names.size() == 3 && names.front() == "first");

    names.insert(names.begin(), std::string{ "zero" });
    check_bool("string insert 至满容量", names.size() == 4 && names.front() == "zero");

    names.pop_back();
    check_bool("string pop_back", names.size() == 3 && names.back() == "kawaii");

    names.reverse();
    check_bool("string reverse", names.front() == "kawaii" && names.back() == "zero");

    names.sort();
    check_bool("string sort", names.front() == "first" && names.back() == "zero");

    fixed_list<std::string, 4> copy{ names };
    check_bool("string 拷贝", copy == names);

    copy.erase(copy.begin());
    check_bool("string erase", copy.size() == 2 && copy.front() == "kawaii");

    fixed_list<std::string, 4> moved{ std::move(copy) };
    check_bool("string 移动构造", moved.size() == 2 && copy.empty());

    fixed_list<std::string, 4> words{ "a", "a", "b" };
    words.unique();
    check_bool("string unique()", words.size() == 2 && words.front() == "a" && words.back() == "b");

    words.resize(3, std::string{ "z" });
    check_bool("string resize(count, value)", words.size() == 3 && words.back() == "z");

    words.clear();
    check_bool("string clear 后为空", words.empty());
}

void test_constexpr_cases()
{
    section("6. constexpr 用例（int）");
    check_size("constexpr 结果 size()", make_int_list().size(), 3);
    check_list("constexpr 结果内容", make_int_list(), { 1, 2, 3 });
    check_bool("constexpr_list_ops() 返回 true", constexpr_list_ops());
    check_bool("constexpr_list_copy_and_compare() 返回 true", constexpr_list_copy_and_compare());
}

void test_contract_decorations()
{
    section("7. 契约装饰：满容量 / 空容器为 assert + UB");
    check_bool("iterator 是 bidirectional_iterator", std::bidirectional_iterator<int_list::iterator>);
    check_bool("const_iterator 是 bidirectional_iterator", std::bidirectional_iterator<int_list::const_iterator>);
    check_bool(
        "iterator 可隐式转为 const_iterator",
        std::convertible_to<int_list::iterator, int_list::const_iterator>
    );
    check_bool(
        "front / back / clear 为 noexcept",
        noexcept(std::declval<int_list&>().front()) &&
        noexcept(std::declval<int_list&>().back()) &&
        noexcept(std::declval<int_list&>().clear())
    );
    check_bool(
        "pop_front / pop_back 为 noexcept",
        noexcept(std::declval<int_list&>().pop_front()) &&
        noexcept(std::declval<int_list&>().pop_back())
    );
    check_bool(
        "size / empty / capacity / max_size 为 noexcept",
        noexcept(std::declval<const int_list&>().size()) &&
        noexcept(std::declval<const int_list&>().empty()) &&
        noexcept(std::declval<const int_list&>().capacity()) &&
        noexcept(std::declval<const int_list&>().max_size())
    );
    check_bool("节点池内联（sizeof 随容量增长）", sizeof(fixed_list<int, 16>) > sizeof(fixed_list<int, 8>));
}

void test_splice_merge()
{
    section("8. splice / merge（同池：仅同一对象）");
    fixed_list<int, 8> list{ 1, 2, 3, 4, 5 };
    auto last = list.end();
    --last;
    list.splice(list.begin(), list, last);
    check_list("splice 单元素到开头", list, { 5, 1, 2, 3, 4 });
    check_size("splice 单元素后 size()", list.size(), 5);

    auto position = list.begin();
    ++position;
    ++position;
    auto first = position;
    ++first;
    ++first;
    list.splice(position, list, first, list.end());
    check_list("splice 区间到中间", list, { 5, 1, 4, 2, 3 });

    auto stable = list.begin();
    ++stable;
    const int stable_value = *stable;
    list.splice(list.begin(), list, stable);
    check_int("splice 后迭代器仍有效", *stable, stable_value);
    check_list("splice 移动迭代器所指元素", list, { 1, 5, 4, 2, 3 });

    fixed_list<int, 8> snapshot{ list };
    list.splice(list.begin(), list);
    check_bool("splice 整容器同对象无操作（begin）", list == snapshot);
    list.splice(list.end(), list);
    check_bool("splice 整容器同对象无操作（end）", list == snapshot);

    fixed_list<int, 8> sorted{ 1, 3, 5, 7 };
    sorted.merge(sorted);
    check_list("merge 同对象无操作", sorted, { 1, 3, 5, 7 });
    sorted.merge(sorted, [](int lhs, int rhs) { return lhs < rhs; });
    check_list("merge(comp) 同对象无操作", sorted, { 1, 3, 5, 7 });

    check_bool(
        "splice / merge 为 noexcept",
        noexcept(std::declval<int_list&>().splice(std::declval<int_list::const_iterator>(), std::declval<int_list&>())) &&
        noexcept(std::declval<int_list&>().splice(
            std::declval<int_list::const_iterator>(),
            std::declval<int_list&>(),
            std::declval<int_list::const_iterator>()
        )) &&
        noexcept(std::declval<int_list&>().splice(
            std::declval<int_list::const_iterator>(),
            std::declval<int_list&>(),
            std::declval<int_list::const_iterator>(),
            std::declval<int_list::const_iterator>()
        )) &&
        noexcept(std::declval<int_list&>().merge(std::declval<int_list&>()))
    );
    check_bool(
        "merge(Compare) 的 noexcept 随比较器",
        !noexcept(std::declval<int_list&>().merge(std::declval<int_list&>(), [](int, int) { return false; }))
    );
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_05_fixed_list: fixed_list 的 std::list 兼容接口、内联节点池与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(fixed_list<int, 4>) = %zu, sizeof(fixed_list<std::string, 4>) = %zu\n",
        sizeof(fixed_list<int, 4>), sizeof(fixed_list<std::string, 4>)
    );

    test_constructors();
    test_modifiers();
    test_algorithms();
    test_copy_move_swap();
    test_string_elements();
    test_constexpr_cases();
    test_contract_decorations();
    test_splice_merge();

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
