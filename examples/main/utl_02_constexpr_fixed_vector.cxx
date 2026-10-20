// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_02_constexpr_fixed_vector —— 检验 kawaii::utl::constexpr_fixed_vector 的 constexpr 支持
// 与 std 兼容接口
//
//   1. 编译期不变量与 constexpr 断言
//   2. 运行时：容量 / data() 连续性
//   3. 运行时：push_back / insert / erase / resize
//   4. 运行时：swap / 比较 / at 越界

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

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

template <typename T, std::size_t N> using constexpr_fixed_vector = utl::constexpr_fixed_vector<T, N>;

// MARK: 编译期不变量
static_assert(std::is_same_v<constexpr_fixed_vector<int, 4>::value_type, int>);
static_assert(std::is_same_v<constexpr_fixed_vector<int, 4>::size_type, std::size_t>);
static_assert(std::is_same_v<constexpr_fixed_vector<int, 4>::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<constexpr_fixed_vector<int, 4>::iterator, int*>);
static_assert(std::is_same_v<constexpr_fixed_vector<int, 4>::const_iterator, const int*>);
static_assert(std::is_same_v<constexpr_fixed_vector<int, 4>::reverse_iterator, std::reverse_iterator<int*> >);
static_assert(std::is_same_v<constexpr_fixed_vector<int, 4>::allocator_type, std::allocator<int> >);
static_assert(requires(constexpr_fixed_vector<int, 4> v) { v.push_back(1); v.pop_back(); v.emplace_back(1); });

namespace
{
constexpr auto make_int_vector() noexcept
{
    constexpr_fixed_vector<int, 8> v;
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
    const constexpr_fixed_vector<int, 4> a{ 1, 2, 3 };
    const constexpr_fixed_vector<int, 4> b{ 1, 2, 3 };
    const constexpr_fixed_vector<int, 4> c{ 1, 2, 4 };
    if (!(a == b) || a == c)
        return false;
    if (!(a < c) || !(c > a) || !(a <= b) || (a >= c))
        return false;
    return true;
}

constexpr bool constexpr_string_elements() noexcept
{
    constexpr_fixed_vector<std::string, 2> v;
    v.push_back(std::string{ "kawaii" });
    v.emplace_back("utl");
    if (v.size() != 2 || v.capacity() != 2)
        return false;
    if (v[0] != "kawaii" || v[1] != "utl")
        return false;
    if (v.front() != "kawaii" || v.back() != "utl")
        return false;
    v.pop_back();
    return v.size() == 1 && v[0] == "kawaii";
}

static_assert(constexpr_int_ops());
static_assert(constexpr_ilist_and_compare());
static_assert(constexpr_string_elements());
static_assert(
    []
    {
        constexpr_fixed_vector<int, 4> v{ 1, 2, 3 };
        v.push_back(4);
        v.erase(v.begin());
        return v.size() == 3 && v[0] == 2 && v[2] == 4;
    }()
);

// MARK: 上报 helper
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

void test_constexpr_results()
{
    section("1. 编译期不变量与 constexpr 断言");
    check_size("constexpr 结果 size()", make_int_vector().size(), 3);
    check_vector("constexpr 结果内容", make_int_vector(), { 1, 2, 3 });
    check_bool(
        "sizeof 不超过「数组 + size」",
        sizeof(constexpr_fixed_vector<int, 8>) <= sizeof(std::array<int, 8>) + sizeof(std::size_t)
    );
    check_bool("constexpr 字符串用例可用", constexpr_string_elements());
}

void test_capacity_and_data()
{
    section("2. 运行时：容量 / data() 连续性");
    constexpr_fixed_vector<int, 8> e;
    check_size("默认构造 size()", e.size(), 0);
    check_bool("empty()", e.empty());
    constexpr_fixed_vector<int, 8> v{ 1, 2, 3, 4 };
    check_size("capacity()", v.capacity(), 8);
    check_size("max_size()", v.max_size(), 8);
    check_bool("data() 连续", v.data() + v.size() == v.end() && v.data()[2] == 3);
    check_bool("data() 指向首元素", v.data() == &v[0]);
}

void test_modifiers()
{
    section("3. 运行时：push_back / insert / erase / resize");
    constexpr_fixed_vector<int, 8> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    v.push_back(4);
    check_vector("push_back", v, { 1, 2, 3, 4 });
    v.insert(v.begin() + 1, 9);
    check_vector("insert(pos, value)", v, { 1, 9, 2, 3, 4 });
    v.insert(v.begin(), std::size_t{ 2 }, 7);
    check_vector("insert(pos, count, value)", v, { 7, 7, 1, 9, 2, 3, 4 });
    v.erase(v.begin() + 2);
    check_vector("erase(pos)", v, { 7, 7, 9, 2, 3, 4 });
    v.erase(v.begin(), v.begin() + 2);
    check_vector("erase(first, last)", v, { 9, 2, 3, 4 });
    v.resize(6, 5);
    check_vector("resize(count, value)", v, { 9, 2, 3, 4, 5, 5 });
    v.resize(2);
    check_vector("resize(count) 变小", v, { 9, 2 });
}

void test_swap_compare_at()
{
    section("4. 运行时：swap / 比较 / at 越界");
    constexpr_fixed_vector<int, 8> v{ 9, 2 };
    constexpr_fixed_vector<int, 8> w{ 1, 2, 3 };
    v.swap(w);
    check_vector("swap 后 v", v, { 1, 2, 3 });
    check_vector("swap 后 w", w, { 9, 2 });
    check_bool("operator==", v == constexpr_fixed_vector<int, 8>{ 1, 2, 3 });
    check_bool("operator!=", v != w);
    check_bool("operator<=>", (w <=> v) > 0);
    check_throws("at 越界抛 out_of_range", [&v] { (void)v.at(v.size()); });
    check_throws("at 越界（const）", [&w] { (void)std::as_const(w).at(2); });
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_02_constexpr_fixed_vector: constexpr_fixed_vector 的 constexpr 支持与 std 兼容接口 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(constexpr_fixed_vector<int, 4>) = %zu, sizeof(constexpr_fixed_vector<std::string, 4>) = %zu\n",
        sizeof(constexpr_fixed_vector<int, 4>), sizeof(constexpr_fixed_vector<std::string, 4>)
    );

    test_constexpr_results();
    test_capacity_and_data();
    test_modifiers();
    test_swap_compare_at();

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
