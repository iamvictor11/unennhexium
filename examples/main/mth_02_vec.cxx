// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// mth_02_vec —— 检验 kawaii::mth::vec 的构造、运算符、分量式求值函数、归约与几何函数
//
//   1. 构造 / 访问 / swizzle / traits
//   2. 运算符与复合赋值
//   3. 分量式一元函数（元素类型不变）
//   4. 分量式单参数函数（元素类型 = 输入元素类型）
//   5. 分量式二元 / 三元函数
//   6. 归约与几何（元素类型 = 输入元素类型）
//   7. half 元素与元素类型提升（half + half = half）
//   8. 返回类型契约（输入元素类型 = 输出元素类型）

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/mth/kawaii_mth_vec.hxx"
#include "kawaii/mth/kawaii_mth_half.hxx"
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <type_traits>

namespace mth  = kawaii::mth;
namespace ansi = kawaii::ansi;

using mth::half;

template <typename T> using vec2 = mth::vec2<T>;
template <typename T> using vec3 = mth::vec3<T>;
template <typename T> using vec4 = mth::vec4<T>;

// MARK: 编译期不变量
static_assert(sizeof(mth::vec3<float>) == sizeof(float) * 3);
static_assert(std::is_trivially_copyable_v<mth::vec3<float> >);
static_assert(!std::is_arithmetic_v<mth::vec3<float> >);
static_assert(mth::is_vec_v<mth::vec3<float> >);
static_assert(mth::is_vec_v<const mth::vec2<int>&>);
static_assert(!mth::is_vec_v<float>);
static_assert(mth::vec_size_v<mth::vec4<double> > == 4);
static_assert(std::is_same_v<mth::vec_value_t<mth::vec3<half> >, half>);

namespace
{
int g_pass = 0;
int g_fail = 0;

const char* const kGreen = ansi::fg_green.data();
const char* const kRed   = ansi::fg_red.data();
const char* const kReset = ansi::reset.data();

// MARK: 上报 helper
void record(bool ok, const char* label)
{
    if (ok) { ++g_pass; }
    else { ++g_fail; }
    printf("  %s%s%s %-42s ", ok ? kGreen : kRed, ok ? "ok" : "FAIL", kReset, label);
}

void section(const char* title)
{
    printf("\n%s%s== %s ==%s\n", ansi::bold.data(), ansi::fg_cyan.data(), title, kReset);
}

template <typename V>
void print_vec(const V& v)
{
    printf("[");
    for (size_t i = 0; i < mth::vec_size_v<V>; ++i)
    {
        if (i != 0) printf(" ");
        printf("%g", double(v[i]));
    }
    printf("]");
}

bool near_scalar(double got, double want, double eps) noexcept
{
    if (std::isnan(want)) return std::isnan(got);
    if (std::isinf(want)) return got == want;
    if (std::isnan(got) || std::isinf(got)) return false;

    const double diff = std::fabs(got - want);
    if (eps <= 0.0) return diff == 0.0;
    return diff <= eps * std::fmax(1.0, std::fabs(want));
}

void check_bool(const char* label, bool ok)
{
    record(ok, label);
    printf("got %s\n", ok ? "true" : "false");
}

void check_double(const char* label, double got, double want, double eps)
{
    record(near_scalar(got, want, eps), label);
    printf("got %-14.8g want %-14.8g (eps %g)\n", got, want, eps);
}

template <typename V>
void check_vec(const char* label, const V& got, const V& want)
{
    record(got == want, label);
    printf("got ");
    print_vec(got);
    printf(" want ");
    print_vec(want);
    printf("\n");
}

template <typename V>
void check_vec_near(const char* label, const V& got, const V& want, double eps)
{
    bool ok = true;
    for (size_t i = 0; i < mth::vec_size_v<V>; ++i)
        ok = ok && near_scalar(double{ got[i] }, double{ want[i] }, eps);

    record(ok, label);
    printf("got ");
    print_vec(got);
    printf(" want ");
    print_vec(want);
    printf(" (eps %g)\n", eps);
}

void check_int(const char* label, long long got, long long want)
{
    record(got == want, label);
    printf("got %-14lld want %-14lld\n", got, want);
}

// MARK: 1. 构造 / 访问 / swizzle / traits
void test_basics()
{
    section("1. 构造 / 访问 / swizzle / traits");

    const vec3<float> a { 1.0f, 2.0f, 3.0f };
    check_bool("a.x() == 1", a.x() == 1.0f);
    check_bool("a[1] == 2", a[1] == 2.0f);
    check_bool("a.z() == 3", a.z() == 3.0f);
    check_bool("a.r() / a.s() == x", a.r() == 1.0f && a.s() == 1.0f);
    check_bool("a.g() / a.t() == y", a.g() == 2.0f && a.t() == 2.0f);
    check_bool("a.b() / a.p() == z", a.b() == 3.0f && a.p() == 3.0f);
    check_bool("at(2) == a[2]", a.at(2) == 3.0f);
    check_bool("data() 是连续数组", a.data()[0] == 1.0f && a.data()[2] == 3.0f);

    const vec3<int> partial { 7 };
    check_bool("vec3<int>{7} -> {7,0,0}", partial.x() == 7 && partial.y() == 0 && partial.z() == 0);

    const vec4<double> four { 1.0, 2.0 };
    check_bool("vec4<double>{1,2} -> {1,2,0,0}", four[0] == 1.0 && four[1] == 2.0 && four[2] == 0.0 && four[3] == 0.0);

    check_vec("vec4<float>{vec3<float>{1,2,3}}", vec4<float> { vec3<float> { 1, 2, 3 } }, vec4<float> { 1, 2, 3, 0 });
    check_vec("vec2<float>{vec3<float>{4,5,6}}", vec2<float> { vec3<float> { 4, 5, 6 } }, vec2<float> { 4, 5 });

    check_vec("a.xy().get()", a.xy().get(), vec2<float> { 1.0f, 2.0f });
    check_vec("a.swizzle<2,0>().get()", a.swizzle<2, 0>().get(), vec2<float> { 3.0f, 1.0f });

    vec3<float> w { 1.0f, 2.0f, 3.0f };
    w.xy() = vec2<float> { 9.0f, 8.0f };
    check_vec("w.xy() = {9, 8}", w, vec3<float> { 9.0f, 8.0f, 3.0f });
    w.z() = 7.0f;
    check_vec("w.z() = 7", w, vec3<float> { 9.0f, 8.0f, 7.0f });

    check_bool("vec_size_v<vec3<float>> == 3", mth::vec_size_v<vec3<float> > == 3);
    check_bool("is_vec_v<vec2<int>>", mth::is_vec_v<vec2<int> >);
    check_bool("is_vec_v<const vec2<int>&>", mth::is_vec_v<const vec2<int>&>);
    check_bool("!is_vec_v<float>", !mth::is_vec_v<float>);
    check_bool("!is_vec_v<half>", !mth::is_vec_v<half>);
}

// MARK: 2. 运算符与复合赋值
void test_operators()
{
    section("2. 运算符与复合赋值");

    const vec2<float> p { 1.0f, 2.0f };
    const vec2<float> q { 3.0f, 4.0f };

    check_vec("vec2{1,2} + vec2{3,4}", p + q, vec2<float> { 4, 6 });
    check_vec("vec2{3,4} - vec2{1,2}", q - p, vec2<float> { 2, 2 });
    check_vec("vec2{1,2} * vec2{3,4}", p * q, vec2<float> { 3, 8 });
    check_vec("vec2{8,9} / vec2{2,3}", vec2<float> { 8, 9 } / vec2<float> { 2, 3 }, vec2<float> { 4, 3 });
    check_vec("vec2<int>{7,8} % vec2<int>{3,5}", vec2<int> { 7, 8 } % vec2<int> { 3, 5 }, vec2<int> { 1, 3 });

    check_vec("v + 1.0f", p + 1.0f, vec2<float> { 2, 3 });
    check_vec("1.0f + v", 1.0f + p, vec2<float> { 2, 3 });
    check_vec("v - 1.0f", p - 1.0f, vec2<float> { 0, 1 });
    check_vec("1.0f - v", 1.0f - p, vec2<float> { 0, -1 });
    check_vec("v * 2.0f", p * 2.0f, vec2<float> { 2, 4 });
    check_vec("2.0f * v", 2.0f * p, vec2<float> { 2, 4 });
    check_vec("v / 2.0f", p / 2.0f, vec2<float> { 0.5f, 1.0f });
    check_vec("2.0f / v", 2.0f / p, vec2<float> { 2, 1 });
    check_vec("v % 2.0f", vec2<float> { 3, 5 } % 2.0f, vec2<float> { 1, 1 });
    check_vec("2.0f % v", 2.0f % vec2<float> { 3, 5 }, vec2<float> { 2, 2 });
    check_vec("-v", -p, vec2<float> { -1, -2 });
    check_vec("+v", +p, vec2<float> { 1, 2 });

    vec3<float> acc { 1.0f, 1.0f, 1.0f };
    acc += vec3<float> { 1, 2, 3 };
    check_vec("acc += {1,2,3}", acc, vec3<float> { 2, 3, 4 });
    acc -= vec3<float> { 1, 1, 1 };
    check_vec("acc -= {1,1,1}", acc, vec3<float> { 1, 2, 3 });
    acc *= 2.0f;
    check_vec("acc *= 2.0f", acc, vec3<float> { 2, 4, 6 });
    acc /= 4.0f;
    check_vec("acc /= 4.0f", acc, vec3<float> { 0.5f, 1.0f, 1.5f });
    acc %= 0.5f;
    check_vec("acc %= 0.5f", acc, vec3<float> { 0, 0, 0 });

    check_bool("vec3{1,2,3} == vec3{1,2,3}", vec3<float> { 1, 2, 3 } == vec3<float> { 1, 2, 3 });
    check_bool("vec3{1,2,3} != vec3{1,2,4}", vec3<float> { 1, 2, 3 } != vec3<float> { 1, 2, 4 });
}

// MARK: 3. 分量式一元函数（元素类型不变）
void test_unary_same_type()
{
    section("3. 分量式一元函数（元素类型不变）");

    check_vec("abs({-1,2,-3})", mth::abs(vec3<float> { -1, 2, -3 }), vec3<float> { 1, 2, 3 });
    check_vec("abs(vec3<int>{-1,2,-3})", mth::abs(vec3<int> { -1, 2, -3 }), vec3<int> { 1, 2, 3 });
    check_vec("sign({-2,0,3})", mth::sign(vec3<float> { -2, 0, 3 }), vec3<float> { -1, 0, 1 });
    check_vec("fract({1.25,2.5,-0.75})", mth::fract(vec3<float> { 1.25f, 2.5f, -0.75f }), vec3<float> { 0.25f, 0.5f, 0.25f });
    check_vec("frac({1.25,2.5,-0.75})", mth::frac(vec3<float> { 1.25f, 2.5f, -0.75f }), vec3<float> { 0.25f, 0.5f, 0.25f });
    check_vec("trunc({1.75,-1.75,2.5})", mth::trunc(vec3<float> { 1.75f, -1.75f, 2.5f }), vec3<float> { 1, -1, 2 });
    check_vec("floor({1.75,-1.75,2.5})", mth::floor(vec3<float> { 1.75f, -1.75f, 2.5f }), vec3<float> { 1, -2, 2 });
    check_vec("ceil({1.75,-1.75,2.5})", mth::ceil(vec3<float> { 1.75f, -1.75f, 2.5f }), vec3<float> { 2, -1, 3 });
    check_vec("round({1.5,2.5,-1.5})", mth::round(vec3<float> { 1.5f, 2.5f, -1.5f }), vec3<float> { 2, 3, -2 });
    check_vec("roundeven({1.5,2.5,-1.5})", mth::roundeven(vec3<float> { 1.5f, 2.5f, -1.5f }), vec3<float> { 2, 2, -2 });
    check_vec("saturate({-1,0.5,2})", mth::saturate(vec3<float> { -1, 0.5f, 2 }), vec3<float> { 0, 0.5f, 1 });
}

// MARK: 4. 分量式单参数函数（元素类型 = 输入元素类型）
void test_unary_same_element_type()
{
    section("4. 分量式单参数函数（元素类型 = 输入元素类型）");

    // --- float 元素: 保留 float
    check_vec("sqrt(vec3<float>{4,9,16})", mth::sqrt(vec3<float> { 4, 9, 16 }), vec3<float> { 2, 3, 4 });
    check_vec("rsqrt(vec3<float>{4,16,1})", mth::rsqrt(vec3<float> { 4, 16, 1 }), vec3<float> { 0.5f, 0.25f, 1 });
    check_vec("inversesqrt(vec3<float>{4,4,4})", mth::inversesqrt(vec3<float> { 4, 4, 4 }), vec3<float> { 0.5f, 0.5f, 0.5f });
    check_vec("exp(vec3<float>{0,0,0})", mth::exp(vec3<float> { 0, 0, 0 }), vec3<float> { 1, 1, 1 });
    check_vec("exp2(vec3<float>{1,2,3})", mth::exp2(vec3<float> { 1, 2, 3 }), vec3<float> { 2, 4, 8 });
    check_vec("ln(vec3<float>{1,1,1})", mth::ln(vec3<float> { 1, 1, 1 }), vec3<float> { 0, 0, 0 });
    check_vec_near("ln({2,4,8})", mth::ln(vec3<float> { 2, 4, 8 }), vec3<float> { 0.693147f, 1.386294f, 2.079442f }, 1e-6);
    check_vec_near("lg({1000,100,10})", mth::lg(vec3<float> { 1000, 100, 10 }), vec3<float> { 3, 2, 1 }, 1e-6);
    check_vec_near("log2({8,4,2})", mth::log2(vec3<float> { 8, 4, 2 }), vec3<float> { 3, 2, 1 }, 1e-6);
    check_vec_near("log10({1000,100,10})", mth::log10(vec3<float> { 1000, 100, 10 }), vec3<float> { 3, 2, 1 }, 1e-6);
    check_vec("sin(vec3<float>{0,0,0})", mth::sin(vec3<float> { 0, 0, 0 }), vec3<float> { 0, 0, 0 });
    check_vec("cos(vec3<float>{0,0,0})", mth::cos(vec3<float> { 0, 0, 0 }), vec3<float> { 1, 1, 1 });
    check_vec("tan(vec3<float>{0,0,0})", mth::tan(vec3<float> { 0, 0, 0 }), vec3<float> { 0, 0, 0 });
    check_vec("asin(vec3<float>{0,0,0})", mth::asin(vec3<float> { 0, 0, 0 }), vec3<float> { 0, 0, 0 });
    check_vec("acos(vec3<float>{1,1,1})", mth::acos(vec3<float> { 1, 1, 1 }), vec3<float> { 0, 0, 0 });
    check_vec("atan(vec3<float>{0,0,0})", mth::atan(vec3<float> { 0, 0, 0 }), vec3<float> { 0, 0, 0 });

    // --- int 元素: 结果仍是 int（截断）
    check_vec("sqrt(vec3<int>{4,9,16})", mth::sqrt(vec3<int> { 4, 9, 16 }), vec3<int> { 2, 3, 4 });
    check_vec("sqrt(vec3<int>{2,3,4})", mth::sqrt(vec3<int> { 2, 3, 4 }), vec3<int> { 1, 1, 2 });
    check_vec("abs(vec3<int>{-1,2,-3})", mth::abs(vec3<int> { -1, 2, -3 }), vec3<int> { 1, 2, 3 });

    // --- 角度换算（float 元素）
    constexpr float pi = 3.141592654f;
    check_vec_near("deg({0,90,180})", mth::deg(vec3<float> { 0, 90, 180 }), vec3<float> { 0, pi / 2, pi }, 1e-5);
    check_vec_near("grad({0,100,200})", mth::grad(vec3<float> { 0, 100, 200 }), vec3<float> { 0, pi / 2, pi }, 1e-5);
    check_vec_near("turn({0,0.25,0.5})", mth::turn(vec3<float> { 0, 0.25f, 0.5f }), vec3<float> { 0, pi / 2, pi }, 1e-5);
    check_vec_near("todeg({0,pi/2,pi})", mth::todeg(vec3<float> { 0, pi / 2, pi }), vec3<float> { 0, 90, 180 }, 1e-4);
    check_vec_near("tograd({0,pi/2,pi})", mth::tograd(vec3<float> { 0, pi / 2, pi }), vec3<float> { 0, 100, 200 }, 1e-4);
    check_vec_near("toturn({0,pi/2,pi})", mth::toturn(vec3<float> { 0, pi / 2, pi }), vec3<float> { 0, 0.25f, 0.5f }, 1e-4);

    constexpr float tau = 6.283185307f;
    check_vec_near("normalize_angle({-1,0,10})", mth::normalize_angle(vec3<float> { -1, 0, 10 }), vec3<float> { tau - 1.0f, 0, 10 - tau }, 1e-5);
    check_vec_near("normalize_angle_signed({4,0,-4})", mth::normalize_angle_signed(vec3<float> { 4, 0, -4 }), vec3<float> { 4 - tau, 0, tau - 4 }, 1e-5);
}

// MARK: 5. 分量式二元 / 三元函数
void test_binary()
{
    section("5. 分量式二元 / 三元函数");

    const vec3<float> x { 1.0f, 5.0f, 3.0f };
    const vec3<float> y { 4.0f, 2.0f, 6.0f };

    check_vec("min(x, y)", mth::min(x, y), vec3<float> { 1, 2, 3 });
    check_vec("min(x, 2.5f)", mth::min(x, 2.5f), vec3<float> { 1, 2.5f, 2.5f });
    check_vec("min(2.5f, x)", mth::min(2.5f, x), vec3<float> { 1, 2.5f, 2.5f });
    check_vec("max(x, y)", mth::max(x, y), vec3<float> { 4, 5, 6 });
    check_vec("max(x, 2.5f)", mth::max(x, 2.5f), vec3<float> { 2.5f, 5, 3 });
    check_vec("clamp({0,-1,2}, 0.0f, 1.0f)", mth::clamp(vec3<float> { 0, -1, 2 }, 0.0f, 1.0f), vec3<float> { 0, 0, 1 });
    check_vec("clamp(v, lo, hi)", mth::clamp(vec3<float> { -1, 0.5f, 2 }, vec3<float> { 0, 0, 0 }, vec3<float> { 1, 1, 1 }), vec3<float> { 0, 0.5f, 1 });

    check_vec("lerp({0,0,0}, {10,20,30}, 0.5f)", mth::lerp(vec3<float> { 0, 0, 0 }, vec3<float> { 10, 20, 30 }, 0.5f), vec3<float> { 5, 10, 15 });
    check_vec("lerp(a, b, {0,0.5,1})", mth::lerp(vec3<float> { 0, 0, 0 }, vec3<float> { 10, 20, 30 }, vec3<float> { 0, 0.5f, 1 }), vec3<float> { 0, 10, 30 });
    check_vec("smoothstep({0,0,0}, {1,1,1}, 0.5f)", mth::smoothstep(vec3<float> { 0, 0, 0 }, vec3<float> { 1, 1, 1 }, 0.5f), vec3<float> { 0.5f, 0.5f, 0.5f });
    check_vec("smoothstep({0,0,0}, {1,1,1}, v)", mth::smoothstep(vec3<float> { 0, 0, 0 }, vec3<float> { 1, 1, 1 }, vec3<float> { 0, 0.5f, 1 }), vec3<float> { 0, 0.5f, 1 });
    check_vec("step({0.5,0.5,0.5}, {0,0.5,1})", mth::step(vec3<float> { 0.5f, 0.5f, 0.5f }, vec3<float> { 0, 0.5f, 1 }), vec3<float> { 0, 1, 1 });
    check_vec("step(0.5f, {0,0.5,1})", mth::step(0.5f, vec3<float> { 0, 0.5f, 1 }), vec3<float> { 0, 1, 1 });

    check_vec("pow({2,3,4}, {2,2,2})", mth::pow(vec3<float> { 2, 3, 4 }, vec3<float> { 2, 2, 2 }), vec3<float> { 4, 9, 16 });
    check_vec("pow({2,3,4}, 2.0f)", mth::pow(vec3<float> { 2, 3, 4 }, 2.0f), vec3<float> { 4, 9, 16 });
    check_vec("pow(vec3<int>{2,3,4}, 2)", mth::pow(vec3<int> { 2, 3, 4 }, 2), vec3<int> { 4, 9, 16 });
    check_vec("mod({-1,1,5}, 3.0f)", mth::mod(vec3<float> { -1, 1, 5 }, 3.0f), vec3<float> { 2, 1, 2 });
    check_vec("rem(vec3<int>{7,8,9}, 3)", mth::rem(vec3<int> { 7, 8, 9 }, 3), vec3<int> { 1, 2, 0 });
    check_vec("fmod({-5.5,5.5,4}, 2.0f)", mth::fmod(vec3<float> { -5.5f, 5.5f, 4 }, 2.0f), vec3<float> { -1.5f, 1.5f, 0 });
    check_vec("remainder({3,5,7}, 2.0f)", mth::remainder(vec3<float> { 3, 5, 7 }, 2.0f), vec3<float> { -1, 1, -1 });
    check_vec_near("atan2({0,1,0}, {1,1,-1})", mth::atan2(vec3<float> { 0, 1, 0 }, vec3<float> { 1, 1, -1 }), vec3<float> { 0, 3.141592654f / 4, 3.141592654f }, 1e-6);
    check_vec_near("log({2,2,2}, {8,4,2})", mth::log(vec3<float> { 2, 2, 2 }, vec3<float> { 8, 4, 2 }), vec3<float> { 3, 2, 1 }, 1e-6);
    check_vec("fma({2,3,4}, {2,2,2}, {1,1,1})", mth::fma(vec3<float> { 2, 3, 4 }, vec3<float> { 2, 2, 2 }, vec3<float> { 1, 1, 1 }), vec3<float> { 5, 7, 9 });
    check_vec("fma({2,3,4}, {2,2,2}, 1.0f)", mth::fma(vec3<float> { 2, 3, 4 }, vec3<float> { 2, 2, 2 }, 1.0f), vec3<float> { 5, 7, 9 });
}

// MARK: 6. 归约与几何（元素类型 = 输入元素类型）
void test_reduce_geometry()
{
    section("6. 归约与几何（元素类型 = 输入元素类型）");

    // --- dot
    check_double("dot(vec2<float>{1,2}, vec2<float>{3,4})", mth::dot(vec2<float> { 1, 2 }, vec2<float> { 3, 4 }), 11.0, 0.0);
    check_int("dot(vec3<int>{1,2,3}, vec3<int>{1,1,1})", mth::dot(vec3<int> { 1, 2, 3 }, vec3<int> { 1, 1, 1 }), 6);

    // --- norm
    check_double("norm_sq({1,2,2})", mth::norm_sq(vec3<float> { 1, 2, 2 }), 9.0, 0.0);
    check_double("norm({1,2,2})",    mth::norm(vec3<float> { 1, 2, 2 }),    3.0, 0.0);
    check_double("length_sq({1,2,2})", mth::length_sq(vec3<float> { 1, 2, 2 }), 9.0, 0.0);
    check_double("length({1,2,2})",    mth::length(vec3<float> { 1, 2, 2 }),    3.0, 0.0);
    check_double("magnitude_sq({1,2,2})", mth::magnitude_sq(vec3<float> { 1, 2, 2 }), 9.0, 0.0);
    check_double("magnitude({1,2,2})",    mth::magnitude(vec3<float> { 1, 2, 2 }),    3.0, 0.0);
    check_bool("norm / length / magnitude 同值",
        mth::norm(vec3<float> { 1, 2, 2 }) == mth::length(vec3<float> { 1, 2, 2 }) &&
        mth::norm(vec3<float> { 1, 2, 2 }) == mth::magnitude(vec3<float> { 1, 2, 2 }));

    // --- int 元素: 归约结果是 int
    check_int("norm_sq(vec3<int>{1,2,2}) -> int", mth::norm_sq(vec3<int> { 1, 2, 2 }), 9);
    check_int("norm(vec3<int>{0,3,4}) -> int", mth::norm(vec3<int> { 0, 3, 4 }), 5);
    check_int("sum(vec3<int>{1,2,3}) -> int", mth::sum(vec3<int> { 1, 2, 3 }), 6);

    // --- distance
    check_double("distance_sq({0,0}, {3,4})", mth::distance_sq(vec2<float> { 0, 0 }, vec2<float> { 3, 4 }), 25.0, 0.0);
    check_double("distance({0,0}, {3,4})",    mth::distance(vec2<float> { 0, 0 }, vec2<float> { 3, 4 }),    5.0,  0.0);

    // --- normalize（float 元素）
    check_vec_near("normalize({0,3,4})", mth::normalize(vec3<float> { 0, 3, 4 }), vec3<float> { 0, 0.6f, 0.8f }, 1e-6);
    check_double("norm(normalize({1,2,3}))", mth::norm(mth::normalize(vec3<float> { 1, 2, 3 })), 1.0, 1e-6);

    // --- direction
    check_vec("direction(v) == normalize(v)", mth::direction(vec3<float> { 0, 3, 4 }), mth::normalize(vec3<float> { 0, 3, 4 }));
    check_vec_near("direction({0,0}, {3,4})", mth::direction(vec2<float> { 0, 0 }, vec2<float> { 3, 4 }), vec2<float> { 0.6f, 0.8f }, 1e-6);
    check_vec_near("direction({1,2,3}, {4,6,8})", mth::direction(vec3<float> { 1, 2, 3 }, vec3<float> { 4, 6, 8 }), mth::normalize(vec3<float> { 3, 4, 5 }), 1e-6);

    // --- cross
    check_vec("cross({1,0,0}, {0,1,0})", mth::cross(vec3<float> { 1, 0, 0 }, vec3<float> { 0, 1, 0 }), vec3<float> { 0, 0, 1 });
    check_vec("cross({1,2,3}, {4,5,6})", mth::cross(vec3<float> { 1, 2, 3 }, vec3<float> { 4, 5, 6 }), vec3<float> { -3, 6, -3 });

    // --- reflect
    check_vec("reflect({1,-1,0}, {0,1,0})", mth::reflect(vec3<float> { 1, -1, 0 }, vec3<float> { 0, 1, 0 }), vec3<float> { 1, 1, 0 });

    // --- wedge
    check_double("wedge({1,0}, {0,1})", double(mth::wedge(vec2<float> { 1, 0 }, vec2<float> { 0, 1 })),  1.0, 0.0);
    check_double("wedge({1,2}, {3,4})", double(mth::wedge(vec2<float> { 1, 2 }, vec2<float> { 3, 4 })), -2.0, 0.0);
    check_double("wedge({3,4}, {1,2})", double(mth::wedge(vec2<float> { 3, 4 }, vec2<float> { 1, 2 })),  2.0, 0.0);
    check_double("wedge({1,2}, {2,4}) == 0", double(mth::wedge(vec2<float> { 1, 2 }, vec2<float> { 2, 4 })), 0.0, 0.0);

    // --- reduce
    check_double("sum({1,2,3})", mth::sum(vec3<float> { 1, 2, 3 }), 6.0, 0.0);
    check_double("product({2,3,4})", mth::product(vec3<float> { 2, 3, 4 }), 24.0, 0.0);
    check_double("min_component({3,-1,2})", double(mth::min_component(vec3<float> { 3, -1, 2 })), -1.0, 0.0);
    check_double("max_component({3,-1,2})", double(mth::max_component(vec3<float> { 3, -1, 2 })), 3.0, 0.0);

    // --- approx_equal / is
    check_bool("approx_equal({1,2,3}, {1,2,3})", mth::approx_equal(vec3<float> { 1, 2, 3 }, vec3<float> { 1, 2, 3 }));
    check_bool("!approx_equal({1,2,3}, {1,2,4})", !mth::approx_equal(vec3<float> { 1, 2, 3 }, vec3<float> { 1, 2, 4 }));
    check_bool("approx_equal({1,2,3}, {1,2,3.0005}, 1e-3)", mth::approx_equal(vec3<float> { 1, 2, 3 }, vec3<float> { 1, 2, 3.0005f }, 1e-3f));
    check_bool("!approx_equal({1,2,3}, {1,2,3.0005}, 1e-5)", !mth::approx_equal(vec3<float> { 1, 2, 3 }, vec3<float> { 1, 2, 3.0005f }, 1e-5f));

    const float inf = std::numeric_limits<float>::infinity();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    check_bool("any_nan({1,nan,3})", mth::any_nan(vec3<float> { 1, nan, 3 }));
    check_bool("!any_nan({1,2,3})", !mth::any_nan(vec3<float> { 1, 2, 3 }));
    check_bool("all_nan({nan,nan,nan})", mth::all_nan(vec3<float> { nan, nan, nan }));
    check_bool("any_inf({1,inf,3})", mth::any_inf(vec3<float> { 1, inf, 3 }));
    check_bool("all_finite({1,2,3})", mth::all_finite(vec3<float> { 1, 2, 3 }));
    check_bool("!all_finite({1,inf,3})", !mth::all_finite(vec3<float> { 1, inf, 3 }));
}

// MARK: 7. half 元素与元素类型提升（half + half = half）
void test_half_elements()
{
    section("7. half 元素与元素类型提升（half + half = half）");

    const vec3<half> hv { 1, 2, 3 };
    check_vec("vec3<half>{1,2,3} + {1,1,1}", hv + vec3<half> { 1, 1, 1 }, vec3<half> { 2, 3, 4 });
    check_vec("floor(vec3<half>{-1.5,2.5,3.5})", mth::floor(vec3<half> { -1.5, 2.5, 3.5 }), vec3<half> { -2, 2, 3 });
    check_vec("abs(vec3<half>{-1,2,-3})", mth::abs(vec3<half> { -1, 2, -3 }), vec3<half> { 1, 2, 3 });
    check_vec("saturate(vec3<half>{-1,0.5,2})", mth::saturate(vec3<half> { -1, 0.5, 2 }), vec3<half> { 0, 0.5, 1 });
    check_vec("sqrt(vec3<half>{4,9,16})", mth::sqrt(vec3<half> { 4, 9, 16 }), vec3<half> { 2, 3, 4 });
    check_vec("min(vec3<half>{1,5,3}, vec3<half>{4,2,6})", mth::min(vec3<half> { 1, 5, 3 }, vec3<half> { 4, 2, 6 }), vec3<half> { 1, 2, 3 });

    check_double("dot(vec3<half>{1,2,3}, {1,1,1})", mth::dot(hv, vec3<half> { 1, 1, 1 }), 6.0, 0.0);
    check_double("norm(vec3<half>{0,3,4})",   mth::norm(vec3<half> { 0, 3, 4 }),   5.0, 0.0);
    check_double("length(vec3<half>{0,3,4})", mth::length(vec3<half> { 0, 3, 4 }), 5.0, 0.0);
    check_vec("cross(vec3<half>, vec3<half>)", mth::cross(vec3<half> { 1, 0, 0 }, vec3<half> { 0, 1, 0 }), vec3<half> { 0, 0, 1 });

    // --- 元素类型契约（half 输入 → half 输出）
    check_bool("floor(vec3<half>) -> vec3<half>", std::is_same_v<decltype(mth::floor(vec3<half> {})), vec3<half> >);
    check_bool("sqrt(vec3<half>) -> vec3<half>", std::is_same_v<decltype(mth::sqrt(vec3<half> {})), vec3<half> >);
    check_bool("sin(vec3<half>) -> vec3<half>", std::is_same_v<decltype(mth::sin(vec3<half> {})), vec3<half> >);
    check_bool("dot(vec3<half>, vec3<half>) -> half", std::is_same_v<decltype(mth::dot(hv, hv)), half>);
    check_bool("norm(vec3<half>) -> half", std::is_same_v<decltype(mth::norm(hv)), half>);
    check_bool("min(vec3<half>, vec3<half>) -> vec3<half>", std::is_same_v<decltype(mth::min(hv, hv)), vec3<half> >);
    check_bool("cross(vec3<half>, vec3<half>) -> vec3<half>", std::is_same_v<decltype(mth::cross(hv, hv)), vec3<half> >);
}

// MARK: 8. 返回类型契约（输入元素类型 = 输出元素类型）
void test_contracts()
{
    section("8. 返回类型契约（输入元素类型 = 输出元素类型）");

    // --- 单参数函数: 返回 = 输入
    check_bool("abs(vec3<float>) -> vec3<float>", std::is_same_v<decltype(mth::abs(vec3<float> {})), vec3<float> >);
    check_bool("sqrt(vec3<float>) -> vec3<float>", std::is_same_v<decltype(mth::sqrt(vec3<float> {})), vec3<float> >);
    check_bool("sqrt(vec3<int>) -> vec3<int>", std::is_same_v<decltype(mth::sqrt(vec3<int> {})), vec3<int> >);
    check_bool("sqrt(vec3<half>) -> vec3<half>", std::is_same_v<decltype(mth::sqrt(vec3<half> {})), vec3<half> >);

    // --- 多参数函数: 返回 = unify_t<...>
    check_bool("min(vec3<float>, vec3<float>) -> vec3<float>", std::is_same_v<decltype(mth::min(vec3<float> {}, vec3<float> {})), vec3<float> >);
    check_bool("min(vec3<float>, 1.0) -> vec3<double>", std::is_same_v<decltype(mth::min(vec3<float> {}, 1.0)), vec3<double> >);
    check_bool("lerp(vec3<float>, vec3<float>, 0.5f) -> vec3<float>", std::is_same_v<decltype(mth::lerp(vec3<float> {}, vec3<float> {}, 0.5f)), vec3<float> >);
    check_bool("lerp(vec3<float>, vec3<float>, 0.5) -> vec3<double>", std::is_same_v<decltype(mth::lerp(vec3<float> {}, vec3<float> {}, 0.5)), vec3<double> >);
    check_bool("clamp(vec3<float>, 0.0f, 1.0f) -> vec3<float>", std::is_same_v<decltype(mth::clamp(vec3<float> {}, 0.0f, 1.0f)), vec3<float> >);
    check_bool("cross(vec3<int>, vec3<int>) -> vec3<int>", std::is_same_v<decltype(mth::cross(vec3<int> {}, vec3<int> {})), vec3<int> >);
    check_bool("normalize(vec3<int>) -> vec3<int>", std::is_same_v<decltype(mth::normalize(vec3<int> {})), vec3<int> >);
    check_bool("dot(vec3<float>, vec3<double>) -> double", std::is_same_v<decltype(mth::dot(vec3<float> {}, vec3<double> {})), double>);
    check_bool("dot(vec3<half>, vec3<half>) -> half", std::is_same_v<decltype(mth::dot(vec3<half> {}, vec3<half> {})), half>);

    // --- reduce
    check_bool("sum(vec3<float>) -> float", std::is_same_v<decltype(mth::sum(vec3<float> {})), float>);
    check_bool("sum(vec3<int>) -> int", std::is_same_v<decltype(mth::sum(vec3<int> {})), int>);
    check_bool("min_component(vec3<float>) -> float", std::is_same_v<decltype(mth::min_component(vec3<float> {})), float>);
    check_bool("approx_equal(vec3<float>, vec3<float>) -> bool", std::is_same_v<decltype(mth::approx_equal(vec3<float> {}, vec3<float> {})), bool>);

    // --- norm 家族契约：主名 + 别名一致
    check_bool("norm(vec3<float>) -> float", std::is_same_v<decltype(mth::norm(vec3<float> {})), float>);
    check_bool("norm_sq(vec3<int>) -> int", std::is_same_v<decltype(mth::norm_sq(vec3<int> {})), int>);
    check_bool("norm(vec3<int>) -> int", std::is_same_v<decltype(mth::norm(vec3<int> {})), int>);
    check_bool("length == norm 返回类型", std::is_same_v<decltype(mth::length(vec3<float> {})), decltype(mth::norm(vec3<float> {}))>);
    check_bool("magnitude == norm 返回类型", std::is_same_v<decltype(mth::magnitude(vec3<float> {})), decltype(mth::norm(vec3<float> {}))>);
    check_bool("norm_sq(vec3<int>) == dot 返回类型", std::is_same_v<decltype(mth::norm_sq(vec3<int> {})), decltype(mth::dot(vec3<int> {}, vec3<int> {}))>);

    // --- direction 契约
    check_bool("direction(1 参) == normalize 返回类型", std::is_same_v<decltype(mth::direction(vec3<float> {})), decltype(mth::normalize(vec3<float> {}))>);
    check_bool("direction(vec3<float>, vec3<float>) -> vec3<float>", std::is_same_v<decltype(mth::direction(vec3<float> {}, vec3<float> {})), vec3<float> >);
    check_bool("direction(vec3<int>, vec3<int>) -> vec3<int>", std::is_same_v<decltype(mth::direction(vec3<int> {}, vec3<int> {})), vec3<int> >);
    check_bool("direction(vec3<half>, vec3<half>) -> vec3<half>", std::is_same_v<decltype(mth::direction(vec3<half> {}, vec3<half> {})), vec3<half> >);
}
}

// MARK: main
int main()
{
    useUTF8();

    printf(
        "%s%s mth_02_vec: vec 的分量式求值函数 / 归约 / 几何检验 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(vec3<float>) = %zu, vec_size_v = %zu\n",
        sizeof(mth::vec3<float>), mth::vec_size_v<mth::vec3<float> >
    );

    test_basics();
    test_operators();
    test_unary_same_type();
    test_unary_same_element_type();
    test_binary();
    test_reduce_geometry();
    test_half_elements();
    test_contracts();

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
