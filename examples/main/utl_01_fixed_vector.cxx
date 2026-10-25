// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_01_fixed_vector —— 检验 kawaii::utl::fixed_vector 的 std 兼容接口、平凡类型优化与 constexpr 支持
//
//   1. 类型别名与编译期属性（fixed_vector）
//   2. 构造 / 迭代器 / 元素访问（fixed_vector）
//   3. assign / resize / insert / erase / emplace（fixed_vector）
//   4. 拷贝 / 移动 / 交换 / 比较（fixed_vector）
//   5. 容量与 at 越界（fixed_vector）
//   6. ranges 接口：assign_range / insert_range / append_range（fixed_vector）
//   7. 非平凡类型运行时行为（fixed_vector）
//   8. 两档存储（平凡 / 非平凡析构）的操作一致性（fixed_vector）
//   9. constexpr 用例：构造 / 修改 / 比较（平凡类型）

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_fixed_vector.hxx"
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

// 平凡拷贝、非平凡析构：走字节缓冲档，且无法用 memcpy/memmove 快路径
struct not_trivial_dtor final
{
    int value{ 0 };
    constexpr not_trivial_dtor() noexcept = default;
    constexpr explicit not_trivial_dtor(int v) noexcept : value{ v } {}
    constexpr ~not_trivial_dtor() {}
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

static_assert(std::is_trivially_copyable_v<fixed_vector<int, 4> > == false);
static_assert(std::is_same_v<fixed_vector<int, 4>::value_type, int>);
static_assert(std::is_same_v<fixed_vector<int, 4>::size_type, std::size_t>);
static_assert(std::is_same_v<fixed_vector<int, 4>::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<fixed_vector<int, 4>::iterator, int*>);
static_assert(std::is_same_v<fixed_vector<int, 4>::const_iterator, const int*>);
static_assert(std::is_same_v<fixed_vector<int, 4>::reverse_iterator, std::reverse_iterator<int*> >);
static_assert(std::is_same_v<fixed_vector<int, 4>::allocator_type, std::allocator<int> >);
static_assert(requires(fixed_vector<int, 4> v) { v.push_back(1); v.pop_back(); v.emplace_back(1); });
static_assert(constexpr_int_ops());
static_assert(constexpr_ilist_and_compare());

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

struct tier_result final
{
    std::size_t size{ 0 };
    std::size_t other_size{ 0 };
    std::vector<int> values;
    std::vector<int> other_values;
};

// 对任意元素类型跑同一套 push_back / resize / insert / erase / emplace / swap
// 期望：v 由 [6,1,7,3,4] 换出后只剩 [8]，other 拿到 [6,1,7,3,4]
template <typename T, typename Make, typename Project>
tier_result run_tier(Make make, Project project)
{
    fixed_vector<T, 8> v;
    v.push_back(make(1));
    v.push_back(make(2));
    v.push_back(make(3));
    v.resize(5, make(9));
    v.insert(v.begin() + 1, make(7));
    v.erase(v.begin() + 2);
    v.resize(3);
    v.push_back(make(4));
    v.emplace(v.begin(), make(6));

    fixed_vector<T, 8> other;
    other.push_back(make(8));
    v.swap(other);

    tier_result result;
    result.size = v.size();
    result.other_size = other.size();
    for (std::size_t i = 0; i < v.size(); ++i)
        result.values.push_back(project(v[i]));
    for (std::size_t i = 0; i < other.size(); ++i)
        result.other_values.push_back(project(other[i]));
    return result;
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

    fixed_vector<int, 70> block_a;
    fixed_vector<int, 70> block_b;
    for (std::size_t i = 0; i < 70; ++i)
    {
        block_a.push_back(int(i));
        block_b.push_back(int(i + 1000));
    }
    block_a.swap(block_b);
    check_bool(
        "swap 跨块路径（首/中/尾）",
        block_a[0] == 1000 && block_a[64] == 1064 && block_a[69] == 1069 &&
        block_b[0] == 0 && block_b[64] == 64 && block_b[69] == 69
    );
}

void test_capacity_and_at()
{
    section("5. 容量与 at 越界");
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
    section("6. ranges 接口");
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
    section("7. 非平凡类型运行时行为");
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

    fixed_vector<std::string, 2> words;
    words.push_back(std::string{ "kawaii" });
    words.emplace_back("utl");
    check_bool(
        "string push_back / emplace_back / front / back",
        words.size() == 2 && words.front() == "kawaii" && words.back() == "utl"
    );
    words.pop_back();
    check_bool("string pop_back 后内容", words.size() == 1 && words[0] == "kawaii");
}

void test_storage_tiers()
{
    section("8. 两档存储（平凡 / 非平凡析构）一致性");
    const tier_result plain = run_tier<int>([](int n) { return n; }, [](int n) { return n; });
    const tier_result names = run_tier<std::string>(
        [](int n) { return std::to_string(n); }, [](const std::string& s) { return std::stoi(s); });
    const tier_result custom = run_tier<not_trivial_dtor>(
        [](int n) { return not_trivial_dtor{ n }; }, [](const not_trivial_dtor& d) { return d.value; });

    check_bool("int 档 size / swap 结果", plain.size == 1 && plain.other_size == 5);
    check_vector("swap 后内容", plain.other_values, { 6, 1, 7, 3, 4 });
    check_bool(
        "int 与 std::string 档 size / 内容一致",
        plain.size == names.size && plain.other_size == names.other_size &&
        plain.values == names.values && plain.other_values == names.other_values
    );
    check_bool(
        "int 与自定义析构类型档 size / 内容一致",
        plain.size == custom.size && plain.other_size == custom.other_size &&
        plain.values == custom.values && plain.other_values == custom.other_values
    );
}

void test_constexpr_cases()
{
    section("9. constexpr 用例：构造 / 修改 / 比较（平凡类型）");
    check_size("constexpr 结果 size()", make_int_vector().size(), 3);
    check_vector("constexpr 结果内容", make_int_vector(), { 1, 2, 3 });
    check_bool("constexpr_int_ops() 返回 true", constexpr_int_ops());
    check_bool("constexpr_ilist_and_compare() 返回 true", constexpr_ilist_and_compare());
    check_bool(
        "sizeof 不超过「数组 + size」",
        sizeof(fixed_vector<int, 8>) <= sizeof(std::array<int, 8>) + sizeof(std::size_t)
    );
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_01_fixed_vector: fixed_vector 的 std 兼容接口、平凡类型优化与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(fixed_vector<int, 4>) = %zu, sizeof(fixed_vector<std::string, 4>) = %zu\n",
        sizeof(fixed_vector<int, 4>), sizeof(fixed_vector<std::string, 4>)
    );

    test_traits();
    test_constructors();
    test_modifiers();
    test_copy_move_swap();
    test_capacity_and_at();
    test_ranges();
    test_non_trivial_runtime();
    test_storage_tiers();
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
