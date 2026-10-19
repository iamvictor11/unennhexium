// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// mth_01_half —— 检验 kawaii::mth::half 与 internal/mth 下各求值函数的适配
//
//   1. 位级往返: half -> float / double -> half（全 65536 个位模式）
//   2. 舍入: 就近偶数、次正规、溢出边界
//   3. 返回 half 的求值函数（common_t 落在 half 上）
//   4. 返回 float 的求值函数（promote_t: half -> float）
//   5. 类型提升: common_t / promote_t 与 int / float / double 混用
//   6. 运算符 / 赋值 / 比较
//   7. 特殊值: inf / NaN / 有符号零
//   8. numeric_limits / constant / std::hash
//
// 注: constant::pi / tau / e / phi / sqrt2 / ln2 / ln10 现在以 half 也能实例化
//     （常量先落到 double 再转成 T，避开了 half_t(double / float / int) 的重载歧义），
//     第 8 节会逐个核对它们在 half 上的取值。

#include "kua.hxx"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <limits>
#include <type_traits>
#include <utility>

namespace mth  = kawaii::mth;
namespace ansi = kawaii::ansi;

using mth::half;

// MARK: 编译期不变量
static_assert(sizeof(half) == 2, "half 必须是 2 字节");
static_assert(std::is_trivially_copyable_v<half>);
static_assert(std::is_standard_layout_v<half>);

// half 本身不是内建算术类型，靠 is_half_v 挂进 arithmetic 概念
static_assert(!std::is_arithmetic_v<half>);
static_assert(kawaii_internal::mth::is_half_v<half>);
static_assert(kawaii_internal::mth::is_half_v<const half>);
static_assert(kawaii_internal::mth::is_half_v<const volatile half>);
static_assert(!kawaii_internal::mth::is_half_v<float>);
static_assert(kawaii_internal::mth::arithmetic<half>);
static_assert(kawaii_internal::mth::arithmetic<const half>);
static_assert(!kawaii_internal::mth::arithmetic<bool>);

// 构造是 explicit 的，但 half -> float 是隐式的
static_assert(!std::is_convertible_v<float, half>);
static_assert(!std::is_convertible_v<int, half>);
static_assert(std::is_convertible_v<half, float>);
static_assert(std::is_convertible_v<half, double>);

namespace
{
int g_pass = 0;
int g_fail = 0;

const char* const kGreen = ansi::fg_green.data();
const char* const kRed   = ansi::fg_red.data();
const char* const kReset = ansi::reset.data();

// MARK: 构造 helper
// 用位模式构造（不做任何舍入）
constexpr half hb(uint16_t bits) noexcept { return half::from_bits(bits); }
// 走 double 通道构造
constexpr half hd(double value) noexcept { return half { value }; }
// 走 float 通道构造
constexpr half hf(float value) noexcept { return half { value }; }

// MARK: 上报 helper
void record(bool ok, const char* label)
{
    if (ok) { ++g_pass; }
    else { ++g_fail; }
    printf("  %s%s%s %-34s ", ok ? kGreen : kRed, ok ? "ok" : "FAIL", kReset, label);
}

void section(const char* title)
{
    printf("\n%s%s== %s ==%s\n", ansi::bold.data(), ansi::fg_cyan.data(), title, kReset);
}

// NaN 只要求仍是 NaN（信号 NaN 会被静默化，位模式不保证原样）
bool same_value(half a, half b) noexcept
{
    if (a.raw() == b.raw()) return true;
    return mth::isnan(a) && mth::isnan(b);
}

// half_from_float / half_from_double 返回的是 uint16_t 位模式，这里按位比较（NaN 同上）
bool same_bits(uint16_t a, uint16_t b) noexcept
{
    if (a == b) return true;
    return mth::isnan(hb(a)) && mth::isnan(hb(b));
}

void check_half(const char* label, half got, half want)
{
    record(same_value(got, want), label);
    printf("got 0x%04X (%-10g) want 0x%04X (%-10g)\n", unsigned(got.raw()), double(got.tofloat()), unsigned(want.raw()), double(want.tofloat()));
}

void check_bits(const char* label, uint16_t got, uint16_t want)
{
    record(got == want, label);
    printf("got 0x%04X want 0x%04X\n", unsigned(got), unsigned(want));
}

bool near(float got, float want, float eps) noexcept
{
    if (std::isnan(want)) return std::isnan(got);
    if (std::isinf(want)) return got == want;
    if (std::isnan(got) || std::isinf(got)) return false;

    const float diff = std::fabs(got - want);
    if (eps <= 0.0f) return diff == 0.0f;

    const float scale = std::fmax(1.0f, std::fabs(want));
    return diff <= eps * scale;
}

void check_float(const char* label, float got, float want, float eps)
{
    record(near(got, want, eps), label);
    printf("got %-13.9g want %-13.9g (eps %g)\n", double(got), double(want), double(eps));
}

void check_double(const char* label, double got, double want, double eps)
{
    const bool ok =
        (std::isnan(want) && std::isnan(got)) ||
        (got == want) ||
        (std::fabs(got - want) <= eps * std::fmax(1.0, std::fabs(want)));
    record(ok, label);
    printf("got %-17.12g want %-17.12g (eps %g)\n", got, want, eps);
}

void check_int(const char* label, long long got, long long want)
{
    record(got == want, label);
    printf("got %-13lld want %-13lld\n", got, want);
}

void check_bool(const char* label, bool ok)
{
    record(ok, label);
    printf("got %s\n", ok ? "true" : "false");
}

// 批量检验的计数器
struct tally final
{
    int bad = 0;
    unsigned first = 0;

    void hit(unsigned index) noexcept
    {
        if (bad == 0) first = index;
        ++bad;
    }
};

void check_count(const char* label, int total, const tally& t)
{
    record(t.bad == 0, label);
    if (t.bad == 0) printf("%d/%d 全部一致\n", total, total);
    else printf("%d/%d 不一致, 首个出错位模式 0x%04X\n", t.bad, total, t.first);
}

// MARK: 1. 位级往返
void test_roundtrip()
{
    section("1. 位级往返 half -> float / double -> half（全 65536 个位模式）");

    tally bad_float, bad_double, bad_accessor;
    int count_normal = 0, count_subnormal = 0, count_inf = 0, count_nan = 0, count_zero = 0;

    for (unsigned i = 0; i < 0x10000u; ++i)
    {
        const auto bits = static_cast<uint16_t>(i);
        const half h = hb(bits);

        // half -> float 是精确的，float -> half 对可精确表示的值必须原样返回
        const float f  = mth::half_to_float(bits);
        const double d = static_cast<double>(f);

        if (!same_bits(mth::half_from_float(f), bits)) bad_float.hit(i);
        if (!same_bits(mth::half_from_double(d), bits)) bad_double.hit(i);

        // 隐式转换 / tofloat / todouble 必须与 half_to_float 位级一致（含 NaN 位模式）
        const bool accessor_ok =
            std::bit_cast<uint32_t>(static_cast<float>(h)) == std::bit_cast<uint32_t>(f) &&
            std::bit_cast<uint32_t>(h.tofloat()) == std::bit_cast<uint32_t>(f) &&
            std::bit_cast<uint64_t>(h.todouble()) == std::bit_cast<uint64_t>(d);
        if (!accessor_ok) bad_accessor.hit(i);

        // 顺带统计覆盖到的数值类别
        if ((bits & 0x7FFFu) == 0x7C00u) { ++count_inf; }
        else if ((bits & 0x7C00u) == 0x7C00u) { ++count_nan; }
        else if ((bits & 0x7FFFu) == 0x0000u) { ++count_zero; }
        else if ((bits & 0x7C00u) == 0x0000u) { ++count_subnormal; }
        else { ++count_normal; }
    }

    check_count("half_from_float(half_to_float(bits))", 0x10000, bad_float);
    check_count("half_from_double(half_to_float(bits))", 0x10000, bad_double);
    check_count("float(h) / h.tofloat() / h.todouble()", 0x10000, bad_accessor);

    printf("  覆盖: 正规 %d, 次正规 %d, 零 %d, inf %d, NaN %d\n",
        count_normal, count_subnormal, count_zero, count_inf, count_nan);
}

// MARK: 2. 舍入
void test_rounding()
{
    section("2. 就近偶数舍入 / 次正规 / 溢出边界（float 与 double 两条通道）");

    // --- 平局取偶: 1.0 与 1.0 + 2^-10 之间
    check_bits("half_from_float(1 + 2^-11)", mth::half_from_float(1.0f + 0x1p-11f), 0x3C00);
    check_bits("half_from_float(1 + 3*2^-11)", mth::half_from_float(1.0f + 3.0f * 0x1p-11f), 0x3C02);
    // --- 大于平局则进位
    check_bits("half_from_float(1 + 2^-11 + 2^-23)", mth::half_from_float(1.0f + 0x1p-11f + 0x1p-23f), 0x3C01);
    // --- 负数同理
    check_bits("half_from_float(-(1 + 2^-11))", mth::half_from_float(-(1.0f + 0x1p-11f)), 0xBC00);
    check_bits("half_from_double(-(1 + 3*2^-11))", mth::half_from_double(-(1.0 + 3.0 * 0x1p-11)), 0xBC02);

    // --- 次正规: 2^-25 是 0 与 2^-24 的平局，取偶 -> 0
    check_bits("half_from_float(2^-25)", mth::half_from_float(0x1p-25f), 0x0000);
    check_bits("half_from_double(2^-25)", mth::half_from_double(0x1p-25), 0x0000);
    check_bits("half_from_float(3*2^-25)", mth::half_from_float(3.0f * 0x1p-25f), 0x0002);
    check_bits("half_from_double(1.5*2^-24)", mth::half_from_double(0x1.8p-24), 0x0002);
    check_bits("half_from_float(2^-26)", mth::half_from_float(0x1p-26f), 0x0000);
    check_bits("half_from_float(2^-24)", mth::half_from_float(0x1p-24f), 0x0001);

    // --- 次正规 -> 最小正规 的进位
    check_bits("half_from_double(0x1.ffcp-15) 平局", mth::half_from_double(0x1.ffcp-15), 0x0400);
    check_bits("half_from_double(0x1.ff8p-15) 舍去", mth::half_from_double(0x1.ff8p-15), 0x03FF);

    // --- 溢出: 65520 是 65504 与 65536 的平局，取偶落到 inf
    check_bits("half_from_float(65504)", mth::half_from_float(65504.0f), 0x7BFF);
    check_bits("half_from_float(65519)", mth::half_from_float(65519.0f), 0x7BFF);
    check_bits("half_from_float(65520)", mth::half_from_float(65520.0f), 0x7C00);
    check_bits("half_from_float(-65520)", mth::half_from_float(-65520.0f), 0xFC00);
    check_bits("half_from_double(65520)", mth::half_from_double(65520.0), 0x7C00);
    check_bits("half_from_float(65535)", mth::half_from_float(65535.0f), 0x7C00);

    // --- 普通舍入
    check_bits("half_from_float(1/3)", mth::half_from_float(1.0f / 3.0f), 0x3555);
    check_bits("half_from_double(0.1)", mth::half_from_double(0.1), 0x2E66);
}

// MARK: 3. 返回 half 的求值函数
void test_half_results()
{
    section("3. 返回 half 的求值函数（两个 half 参与运算时 common_t 落在 half）");

    // --- 余数族
    check_half("rem(5.5, 2)", mth::rem(hd(5.5), hd(2.0)), hb(0x3E00));
    check_half("fmod(-5.5, 2)", mth::fmod(hd(-5.5), hd(2.0)), hb(0xBE00));
    check_half("remainder(5, 2)", mth::remainder(hd(5.0), hd(2.0)), hb(0x3C00));
    check_half("remainder(7, 2)", mth::remainder(hd(7.0), hd(2.0)), hb(0xBC00));
    check_half("remainder(3, 2) 平局取偶", mth::remainder(hd(3.0), hd(2.0)), hb(0xBC00));
    check_half("mod(-5.5, 2)", mth::mod(hd(-5.5), hd(2.0)), hb(0x3800));
    check_half("mod(5.5, -2)", mth::mod(hd(5.5), hd(-2.0)), hb(0xB800));
    check_half("quot(7.5, 2)", mth::quot(hd(7.5), hd(2.0)), hb(0x4200));
    check_half("quot(-7.5, 2)", mth::quot(hd(-7.5), hd(2.0)), hb(0xC200));
    check_half("quot(7.5, 0.5)", mth::quot(hd(7.5), hd(0.5)), hb(0x4B80));
    {
        const auto qr = mth::divmod(hd(7.5), hd(2.0));
        check_half("divmod(7.5, 2).quot", qr.quot, hb(0x4200));
        check_half("divmod(7.5, 2).rem", qr.rem, hb(0x3E00));
    }

    // --- 绝对值 / 符号 / 小数部分
    check_half("abs(-3.5)", mth::abs(hd(-3.5)), hb(0x4300));
    check_half("abs(-0)", mth::abs(hb(0x8000)), hb(0x0000));
    check_half("sign(-2.5)", mth::sign(hd(-2.5)), hb(0xBC00));
    check_half("sign(0.5)", mth::sign(hd(0.5)), hb(0x3C00));
    check_half("sign(-0) -> +0", mth::sign(hb(0x8000)), hb(0x0000));
    check_half("fract(3.75)", mth::fract(hd(3.75)), hb(0x3A00));
    check_half("fract(-3.75)", mth::fract(hd(-3.75)), hb(0x3400));
    check_half("frac(3.75)", mth::frac(hd(3.75)), hb(0x3A00));

    // --- 取整
    check_half("trunc(3.75)", mth::trunc(hd(3.75)), hb(0x4200));
    check_half("trunc(-3.75)", mth::trunc(hd(-3.75)), hb(0xC200));
    check_half("floor(-3.5)", mth::floor(hd(-3.5)), hb(0xC400));
    check_half("ceil(-3.5)", mth::ceil(hd(-3.5)), hb(0xC200));
    check_half("round(2.5) 远离零", mth::round(hd(2.5)), hb(0x4200));
    check_half("round(-3.5) 远离零", mth::round(hd(-3.5)), hb(0xC400));
    check_half("roundeven(2.5)", mth::roundeven(hd(2.5)), hb(0x4000));
    check_half("roundeven(3.5)", mth::roundeven(hd(3.5)), hb(0x4400));

    // --- 取值 / 区间 / 插值 / 阶跃
    check_half("min(1.5, 2.5)", mth::min(hd(1.5), hd(2.5)), hb(0x3E00));
    check_half("max(1.5, 2.5)", mth::max(hd(1.5), hd(2.5)), hb(0x4100));
    check_half("clamp(5, 0, 1)", mth::clamp(hd(5.0), hd(0.0), hd(1.0)), hb(0x3C00));
    check_half("lerp(0, 10, 0.25)", mth::lerp(hd(0.0), hd(10.0), hd(0.25)), hb(0x4100));
    check_half("inv_lerp(0, 10, 2.5)", mth::inv_lerp(hd(0.0), hd(10.0), hd(2.5)), hb(0x3400));
    check_half("saturate(-1)", mth::saturate(hd(-1.0)), hb(0x0000));
    check_half("saturate(1.5)", mth::saturate(hd(1.5)), hb(0x3C00));
    check_half("wrap(5.5, 2)", mth::wrap(hd(5.5), hd(2.0)), hb(0x3E00));
    check_half("wrap(-0.5, 2)", mth::wrap(hd(-0.5), hd(2.0)), hb(0x3E00));
    check_half("step(0.5, 0.25)", mth::step(hd(0.5), hd(0.25)), hb(0x0000));
    check_half("step(0.5, 0.5)", mth::step(hd(0.5), hd(0.5)), hb(0x3C00));
}

// MARK: 4. 返回 float 的求值函数
void test_float_results()
{
    section("4. 返回 float 的求值函数（promote_t: half -> float）");

    // --- 平凡 / 精确
    check_float("sqrt(4)", mth::sqrt(hd(4.0)), 2.0f, 0.0f);
    check_float("sqrt(2)", mth::sqrt(hd(2.0)), 1.414213562f, 1e-6f);
    check_float("rsqrt(4)", mth::rsqrt(hd(4.0)), 0.5f, 0.0f);
    check_float("rsqrt(2)", mth::rsqrt(hd(2.0)), 0.707106781f, 1e-6f);
    check_float("inversesqrt(4)", mth::inversesqrt(hd(4.0)), 0.5f, 0.0f);

    // --- 指数 / 对数
    check_float("exp(0)", mth::exp(hd(0.0)), 1.0f, 0.0f);
    check_float("exp(1)", mth::exp(hd(1.0)), 2.718281828f, 1e-6f);
    check_float("exp2(3)", mth::exp2(hd(3.0)), 8.0f, 0.0f);
    check_float("exp2(-2)", mth::exp2(hd(-2.0)), 0.25f, 0.0f);
    check_float("ln(1)", mth::ln(hd(1.0)), 0.0f, 0.0f);
    check_float("ln(2)", mth::ln(hd(2.0)), 0.693147181f, 1e-6f);
    check_float("lg(1000)", mth::lg(hd(1000.0)), 3.0f, 1e-6f);
    check_float("log2(8)", mth::log2(hd(8.0)), 3.0f, 1e-6f);
    check_float("log10(100)", mth::log10(hd(100.0)), 2.0f, 1e-6f);
    check_float("log(2, 8)", mth::log(hd(2.0), hd(8.0)), 3.0f, 1e-6f);

    // --- 幂与乘加
    check_float("pow(2, 10)", mth::pow(hd(2.0), hd(10.0)), 1024.0f, 0.0f);
    check_float("pow(4, 0.5)", mth::pow(hd(4.0), hd(0.5)), 2.0f, 1e-6f);
    check_float("fma(2, 3, 4)", mth::fma(hd(2.0), hd(3.0), hd(4.0)), 10.0f, 0.0f);

    // --- 阶跃
    check_float("smoothstep(0, 1, 0.5)", mth::smoothstep(hd(0.0), hd(1.0), hd(0.5)), 0.5f, 0.0f);
    check_float("smoothstep(0, 1, -1)", mth::smoothstep(hd(0.0), hd(1.0), hd(-1.0)), 0.0f, 0.0f);
    check_float("smoothstep(0, 1, 2)", mth::smoothstep(hd(0.0), hd(1.0), hd(2.0)), 1.0f, 0.0f);

    // --- 三角函数
    check_float("sin(0)", mth::sin(hd(0.0)), 0.0f, 0.0f);
    check_float("sin(0.5)", mth::sin(hd(0.5)), 0.479425539f, 1e-6f);
    check_float("cos(0)", mth::cos(hd(0.0)), 1.0f, 0.0f);
    check_float("cos(0.5)", mth::cos(hd(0.5)), 0.877582562f, 1e-6f);
    check_float("tan(0.5)", mth::tan(hd(0.5)), 0.546302490f, 1e-6f);
    check_float("asin(0.5)", mth::asin(hd(0.5)), 0.523598776f, 1e-6f);
    check_float("acos(0.5)", mth::acos(hd(0.5)), 1.047197551f, 1e-6f);
    check_float("atan(1)", mth::atan(hd(1.0)), 0.785398163f, 1e-6f);
    check_float("atan2(1, -1)", mth::atan2(hd(1.0), hd(-1.0)), 2.356194490f, 1e-6f);

    // --- 角度换算（互相自洽）
    check_float("deg(180)", mth::deg(hd(180.0)), 3.141592654f, 1e-6f);
    check_float("grad(200)", mth::grad(hd(200.0)), 3.141592654f, 1e-6f);
    check_float("turn(0.5)", mth::turn(hd(0.5)), 3.141592654f, 1e-6f);
    check_float("todeg(deg(90))", mth::todeg(mth::deg(hd(90.0))), 90.0f, 1e-4f);
    check_float("tograd(deg(45))", mth::tograd(mth::deg(hd(45.0))), 50.0f, 1e-4f);
    check_float("toturn(deg(180))", mth::toturn(mth::deg(hd(180.0))), 0.5f, 1e-4f);
    check_float("normalize_angle(-1)", mth::normalize_angle(hd(-1.0)), 5.283185307f, 1e-6f);
    check_float("normalize_angle(10)", mth::normalize_angle(hd(10.0)), 3.716814693f, 1e-6f);
    check_float("normalize_angle_signed(4)", mth::normalize_angle_signed(hd(4.0)), -2.283185307f, 1e-6f);
    check_float("normalize_angle_signed(0)", mth::normalize_angle_signed(hd(0.0)), 0.0f, 1e-6f);
}

// MARK: 5. 类型提升
void test_promotion()
{
    section("5. 类型提升：common_t / promote_t");

    // --- half 本身就贴着 is_half_v / arithmetic（含 cv 限定）
    check_bool("is_half_v<half>", kawaii_internal::mth::is_half_v<half>);
    check_bool("is_half_v<const half>", kawaii_internal::mth::is_half_v<const half>);
    check_bool("is_half_v<const volatile half>", kawaii_internal::mth::is_half_v<const volatile half>);
    check_bool("!is_half_v<float>", !kawaii_internal::mth::is_half_v<float>);
    check_bool("arithmetic<const half>", kawaii_internal::mth::arithmetic<const half>);

    // --- half 与 half 一起算，仍留在 half
    check_bool("min(half, half) -> half", std::is_same_v<decltype(mth::min(hd(1.0), hd(2.0))), half>);
    check_bool("max(half, half) -> half", std::is_same_v<decltype(mth::max(hd(1.0), hd(2.0))), half>);
    check_bool("rem(half, half) -> half", std::is_same_v<decltype(mth::rem(hd(1.0), hd(2.0))), half>);
    check_bool("step(half, half) -> half", std::is_same_v<decltype(mth::step(hd(1.0), hd(2.0))), half>);
    check_bool("clamp(half, half, half) -> half", std::is_same_v<decltype(mth::clamp(hd(1.0), hd(0.0), hd(2.0))), half>);
    check_bool("lerp(half, half, half) -> half", std::is_same_v<decltype(mth::lerp(hd(0.0), hd(1.0), hd(0.5))), half>);
    check_bool("inv_lerp(half, half, half) -> half", std::is_same_v<decltype(mth::inv_lerp(hd(0.0), hd(1.0), hd(0.5))), half>);
    check_bool("abs(half) -> half", std::is_same_v<decltype(mth::abs(hd(-1.0))), half>);
    check_bool("saturate(half) -> half", std::is_same_v<decltype(mth::saturate(hd(1.0))), half>);
    check_bool("quot(half, half) -> half", std::is_same_v<decltype(mth::quot(hd(3.0), hd(2.0))), half>);

    // --- 与原生类型混用，提升到原生类型
    check_bool("min(half, float) -> float", std::is_same_v<decltype(mth::min(hd(1.0), 1.0f)), float>);
    check_bool("min(half, double) -> double", std::is_same_v<decltype(mth::min(hd(1.0), 1.0)), double>);
    check_bool("min(half, int) -> float", std::is_same_v<decltype(mth::min(hd(1.0), 1)), float>);
    check_bool("clamp(half, float, float) -> float", std::is_same_v<decltype(mth::clamp(hd(1.0), 0.0f, 2.0f)), float>);
    check_bool("lerp(half, half, float) -> float", std::is_same_v<decltype(mth::lerp(hd(0.0), hd(1.0), 0.5f)), float>);
    check_bool("step(half, float) -> float", std::is_same_v<decltype(mth::step(hd(0.5), 0.25f)), float>);
    check_bool("rem(half, int) -> float", std::is_same_v<decltype(mth::rem(hd(5.5), 2)), float>);

    // --- 单参数求值函数走 promote_t
    check_bool("sqrt(half) -> float", std::is_same_v<decltype(mth::sqrt(hd(4.0))), float>);
    check_bool("sqrt(const half&) -> float", std::is_same_v<decltype(mth::sqrt(std::declval<const half&>())), float>);
    check_bool("sqrt(float) -> float", std::is_same_v<decltype(mth::sqrt(4.0f)), float>);
    check_bool("sqrt(double) -> double", std::is_same_v<decltype(mth::sqrt(4.0)), double>);
    check_bool("sqrt(int) -> double", std::is_same_v<decltype(mth::sqrt(4)), double>);
    check_bool("sin(half) -> float", std::is_same_v<decltype(mth::sin(hd(1.0))), float>);
    check_bool("deg(half) -> float", std::is_same_v<decltype(mth::deg(hd(1.0))), float>);
    check_bool("normalize_angle(half) -> float", std::is_same_v<decltype(mth::normalize_angle(hd(1.0))), float>);
    check_bool("pow(half, half) -> float", std::is_same_v<decltype(mth::pow(hd(2.0), hd(3.0))), float>);
    check_bool("pow(half, int) -> float", std::is_same_v<decltype(mth::pow(hd(2.0), 3)), float>);
    check_bool("pow(int, double) -> double", std::is_same_v<decltype(mth::pow(2, 3.0)), double>);
    check_bool("fma(half, half, half) -> float", std::is_same_v<decltype(mth::fma(hd(1.0), hd(1.0), hd(1.0))), float>);
    check_bool("smoothstep(half, half, half) -> float", std::is_same_v<decltype(mth::smoothstep(hd(0.0), hd(1.0), hd(0.5))), float>);
    check_bool("atan2(half, half) -> float", std::is_same_v<decltype(mth::atan2(hd(1.0), hd(1.0))), float>);

    // --- 混用后的实际取值
    check_float("min(half(1.5), 2)", mth::min(hd(1.5), 2), 1.5f, 0.0f);
    check_float("max(half(-1), 0)", mth::max(hd(-1.0), 0), 0.0f, 0.0f);
    check_float("clamp(half(5), 0.0f, 1.0f)", mth::clamp(hd(5.0), 0.0f, 1.0f), 1.0f, 0.0f);
    check_float("step(half(0.5), 0.25f)", mth::step(hd(0.5), 0.25f), 0.0f, 0.0f);
    check_float("rem(half(5.5), 2)", mth::rem(hd(5.5), 2), 1.5f, 0.0f);
    check_float("lerp(half(0), half(10), 0.25f)", mth::lerp(hd(0.0), hd(10.0), 0.25f), 2.5f, 0.0f);
    check_double("lerp(half(0), half(10), 0.25)", mth::lerp(hd(0.0), hd(10.0), 0.25), 2.5, 0.0);

    // --- approx_equal: half 与 half 时用 half 自己的 epsilon(0x1400 = 2^-10) 比较
    check_bool("approx_equal(0.5, 0.5)", mth::approx_equal(hd(0.5), hd(0.5)));
    check_bool("approx_equal(0.5, 0.5 + 2^-11)", mth::approx_equal(hd(0.5), hb(0x3801)));
    check_bool("approx_equal(0.5, 0.5 + 2^-10) 边界", mth::approx_equal(hd(0.5), hb(0x3802)));
    check_bool("!approx_equal(0.5, 0.5 + 3*2^-11)", !mth::approx_equal(hd(0.5), hb(0x3803)));
    check_bool("approx_equal(1, 2, eps=1)", mth::approx_equal(hd(1.0), hd(2.0), hd(1.0)));
    check_bool("!approx_equal(1, 2, eps=0.5)", !mth::approx_equal(hd(1.0), hd(2.0), hd(0.5)));
    check_bool("approx_equal(inf, inf)", mth::approx_equal(hb(0x7C00), hb(0x7C00)));
    check_bool("!approx_equal(NaN, NaN)", !mth::approx_equal(hb(0x7E00), hb(0x7E00)));
    check_bool("approx_equal(half, float)", mth::approx_equal(hd(1.0), 1.0f));

    // --- 整数参数：整数快路径也统一归到 promote_t
    check_bool("pow(int, int) -> double", std::is_same_v<decltype(mth::pow(2, 3)), double>);
    check_double("pow(2, 10) 整数快路径", mth::pow(2, 10), 1024.0, 0.0);
    check_double("pow(3, 0)", mth::pow(3, 0), 1.0, 0.0);
    check_double("pow(2, -1) 负指数走浮点", mth::pow(2, -1), 0.5, 0.0);
    check_int("quot(int, int) -> int", mth::quot(7, 2), 3);
    check_int("quot(int, int) 负数截断", mth::quot(-7, 2), -3);
}

// MARK: 6. 运算符 / 赋值 / 比较
void test_operators()
{
    section("6. 运算符 / 赋值 / 比较");

    check_half("1.5 + 2.25", hd(1.5) + hd(2.25), hb(0x4380));
    check_half("3.0 * 1.5", hd(3.0) * hd(1.5), hb(0x4480));
    check_half("10.0 / 4.0", hd(10.0) / hd(4.0), hb(0x4100));
    check_half("1.0 - 2.0", hd(1.0) - hd(2.0), hb(0xBC00));
    check_half("-1.5", -hd(1.5), hb(0xBE00));
    check_half("+1.5", +hd(1.5), hb(0x3E00));

    {
        half acc = hd(1.0);
        acc += hd(2.0);
        check_half("1.0 += 2.0", acc, hb(0x4200));
        acc -= hd(0.5);
        check_half("3.0 -= 0.5", acc, hb(0x4100));
        acc *= hd(2.0);
        check_half("2.5 *= 2.0", acc, hb(0x4500));
        acc /= hd(5.0);
        check_half("5.0 /= 5.0", acc, hb(0x3C00));
    }

    {
        half v = hb(0x0000);
        v = 2.25;
        check_half("v = 2.25 (double)", v, hb(0x4080));
        v = 0.5f;
        check_half("v = 0.5f (float)", v, hb(0x3800));
        v = 7;
        check_half("v = 7 (int)", v, hb(0x4700));
    }

    check_half("half{1.5f}", half { 1.5f }, hb(0x3E00));
    check_half("half{1.5}", half { 1.5 }, hb(0x3E00));
    check_half("half{3}", half { 3 }, hb(0x4200));
    // float 通道与 double 通道对同一个精确值必须给出相同结果
    check_half("hf(0.5f)", hf(0.5f), hb(0x3800));
    check_half("hf(1/3f)", hf(1.0f / 3.0f), hb(0x3555));

    check_float("float f = half(0.25)", hd(0.25), 0.25f, 0.0f);
    check_double("half(0.5).todouble()", hd(0.5).todouble(), 0.5, 0.0);

    check_bool("1.5 < 2.5", hd(1.5) < hd(2.5));
    check_bool("2.5 <= 2.5", hd(2.5) <= hd(2.5));
    check_bool("1.5 != 2.5", hd(1.5) != hd(2.5));
    check_bool("2.5 > 1.5", hd(2.5) > hd(1.5));
    check_bool("2.5 >= 2.5", hd(2.5) >= hd(2.5));
}

// MARK: 7. 特殊值
void test_special_values()
{
    section("7. 特殊值：inf / NaN / 有符号零 / 运算边界");

    const half pinf  = hb(0x7C00);
    const half ninf  = hb(0xFC00);
    const half qnan  = hb(0x7E00);
    const half snan  = hb(0x7C01);
    const half pzero = hb(0x0000);
    const half nzero = hb(0x8000);

    check_bool("isnan(quiet_NaN)", mth::isnan(qnan));
    check_bool("isnan(signaling_NaN)", mth::isnan(snan));
    check_bool("!isnan(inf)", !mth::isnan(pinf));
    check_bool("isinf(+inf)", mth::isinf(pinf));
    check_bool("isinf(-inf)", mth::isinf(ninf));
    check_bool("!isinf(max)", !mth::isinf(hb(0x7BFF)));
    check_bool("isfinite(denorm_min)", mth::isfinite(hb(0x0001)));
    check_bool("!isfinite(NaN)", !mth::isfinite(qnan));

    check_bool("signbit(-0)", mth::signbit(nzero));
    check_bool("!signbit(+0)", !mth::signbit(pzero));
    check_bool("signbit(-inf)", mth::signbit(ninf));

    check_half("copysign(3.0, -1.0)", mth::copysign(hd(3.0), hd(-1.0)), hb(0xC200));
    check_half("copysign(-3.0, +1.0)", mth::copysign(hd(-3.0), hd(1.0)), hb(0x4200));
    check_half("copysign(-0, +1.0)", mth::copysign(nzero, hd(1.0)), hb(0x0000));

    check_half("fabs(-3.5)", mth::fabs(hd(-3.5)), hb(0x4300));
    check_half("fabs(-inf)", mth::fabs(ninf), hb(0x7C00));
    check_half("fabs(-0)", mth::fabs(nzero), hb(0x0000));
    check_half("abs(-0)", mth::abs(nzero), hb(0x0000));

    check_half("min(NaN, 1)", mth::min(qnan, hd(1.0)), hb(0x7E00));
    check_half("max(NaN, 1)", mth::max(qnan, hd(1.0)), hb(0x7E00));

    check_bool("NaN == NaN -> false", !(qnan == qnan));
    check_bool("NaN != NaN -> true", qnan != qnan);
    check_bool("!(NaN < 1.0)", !(qnan < hd(1.0)));
    check_bool("!(NaN > 1.0)", !(qnan > hd(1.0)));
    check_bool("-0 == +0 -> true", nzero == pzero);
    check_bool("min(-0, +0) == 0", mth::min(nzero, pzero) == pzero);
    check_bool("max(-0, +0) == 0", mth::max(nzero, pzero) == pzero);

    check_half("1.0 / 0.0", hd(1.0) / pzero, hb(0x7C00));
    check_half("-1.0 / 0.0", hd(-1.0) / pzero, hb(0xFC00));
    check_bool("isnan(0.0 / 0.0)", mth::isnan(pzero / pzero));
    check_half("inf + inf", pinf + pinf, hb(0x7C00));
    check_bool("isnan(inf + (-inf))", mth::isnan(pinf + ninf));

    check_bool("isnan(sqrt(-1))", mth::isnan(mth::sqrt(hd(-1.0))));
    check_bool("isnan(ln(-1))", mth::isnan(mth::ln(hd(-1.0))));
    check_bool("isinf(ln(0))", mth::isinf(mth::ln(hd(0.0))));
    check_bool("isinf(pow(0, -1))", mth::isinf(mth::pow(hd(0.0), hd(-1.0))));
    check_bool("isnan(rem(1, 0))", mth::isnan(mth::rem(hd(1.0), hd(0.0))));
    check_bool("isnan(mod(1, 0))", mth::isnan(mth::mod(hd(1.0), hd(0.0))));
    check_bool("isnan(rem(inf, 2))", mth::isnan(mth::rem(pinf, hd(2.0))));
}

// MARK: 8. numeric_limits / constant / hash
void test_limits_and_hash()
{
    section("8. numeric_limits / constant / std::hash");

    using std::numeric_limits;

    check_half("numeric_limits<half>::min()", numeric_limits<half>::min(), hb(0x0400));
    check_half("numeric_limits<half>::denorm_min()", numeric_limits<half>::denorm_min(), hb(0x0001));
    check_half("numeric_limits<half>::max()", numeric_limits<half>::max(), hb(0x7BFF));
    check_half("numeric_limits<half>::lowest()", numeric_limits<half>::lowest(), hb(0xFBFF));
    check_half("numeric_limits<half>::epsilon()", numeric_limits<half>::epsilon(), hb(0x1400));
    check_half("numeric_limits<half>::round_error()", numeric_limits<half>::round_error(), hb(0x3800));
    check_half("numeric_limits<half>::infinity()", numeric_limits<half>::infinity(), hb(0x7C00));
    check_half("numeric_limits<half>::quiet_NaN()", numeric_limits<half>::quiet_NaN(), hb(0x7E00));
    check_half("numeric_limits<half>::signaling_NaN()", numeric_limits<half>::signaling_NaN(), hb(0x7C01));

    check_bool("digits == 11", numeric_limits<half>::digits == 11);
    check_bool("digits10 == 3", numeric_limits<half>::digits10 == 3);
    check_bool("max_digits10 == 5", numeric_limits<half>::max_digits10 == 5);
    check_bool("min_exponent == -13", numeric_limits<half>::min_exponent == -13);
    check_bool("max_exponent == 16", numeric_limits<half>::max_exponent == 16);
    check_bool("is_iec559", numeric_limits<half>::is_iec559);
    check_bool("has_denorm == denorm_present", numeric_limits<half>::has_denorm == std::denorm_present);

    check_half("constant_epsilon<half>", mth::constant_epsilon<half>, hb(0x1400));
    check_half("constant_max<half>", mth::constant_max<half>, hb(0x7BFF));
    check_half("constant_min<half>", mth::constant_min<half>, hb(0xFBFF));
    check_half("constant_infinity<half>", mth::constant_infinity<half>, hb(0x7C00));
    check_bool("isnan(constant_nan<half>)", mth::isnan(mth::constant_nan<half>));

    // 数学常量现在对 half 也能实例化（先落到 double，再就近偶数舍入到 half）
    check_half("constant_pi<half>", mth::constant_pi<half>, hb(0x4248));
    check_half("constant_tau<half>", mth::constant_tau<half>, hb(0x4648));
    check_half("constant_e<half>", mth::constant_e<half>, hb(0x4170));
    check_half("constant_phi<half>", mth::constant_phi<half>, hb(0x3E79));
    check_half("constant_sqrt2<half>", mth::constant_sqrt2<half>, hb(0x3DA8));
    check_half("constant_ln2<half>", mth::constant_ln2<half>, hb(0x398C));
    check_half("constant_ln10<half>", mth::constant_ln10<half>, hb(0x409B));

    check_bool("hash(+0) == hash(-0)", std::hash<half> {}(hb(0x0000)) == std::hash<half> {}(hb(0x8000)));
    check_bool("hash(1.0) == hash<uint16_t>(0x3C00)", std::hash<half> {}(hd(1.0)) == std::hash<uint16_t> {}(0x3C00));
    check_bool("hash(1.0) != hash(2.0)", std::hash<half> {}(hd(1.0)) != std::hash<half> {}(hd(2.0)));
}
}

// MARK: main
int main()
{
    useUTF8();

    printf(
        "%s%s mth_01_half: half 与求值函数的适配检验 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(half) = %zu, digits = %d, max_digits10 = %d\n",
        sizeof(half), std::numeric_limits<half>::digits, std::numeric_limits<half>::max_digits10
    );

    test_roundtrip();
    test_rounding();
    test_half_results();
    test_float_results();
    test_promotion();
    test_operators();
    test_special_values();
    test_limits_and_hash();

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
