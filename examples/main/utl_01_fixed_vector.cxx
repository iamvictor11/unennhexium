// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_01_fixed_vector —— 检验 kawaii::utl::fixed_vector 的 std 兼容接口、constexpr 支持与平凡类型优化
//
//   1. 类型别名与编译期属性
//   2. constexpr：平凡类型（整型）
//   3. constexpr：初始化列表与比较
//   4. 构造 / 迭代器 / 元素访问
//   5. assign / resize / insert / erase / emplace
//   6. 拷贝 / 移动 / 交换 / 比较
//   7. 容量与 at 越界
//   8. ranges 接口：assign_range / insert_range / append_range
//   9. 非平凡类型运行时行为

#include "kua.hxx"
#include <array>
#include <cstddef>
#include <cstdio>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

template <typename T, std::size_t N> using fixed_vector = utl::fixed_vector<T, N>;

namespace
{
struct non_trivial final
{
    int value{ 0 };
    constexpr non_trivial() noexcept = default;
    constexpr explicit non_trivial(int v) noexcept : value{ v } {}
    constexpr non_trivial(const non_trivial& other) noexcept : value{ other.value } {}
    constexpr non_trivial(non_trivial&& other) noexcept : value{ other.value } { other.value = -1; }
    constexpr non_trivial& operator=(const non_trivial& other) noexcept
    {
        value = other.value;
        return *this;
    }
    constexpr non_trivial& operator=(non_trivial&& other) noexcept
    {
        value = other.value;
        other.value = -1;
        return *this;
    }
    constexpr ~non_trivial() {}
};

constexpr auto make_int_vector() noexcept
{
    fixed_vector<int, 8> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    return v;
}

constexpr bool constexpr_int_ops() noexcept
{
    auto v = make_int_vector();
    if (v.size() != 3 || v.capacity() != 8 || v.empty())
        return false;
    if (v.front() != 1 || v.back() != 3 || v[1] != 2 || v.at(2) != 3)
        return false;
    v.insert(v.begin() + 1, 9);
    if (v.size() != 4 || v[1] != 9 || v[2] != 2)
        return false;
    v.erase(v.begin());
    if (v.size() != 3 || v[0] != 9 || v[1] != 2)
        return false;
    v.resize(5, 7);
    if (v.size() != 5 || v[3] != 7 || v[4] != 7)
        return false;
    v.resize(2);
    if (v.size() != 2 || v[0] != 9 || v[1] != 2)
        return false;
    v.clear();
    if (!v.empty())
        return false;
    return true;
}

constexpr bool constexpr_ilist_and_compare() noexcept
{
    const fixed_vector<int, 4> a{ 1, 2, 3 };
    const fixed_vector<int, 4> b{ 1, 2, 3 };
    const fixed_vector<int, 4> c{ 1, 2, 4 };
    if (!(a == b) || a == c)
        return false;
    if (!(a < c) || !(c > a) || !(a <= b) || (a >= c))
        return false;
    return true;
}

static_assert(constexpr_int_ops());
static_assert(constexpr_ilist_and_compare());
static_assert(std::is_trivially_copyable_v<fixed_vector<int, 4> > == false);
static_assert(std::is_same_v<fixed_vector<int, 4>::value_type, int>);
static_assert(std::is_same_v<fixed_vector<int, 4>::size_type, std::size_t>);
static_assert(std::is_same_v<fixed_vector<int, 4>::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<fixed_vector<int, 4>::iterator, int*>);
static_assert(std::is_same_v<fixed_vector<int, 4>::const_iterator, const int*>);
static_assert(std::is_same_v<fixed_vector<int, 4>::reverse_iterator, std::reverse_iterator<int*> >);
static_assert(requires(fixed_vector<int, 4> v) { v.push_back(1); v.pop_back(); v.emplace_back(1); });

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

template <typename V>
void print_vector(const V& v)
{
    printf("[");
    for (std::size_t i = 0; i < v.size(); ++i)
    {
        if (i != 0) printf(" ");
        printf("%d", int(v[i]));
    }
    printf("]");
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

template <typename V>
void check_vector(const char* label, const V& got, std::initializer_list<int> want)
{
    bool ok = got.size() == want.size();
    std::size_t i = 0;
    for (int value : want)
    {
        if (i >= got.size() || int(got[i]) != value)
            ok = false;
        ++i;
    }
    record(ok, label);
    printf("got ");
    print_vector(got);
    printf(" want [");
    bool first = true;
    for (int value : want)
    {
        if (!first) printf(" ");
        printf("%d", value);
        first = false;
    }
    printf("]\n");
}

template <typename F>
void check_throws(const char* label, F&& fn)
{
    bool threw = false;
    try { fn(); }
    catch (const std::length_error&) { threw = true; }
    catch (const std::out_of_range&) { threw = true; }
    record(threw, label);
    printf("got %s\n", threw ? "threw" : "no throw");
}

void test_traits()
{
    section("1. 类型别名与编译期属性");
    check_bool("capacity() == 模板参数", fixed_vector<int, 5>{}.capacity() == 5);
    check_bool("max_size() == capacity()", fixed_vector<int, 5>{}.max_size() == 5);
    check_bool("默认构造为空", fixed_vector<int, 5>{}.empty());
    check_bool("allocator_type 可用", std::is_same_v<fixed_vector<int, 5>::allocator_type, std::allocator<int> >);
}

void test_constructors()
{
    section("2. 构造 / 迭代器 / 元素访问");
    const fixed_vector<int, 8> ilist{ 1, 2, 3 };
    check_vector("initializer_list 构造", ilist, { 1, 2, 3 });
    check_size("size()", ilist.size(), 3);
    check_int("front()", ilist.front(), 1);
    check_int("back()", ilist.back(), 3);
    check_int("at(1)", ilist.at(1), 2);
    check_bool("data() 指向首元素", ilist.data() == &ilist[0]);

    const fixed_vector<int, 4> filled(std::size_t{ 3 }, 7);
    check_vector("(count, value) 构造", filled, { 7, 7, 7 });
    const fixed_vector<int, 4> zeros(std::size_t{ 2 });
    check_vector("(count) 构造", zeros, { 0, 0 });

    const std::vector<int> source{ 4, 5, 6 };
    const fixed_vector<int, 8> range{ source.begin(), source.end() };
    check_vector("迭代器区间构造", range, { 4, 5, 6 });

    int total = 0;
    for (int value : ilist) total += value;
    check_int("范围 for 求和", total, 6);
    check_int("反向迭代首元素", *ilist.rbegin(), 3);
    check_size("迭代器差值", std::size_t(std::distance(ilist.begin(), ilist.end())), 3);
}

void test_modifiers()
{
    section("3. assign / resize / insert / erase / emplace");
    fixed_vector<int, 8> v;
    v.assign(std::size_t{ 3 }, 2);
    check_vector("assign(count, value)", v, { 2, 2, 2 });
    v.assign({ 1, 2, 3, 4 });
    check_vector("assign(initializer_list)", v, { 1, 2, 3, 4 });
    const std::array<int, 2> source{ 8, 9 };
    v.assign(source.begin(), source.end());
    check_vector("assign(first, last)", v, { 8, 9 });

    v.resize(4);
    check_vector("resize 变大默认构造", v, { 8, 9, 0, 0 });
    v.resize(2);
    check_vector("resize 变小丢弃尾部", v, { 8, 9 });
    v.resize(3, 5);
    check_vector("resize(count, value)", v, { 8, 9, 5 });

    v.clear();
    v.push_back(1);
    v.emplace_back(3);
    check_vector("push_back / emplace_back", v, { 1, 3 });
    v.insert(v.begin() + 1, 2);
    check_vector("insert(pos, value)", v, { 1, 2, 3 });
    v.insert(v.begin(), std::size_t{ 2 }, 0);
    check_vector("insert(pos, count, value)", v, { 0, 0, 1, 2, 3 });
    v.insert(v.begin(), { 7, 6 });
    check_vector("insert(pos, initializer_list)", v, { 7, 6, 0, 0, 1, 2, 3 });
    v.erase(v.begin(), v.begin() + 2);
    check_vector("erase(first, last)", v, { 0, 0, 1, 2, 3 });
    v.erase(v.begin());
    check_vector("erase(pos)", v, { 0, 1, 2, 3 });
    v.emplace(v.begin() + 1, 42);
    check_vector("emplace(pos, value)", v, { 0, 42, 1, 2, 3 });
    v.pop_back();
    check_vector("pop_back", v, { 0, 42, 1, 2 });
}

void test_copy_move_swap()
{
    section("4. 拷贝 / 移动 / 交换 / 比较");
    fixed_vector<int, 4> a{ 1, 2, 3 };
    fixed_vector<int, 4> b{ 1, 2, 3 };
    fixed_vector<int, 4> c{ 4, 5 };
    check_bool("拷贝构造相等", fixed_vector<int, 4>{ a } == a);
    check_bool("operator== 相等", a == b);
    check_bool("operator!= 不等", a != c);
    check_bool("operator< 字典序", !(c < a) && (a < c));

    b = c;
    check_vector("拷贝赋值", b, { 4, 5 });
    fixed_vector<int, 4> d{ 9 };
    d = std::move(b);
    check_vector("移动赋值搬走内容", d, { 4, 5 });
    check_bool("移动赋值后源为空", b.empty());

    fixed_vector<int, 4> e{ 1, 2, 3 };
    fixed_vector<int, 4> f{ 7 };
    e.swap(f);
    check_vector("swap 短的一方", f, { 1, 2, 3 });
    check_vector("swap 长的一方", e, { 7 });
    using std::swap;
    swap(e, f);
    check_vector("ADL swap 还原", e, { 1, 2, 3 });
}

void test_capacity_and_at()
{
    section("6. 容量与 at 越界");
    fixed_vector<int, 3> v{ 1, 2, 3 };
    v.reserve(2);
    v.shrink_to_fit();
    check_size("reserve / shrink_to_fit 不改变 size", v.size(), 3);
    check_size("capacity()", v.capacity(), 3);
    check_throws("at 越界抛 out_of_range", [&v] { (void)v.at(3); });
    check_throws("at 越界（const）", [&v] { (void)std::as_const(v).at(3); });
    check_bool("at 边界内可用", v.at(2) == 3);
}

void test_ranges()
{
    section("7. ranges 接口");
    const std::array<int, 3> source{ 3, 4, 5 };
    fixed_vector<int, 8> v;
    v.assign_range(source);
    check_vector("assign_range", v, { 3, 4, 5 });
    v.append_range(source);
    check_vector("append_range", v, { 3, 4, 5, 3, 4, 5 });
    v.insert_range(v.begin(), std::array<int, 2>{ 1, 2 });
    check_vector("insert_range", v, { 1, 2, 3, 4, 5, 3, 4, 5 });
}

void test_non_trivial_runtime()
{
    section("8. 非平凡类型运行时行为");
    fixed_vector<non_trivial, 4> v;
    v.emplace_back(1);
    v.emplace_back(2);
    check_int("emplace_back 值", v[0].value, 1);
    v.insert(v.begin(), non_trivial{ 0 });
    check_int("insert 后首元素", v[0].value, 0);
    check_size("插入后 size", v.size(), 3);
    fixed_vector<non_trivial, 4> copy{ v };
    check_size("拷贝后 size", copy.size(), 3);
    check_int("拷贝后内容", copy[1].value, 1);
    fixed_vector<non_trivial, 4> moved{ std::move(copy) };
    check_bool("移动构造后源为空", copy.empty());
    check_int("移动构造后内容", moved[1].value, 1);

    fixed_vector<std::string, 4> names;
    names.emplace_back("kawaii");
    names.emplace_back(3, 'x');
    check_bool("string 元素可用", names[0] == "kawaii" && names[1] == "xxx");
    names.insert(names.begin(), std::string{ "first" });
    check_bool("string insert", names[0] == "first" && names.size() == 3);
    names.erase(names.begin());
    check_bool("string erase", names[0] == "kawaii" && names.size() == 2);
}
}

int main()
{
    useUTF8();

    printf("%s%s utl_01_fixed_vector: fixed_vector 的 std 兼容接口 / constexpr / 平凡类型优化 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset);
    printf("  sizeof(fixed_vector<int, 4>) = %zu, sizeof(fixed_vector<std::string, 4>) = %zu\n",
        sizeof(fixed_vector<int, 4>), sizeof(fixed_vector<std::string, 4>));

    test_traits();
    test_constructors();
    test_modifiers();
    test_copy_move_swap();
    test_capacity_and_at();
    test_ranges();
    test_non_trivial_runtime();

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
