// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// mth_05_colour —— 检验 kawaii::mth::colour_t / color_t 的颜色运算
//
//   1. 构造 / 访问 / swizzle / 跨精度转换 / 与 vec 互转 / traits
//   2. 逐元素工具：abs / invert / min / max / clamp / lerp / saturate / approx_equal / any_nan / all_finite
//   3. 颜色模型往返：from_hsv ↔ to_hsv / from_hsl ↔ to_hsl / from_cmyk ↔ to_cmyk / from_rgb8 ↔ to_rgb8
//   4. 打包：to_rgba32 / from_rgba32 / to_rgb24 / from_rgb24 / to_rgba8 / from_rgba8
//   5. 亮度与灰度：luminance / relative_luminance / grayscale / contrast_ratio
//   6. alpha：premultiply / unpremultiply / composite
//   7. 混合模式：blend / composite(src, dst, mode)
//   8. gamma：to_linear / to_srgb / to_linear_approx / to_srgb_approx
//   9. 调整：brighten / darken / adjust_saturation / adjust_contrast / adjust_exposure
//   10. 色空间与色差：to_xyz / from_xyz / to_lab / from_lab / difference / difference_cie76
//   11. color_t 的静态颜色构造：CSS 命名色（red / lime / green / orange / purple / gray 等 148 个）

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/mth/kawaii_mth_colour.hxx"
#include "kawaii/mth/kawaii_mth_half.hxx"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <type_traits>

namespace mth  = kawaii::mth;
namespace ansi = kawaii::ansi;

using mth::half;

template <typename T> using vec3 = mth::vec3<T>;
template <typename T> using vec4 = mth::vec4<T>;
template <typename T> using colour = mth::colour<T>;
template <typename T> using color = mth::color<T>;

// MARK: 编译期不变量
static_assert(sizeof(colour<float>) == sizeof(float) * 4);
static_assert(sizeof(color<float>) == sizeof(float) * 3);
static_assert(std::is_trivially_copyable_v<colour<float> >);
static_assert(std::is_trivially_copyable_v<color<float> >);
static_assert(std::is_same_v<decltype(mth::from_hsv(0.0f, 0.0f, 0.0f)), color<float> >);
static_assert(std::is_same_v<decltype(mth::to_hsv(color<float> {})), mth::hsv<float> >);
static_assert(std::is_same_v<decltype(mth::to_lab(color<float> {})), mth::lab<float> >);
static_assert(std::is_same_v<decltype(mth::to_rgba32(colour<float> {})), uint32_t>);
static_assert(std::is_same_v<decltype(mth::to_rgb24(color<float> {})), uint32_t>);
static_assert(std::is_same_v<decltype(mth::from_rgba32<float>(0u)), colour<float> >);
static_assert(std::is_same_v<decltype(mth::from_rgb24<float>(0u)), color<float> >);
static_assert(std::is_same_v<decltype(mth::color<float>::red()), color<float> >);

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
    printf("  %s%s%s %-44s ", ok ? kGreen : kRed, ok ? "ok" : "FAIL", kReset, label);
}

void section(const char* title)
{
    printf("\n%s%s== %s ==%s\n", ansi::bold.data(), ansi::fg_cyan.data(), title, kReset);
}

template <typename C>
void print_colour(const C& c)
{
    printf("[r %g g %g b %g a %g]", double{ c.r() }, double{ c.g() }, double{ c.b() }, double{ c.a() });
}

template <typename C>
void print_color(const C& c)
{
    printf("[r %g g %g b %g]", double{ c.r() }, double{ c.g() }, double{ c.b() });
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

template <typename C>
void check_colour(const char* label, const C& got, const C& want)
{
    record(got == want, label);
    printf("got ");
    print_colour(got);
    printf(" want ");
    print_colour(want);
    printf("\n");
}

template <typename C>
void check_colour_near(const char* label, const C& got, const C& want, double eps)
{
    bool ok = true;
    for (size_t i = 0; i < 4; ++i)
        ok = ok && near_scalar(double{ got[i] }, double{ want[i] }, eps);

    record(ok, label);
    printf("got ");
    print_colour(got);
    printf(" want ");
    print_colour(want);
    printf(" (eps %g)\n", eps);
}

template <typename C>
void check_color(const char* label, const C& got, const C& want)
{
    record(got == want, label);
    printf("got ");
    print_color(got);
    printf(" want ");
    print_color(want);
    printf("\n");
}

template <typename C>
void check_color_near(const char* label, const C& got, const C& want, double eps)
{
    bool ok = true;
    for (size_t i = 0; i < 3; ++i)
        ok = ok && near_scalar(double{ got[i] }, double{ want[i] }, eps);

    record(ok, label);
    printf("got ");
    print_color(got);
    printf(" want ");
    print_color(want);
    printf(" (eps %g)\n", eps);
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

// MARK: 1. 构造 / 访问 / swizzle / 跨精度转换 / 与 vec 互转 / traits
void test_basics()
{
    section("1. 构造 / 访问 / swizzle / 跨精度转换 / 与 vec 互转 / traits");

    const colour<float> c { 0.25f, 0.5f, 0.75f, 0.5f };
    check_double("c.r()", double{ c.r() }, 0.25, 0.0);
    check_double("c.g()", double{ c.g() }, 0.5, 0.0);
    check_double("c.b()", double{ c.b() }, 0.75, 0.0);
    check_double("c.a()", double{ c.a() }, 0.5, 0.0);
    check_double("c[2]", double{ c[2] }, 0.75, 0.0);
    check_vec_near("c.rgb()", vec3<float> { c.rgb() }, vec3<float> { 0.25f, 0.5f, 0.75f }, 0.0);
    check_vec_near("c.swizzle<2, 1, 0>()", vec3<float> { c.swizzle<2, 1, 0>() }, vec3<float> { 0.75f, 0.5f, 0.25f }, 0.0);
    check_vec_near("c.rgba()", vec4<float> { c.rgba() }, vec4<float> { 0.25f, 0.5f, 0.75f, 0.5f }, 0.0);

    const colour<float> def;
    check_colour("默认构造 == (0, 0, 0, 1)", def, colour<float> { 0.0f, 0.0f, 0.0f, 1.0f });
    check_colour("colour(vec3) 的 α 补 1", colour<float> { vec3<float> { 0.125f, 0.25f, 0.5f } }, colour<float> { 0.125f, 0.25f, 0.5f, 1.0f });
    check_colour("colour(vec4)", colour<float> { vec4<float> { 0.125f, 0.25f, 0.5f, 0.25f } }, colour<float> { 0.125f, 0.25f, 0.5f, 0.25f });
    check_vec_near("static_cast<vec4<float>>(c)", static_cast<vec4<float>>(c), vec4<float> { 0.25f, 0.5f, 0.75f, 0.5f }, 0.0);

    colour<float> w;
    w.rgb() = vec3<float> { 1.0f, 0.5f, 0.0f };
    check_colour("rgb() 赋值只改前三个分量", w, colour<float> { 1.0f, 0.5f, 0.0f, 1.0f });

    check_colour("half -> float 跨精度", colour<float> { colour<half> { half { 0.5f }, half { 0.25f }, half { 0.75f }, half { 1.0f } } }, colour<float> { 0.5f, 0.25f, 0.75f, 1.0f });
    check_colour("double -> float 跨精度", colour<float> { colour<double> { 0.25, 0.5, 0.75, 1.0 } }, colour<float> { 0.25f, 0.5f, 0.75f, 1.0f });

    const color<float> p { 0.125f, 0.25f, 0.5f };
    check_double("color.r()", double{ p.r() }, 0.125, 0.0);
    check_double("color.b()", double{ p.b() }, 0.5, 0.0);
    check_vec_near("color.rgb()", vec3<float> { p.rgb() }, vec3<float> { 0.125f, 0.25f, 0.5f }, 0.0);
    check_vec_near("static_cast<vec3<float>>(color)", static_cast<vec3<float>>(p), vec3<float> { 0.125f, 0.25f, 0.5f }, 0.0);

    const color<float> pdef;
    check_color("color 默认构造 == (0, 0, 0)", pdef, color<float> { 0.0f, 0.0f, 0.0f });
    check_color("color(vec3)", color<float> { vec3<float> { 0.125f, 0.25f, 0.5f } }, color<float> { 0.125f, 0.25f, 0.5f });
    check_color("color(vec4) 丢掉第 4 个分量", color<float> { vec4<float> { 0.125f, 0.25f, 0.5f, 0.75f } }, color<float> { 0.125f, 0.25f, 0.5f });
    check_color("color 的 double -> float 跨精度", color<float> { color<double> { 0.25, 0.5, 0.75 } }, color<float> { 0.25f, 0.5f, 0.75f });

    check_double("sizeof(colour<float>)", static_cast<double>(sizeof(colour<float>)), 16.0, 0.0);
    check_double("sizeof(color<float>)", static_cast<double>(sizeof(color<float>)), 12.0, 0.0);
    check_double("sizeof(colour<half>) == 4 * sizeof(half)", static_cast<double>(sizeof(colour<half>)), static_cast<double>(sizeof(half)) * 4.0, 0.0);
    check_bool("colour<float> 是 trivially copyable", std::is_trivially_copyable_v<colour<float> >);
    check_bool("color<float> 是 trivially copyable", std::is_trivially_copyable_v<color<float> >);
}

// MARK: 2. 逐元素工具
void test_elementwise()
{
    section("2. 逐元素工具：abs / invert / min / max / clamp / lerp / saturate / approx_equal / any_nan / all_finite");

    const colour<float> mix { 0.25f, -0.5f, 1.5f, 0.25f };
    check_colour("abs", mth::abs(mix), colour<float> { 0.25f, 0.5f, 1.5f, 0.25f });
    check_colour("invert（α 不变）", mth::invert(mix), colour<float> { 0.75f, 1.5f, -0.5f, 0.25f });
    check_colour("invert(c, 0.5) 的 RGB 恒为 0.5", mth::invert(mix, 0.5f), colour<float> { 0.5f, 0.5f, 0.5f, 0.25f });

    const colour<float> a { 0.25f, 0.75f, 0.5f, 1.0f };
    const colour<float> b { 0.5f, 0.25f, 0.875f, 0.5f };
    check_colour("min(a, b)", mth::min(a, b), colour<float> { 0.25f, 0.25f, 0.5f, 0.5f });
    check_colour("max(a, b)", mth::max(a, b), colour<float> { 0.5f, 0.75f, 0.875f, 1.0f });
    check_colour("min(a, 0.5)", mth::min(a, 0.5f), colour<float> { 0.25f, 0.5f, 0.5f, 0.5f });
    check_colour("max(a, 0.5)", mth::max(a, 0.5f), colour<float> { 0.5f, 0.75f, 0.5f, 1.0f });
    check_colour("clamp(mix, 0, 1)", mth::clamp(mix, 0.0f, 1.0f), colour<float> { 0.25f, 0.0f, 1.0f, 0.25f });

    const colour<float> la { 0.0f, 0.5f, 1.0f, 1.0f };
    const colour<float> lb { 1.0f, 1.0f, 0.0f, 0.0f };
    check_colour("lerp(la, lb, 0.25)", mth::lerp(la, lb, 0.25f), colour<float> { 0.25f, 0.625f, 0.75f, 0.75f });
    check_colour("saturate(mix)", mth::saturate(mix), colour<float> { 0.25f, 0.0f, 1.0f, 0.25f });

    check_bool("approx_equal(a, a)", mth::approx_equal(a, a));
    check_bool("approx_equal(a, a, 0)", mth::approx_equal(a, a, 0.0f));
    check_bool("!approx_equal(a, b)", !mth::approx_equal(a, b));
    check_bool("approx_equal(a, b, 0.5)", mth::approx_equal(a, b, 0.5f));
    check_bool("!approx_equal(a, b, 0.25)", !mth::approx_equal(a, b, 0.25f));

    const float nan_v = std::numeric_limits<float>::quiet_NaN();
    const float inf_v = std::numeric_limits<float>::infinity();
    check_bool("any_nan((0, NaN, 0, 1))", mth::any_nan(colour<float> { 0.0f, nan_v, 0.0f, 1.0f }));
    check_bool("!any_nan(a)", !mth::any_nan(a));
    check_bool("all_finite(a)", mth::all_finite(a));
    check_bool("!all_finite((inf, 0, 0, 1))", !mth::all_finite(colour<float> { inf_v, 0.0f, 0.0f, 1.0f }));

    const color<float> ca { 0.25f, 0.75f, 0.5f };
    const color<float> cb { 0.5f, 0.25f, 0.875f };
    check_color("color: abs", mth::abs(color<float> { -0.25f, 0.75f, -0.5f }), color<float> { 0.25f, 0.75f, 0.5f });
    check_color("color: invert", mth::invert(ca), color<float> { 0.75f, 0.25f, 0.5f });
    check_color("color: min", mth::min(ca, cb), color<float> { 0.25f, 0.25f, 0.5f });
    check_color("color: max", mth::max(ca, cb), color<float> { 0.5f, 0.75f, 0.875f });
    check_color("color: clamp", mth::clamp(color<float> { -1.0f, 0.5f, 2.0f }, 0.0f, 1.0f), color<float> { 0.0f, 0.5f, 1.0f });
    check_color("color: lerp", mth::lerp(color<float> { 0.0f, 0.0f, 0.0f }, color<float> { 1.0f, 0.5f, 0.0f }, 0.5f), color<float> { 0.5f, 0.25f, 0.0f });
    check_color("color: saturate", mth::saturate(color<float> { -1.0f, 0.5f, 2.0f }), color<float> { 0.0f, 0.5f, 1.0f });
    check_bool("color: approx_equal", mth::approx_equal(ca, ca, 0.0f));
    check_bool("color: any_nan", mth::any_nan(color<float> { 0.0f, nan_v, 0.0f }));
    check_bool("color: all_finite", mth::all_finite(color<float> { 0.0f, 0.0f, 0.0f }));
}

// MARK: 3. 颜色模型往返
void test_models()
{
    section("3. 颜色模型往返：hsv / hsl / cmyk / rgb8");

    check_color("from_hsv(0, 1, 1) == 红", mth::from_hsv(0.0f, 1.0f, 1.0f), color<float> { 1.0f, 0.0f, 0.0f });
    check_color("from_hsv(60, 1, 1) == 黄", mth::from_hsv(60.0f, 1.0f, 1.0f), color<float> { 1.0f, 1.0f, 0.0f });
    check_color("from_hsv(120, 1, 1) == 纯绿", mth::from_hsv(120.0f, 1.0f, 1.0f), color<float> { 0.0f, 1.0f, 0.0f });
    check_color("from_hsv(240, 1, 1) == 蓝", mth::from_hsv(240.0f, 1.0f, 1.0f), color<float> { 0.0f, 0.0f, 1.0f });
    check_color("from_hsv(0, 0, 0.5) == 灰", mth::from_hsv(0.0f, 0.0f, 0.5f), color<float> { 0.5f, 0.5f, 0.5f });

    const mth::hsv<float> hsv = mth::to_hsv(color<float> { 0.5f, 0.25f, 0.75f });
    check_double("to_hsv((0.5, 0.25, 0.75)).h == 270", double{ hsv.h }, 270.0, 1e-5);
    check_double("to_hsv((0.5, 0.25, 0.75)).s == 2/3", double{ hsv.s }, 2.0 / 3.0, 1e-6);
    check_double("to_hsv((0.5, 0.25, 0.75)).v == 0.75", double{ hsv.v }, 0.75, 1e-6);

    const mth::hsv<float> rt_hsv = mth::to_hsv(mth::from_hsv(210.0f, 0.4f, 0.8f));
    check_double("from_hsv -> to_hsv 的 h", double{ rt_hsv.h }, 210.0, 1e-4);
    check_double("from_hsv -> to_hsv 的 s", double{ rt_hsv.s }, 0.4, 1e-5);
    check_double("from_hsv -> to_hsv 的 v", double{ rt_hsv.v }, 0.8, 1e-5);

    check_color("from_hsl(120, 1, 0.5) == 纯绿", mth::from_hsl(120.0f, 1.0f, 0.5f), color<float> { 0.0f, 1.0f, 0.0f });
    check_color("from_hsl(0, 0, 0.5) == 灰", mth::from_hsl(0.0f, 0.0f, 0.5f), color<float> { 0.5f, 0.5f, 0.5f });

    const mth::hsl<float> hsl = mth::to_hsl(color<float> { 0.5f, 0.25f, 0.75f });
    check_double("to_hsl((0.5, 0.25, 0.75)).h == 270", double{ hsl.h }, 270.0, 1e-5);
    check_double("to_hsl((0.5, 0.25, 0.75)).s == 0.5", double{ hsl.s }, 0.5, 1e-6);
    check_double("to_hsl((0.5, 0.25, 0.75)).l == 0.5", double{ hsl.l }, 0.5, 1e-6);

    const mth::hsl<float> rt_hsl = mth::to_hsl(mth::from_hsl(210.0f, 0.4f, 0.6f));
    check_double("from_hsl -> to_hsl 的 h", double{ rt_hsl.h }, 210.0, 1e-4);
    check_double("from_hsl -> to_hsl 的 s", double{ rt_hsl.s }, 0.4, 1e-5);
    check_double("from_hsl -> to_hsl 的 l", double{ rt_hsl.l }, 0.6, 1e-6);

    check_color("from_cmyk(0, 1, 1, 0) == 红", mth::from_cmyk(0.0f, 1.0f, 1.0f, 0.0f), color<float> { 1.0f, 0.0f, 0.0f });
    check_color("from_cmyk(0.25, 0.5, 0.75, 0.5)", mth::from_cmyk(0.25f, 0.5f, 0.75f, 0.5f), color<float> { 0.375f, 0.25f, 0.125f });

    const mth::cmyk<float> cmyk = mth::to_cmyk(color<float> { 0.5f, 0.25f, 0.75f });
    check_double("to_cmyk().c == 1/3", double{ cmyk.c }, 1.0 / 3.0, 1e-6);
    check_double("to_cmyk().m == 2/3", double{ cmyk.m }, 2.0 / 3.0, 1e-6);
    check_double("to_cmyk().y == 0", double{ cmyk.y }, 0.0, 1e-6);
    check_double("to_cmyk().k == 0.25", double{ cmyk.k }, 0.25, 1e-6);

    check_color_near("from_cmyk(to_cmyk(c)) == c", mth::from_cmyk(cmyk.c, cmyk.m, cmyk.y, cmyk.k), color<float> { 0.5f, 0.25f, 0.75f }, 1e-6);

    check_color_near("from_rgb8(255, 128, 0)", mth::from_rgb8<float>(255, 128, 0), color<float> { 1.0f, 128.0f / 255.0f, 0.0f }, 1e-6);

    const mth::rgb8 r8 = mth::to_rgb8(color<float> { 0.2f, 0.6f, 0.8f });
    check_double("to_rgb8((0.2, 0.6, 0.8)).r == 51", static_cast<double>(r8.r), 51.0, 0.0);
    check_double("to_rgb8((0.2, 0.6, 0.8)).g == 153", static_cast<double>(r8.g), 153.0, 0.0);
    check_double("to_rgb8((0.2, 0.6, 0.8)).b == 204", static_cast<double>(r8.b), 204.0, 0.0);

    check_color_near("from_rgb8(to_rgb8(c)) == c", mth::from_rgb8<float>(51, 153, 204), color<float> { 0.2f, 0.6f, 0.8f }, 1e-6);
}

// MARK: 4. 打包
void test_pack()
{
    section("4. 打包：to_rgba32 / from_rgba32 / to_rgb24 / from_rgb24 / to_rgba8 / from_rgba8");

    const colour<float> c { 0.2f, 0.6f, 0.8f, 0.5f };
    check_double("to_rgba32((0.2, 0.6, 0.8, 0.5)) == 0x3399CC80", static_cast<double>(mth::to_rgba32(c)), 0x3399CC80u, 0.0);
    check_colour_near("from_rgba32(0x3399CC80)", mth::from_rgba32<float>(0x3399CC80u), colour<float> { 0.2f, 0.6f, 0.8f, 128.0f / 255.0f }, 1e-6);
    check_double("to_rgba32(不透明红) == 0xFF0000FF", static_cast<double>(mth::to_rgba32(colour<float> { 1.0f, 0.0f, 0.0f, 1.0f })), 0xFF0000FFu, 0.0);
    check_colour("from_rgba32(0xFF0000FF) == 红", mth::from_rgba32<float>(0xFF0000FFu), colour<float> { 1.0f, 0.0f, 0.0f, 1.0f });

    check_double("to_rgb24((0.2, 0.6, 0.8)) == 0x3399CC", static_cast<double>(mth::to_rgb24(color<float> { 0.2f, 0.6f, 0.8f })), 0x3399CCu, 0.0);
    check_double("to_rgb24(黑) == 0", static_cast<double>(mth::to_rgb24(color<float> { 0.0f, 0.0f, 0.0f })), 0.0, 0.0);
    check_color_near("from_rgb24(0x3399CC)", mth::from_rgb24<float>(0x3399CCu), color<float> { 0.2f, 0.6f, 0.8f }, 1e-6);
    check_color("from_rgb24(0xFFFFFF) == 白", mth::from_rgb24<float>(0xFFFFFFu), color<float> { 1.0f, 1.0f, 1.0f });

    const mth::rgba8 r8 = mth::to_rgba8(c);
    check_double("to_rgba8((0.2, 0.6, 0.8, 0.5)).r", static_cast<double>(r8.r), 51.0, 0.0);
    check_double("to_rgba8((0.2, 0.6, 0.8, 0.5)).g", static_cast<double>(r8.g), 153.0, 0.0);
    check_double("to_rgba8((0.2, 0.6, 0.8, 0.5)).b", static_cast<double>(r8.b), 204.0, 0.0);
    check_double("to_rgba8((0.2, 0.6, 0.8, 0.5)).a", static_cast<double>(r8.a), 128.0, 0.0);
    check_colour_near("from_rgba8", mth::from_rgba8<float>(mth::rgba8 { 51, 153, 204, 128 }), colour<float> { 0.2f, 0.6f, 0.8f, 128.0f / 255.0f }, 1e-6);
    check_colour_near("from_rgba32(to_rgba32(c)) == c", mth::from_rgba32<float>(mth::to_rgba32(c)), c, 1.0 / 255.0);
}

// MARK: 5. 亮度与灰度
void test_luminance()
{
    section("5. 亮度与灰度：luminance / relative_luminance / grayscale / contrast_ratio");

    check_double("luminance(红) == 0.2126", double{ mth::luminance(color<float> { 1.0f, 0.0f, 0.0f }) }, 0.2126, 1e-6);
    check_double("luminance(绿) == 0.7152", double{ mth::luminance(color<float> { 0.0f, 1.0f, 0.0f }) }, 0.7152, 1e-6);
    check_double("luminance(蓝) == 0.0722", double{ mth::luminance(color<float> { 0.0f, 0.0f, 1.0f }) }, 0.0722, 1e-6);
    check_double("luminance(白) == 1", double{ mth::luminance(color<float> { 1.0f, 1.0f, 1.0f }) }, 1.0, 1e-6);
    check_double("luminance(灰 0.5) == 0.5", double{ mth::luminance(color<float> { 0.5f, 0.5f, 0.5f }) }, 0.5, 1e-6);

    check_double("relative_luminance(黑) == 0", double{ mth::relative_luminance(color<float> { 0.0f, 0.0f, 0.0f }) }, 0.0, 0.0);
    check_double("relative_luminance(白) == 1", double{ mth::relative_luminance(color<float> { 1.0f, 1.0f, 1.0f }) }, 1.0, 1e-6);
    check_double("relative_luminance(灰 0.5) == 0.2140411", double{ mth::relative_luminance(color<float> { 0.5f, 0.5f, 0.5f }) }, 0.21404114, 1e-5);

    check_double("contrast_ratio(黑, 白) == 21", double{ mth::contrast_ratio(color<float> { 0.0f, 0.0f, 0.0f }, color<float> { 1.0f, 1.0f, 1.0f }) }, 21.0, 1e-5);
    check_double("contrast_ratio(白, 黑) == 21", double{ mth::contrast_ratio(color<float> { 1.0f, 1.0f, 1.0f }, color<float> { 0.0f, 0.0f, 0.0f }) }, 21.0, 1e-5);
    check_double("contrast_ratio(白, 白) == 1", double{ mth::contrast_ratio(color<float> { 1.0f, 1.0f, 1.0f }, color<float> { 1.0f, 1.0f, 1.0f }) }, 1.0, 0.0);
    check_double("contrast_ratio(灰 0.5, 黑) == 5.2808", double{ mth::contrast_ratio(color<float> { 0.5f, 0.5f, 0.5f }, color<float> { 0.0f, 0.0f, 0.0f }) }, 5.2808, 1e-4);

    check_color("grayscale(红) == (0.2126, 0.2126, 0.2126)", mth::grayscale(color<float> { 1.0f, 0.0f, 0.0f }), color<float> { 0.2126f, 0.2126f, 0.2126f });
    check_colour("grayscale 保留 α", mth::grayscale(colour<float> { 1.0f, 0.0f, 0.0f, 0.25f }), colour<float> { 0.2126f, 0.2126f, 0.2126f, 0.25f });
}

// MARK: 6. alpha
void test_alpha()
{
    section("6. alpha：premultiply / unpremultiply / composite");

    const colour<float> c { 1.0f, 0.5f, 0.25f, 0.5f };
    check_colour("premultiply((1, 0.5, 0.25, 0.5))", mth::premultiply(c), colour<float> { 0.5f, 0.25f, 0.125f, 0.5f });
    check_colour("unpremultiply(premultiply(c)) == c", mth::unpremultiply(mth::premultiply(c)), c);
    check_colour("unpremultiply((0.5, 0.25, 0.125, 0.5))", mth::unpremultiply(colour<float> { 0.5f, 0.25f, 0.125f, 0.5f }), colour<float> { 1.0f, 0.5f, 0.25f, 0.5f });
    check_colour("unpremultiply(α = 0) == 全 0", mth::unpremultiply(colour<float> { 1.0f, 1.0f, 1.0f, 0.0f }), colour<float> { 0.0f, 0.0f, 0.0f, 0.0f });

    check_colour_near("composite((1, 0, 0, 0.5) over (0, 0, 1, 1))", mth::composite(colour<float> { 1.0f, 0.0f, 0.0f, 0.5f }, colour<float> { 0.0f, 0.0f, 1.0f, 1.0f }), colour<float> { 0.5f, 0.0f, 0.5f, 1.0f }, 1e-6);
    check_colour_near("composite((1, 0, 0, 0.5) over (0, 0, 1, 0.5))", mth::composite(colour<float> { 1.0f, 0.0f, 0.0f, 0.5f }, colour<float> { 0.0f, 0.0f, 1.0f, 0.5f }), colour<float> { 2.0f / 3.0f, 0.0f, 1.0f / 3.0f, 0.75f }, 1e-6);
    check_colour_near("composite(全透明 src) 不改变 dst", mth::composite(colour<float> { 1.0f, 1.0f, 1.0f, 0.0f }, colour<float> { 0.0f, 0.0f, 1.0f, 1.0f }), colour<float> { 0.0f, 0.0f, 1.0f, 1.0f }, 1e-6);
    check_colour_near("composite(src, dst) == composite(src, dst, normal)", mth::composite(c, c), mth::composite(c, c, mth::blend_mode_normal), 0.0);
}

// MARK: 7. 混合模式
void test_blend()
{
    section("7. 混合模式：blend / composite(src, dst, mode)");

    const colour<float> s { 0.8f, 0.4f, 0.2f, 1.0f };
    const colour<float> d { 0.2f, 0.4f, 0.8f, 1.0f };

    check_colour_near("blend normal", mth::blend(s, d, mth::blend_mode_normal), colour<float> { 0.8f, 0.4f, 0.2f, 1.0f }, 1e-6);
    check_colour_near("blend multiply", mth::blend(s, d, mth::blend_mode_multiply), colour<float> { 0.16f, 0.16f, 0.16f, 1.0f }, 1e-6);
    check_colour_near("blend screen", mth::blend(s, d, mth::blend_mode_screen), colour<float> { 0.84f, 0.64f, 0.84f, 1.0f }, 1e-6);
    check_colour_near("blend difference", mth::blend(s, d, mth::blend_mode_difference), colour<float> { 0.6f, 0.0f, 0.6f, 1.0f }, 1e-6);
    check_colour_near("blend overlay", mth::blend(s, d, mth::blend_mode_overlay), colour<float> { 0.32f, 0.32f, 0.68f, 1.0f }, 1e-6);
    check_colour_near("blend darken", mth::blend(s, d, mth::blend_mode_darken), colour<float> { 0.2f, 0.4f, 0.2f, 1.0f }, 1e-6);
    check_colour_near("blend lighten", mth::blend(s, d, mth::blend_mode_lighten), colour<float> { 0.8f, 0.4f, 0.8f, 1.0f }, 1e-6);
    check_colour_near("blend add", mth::blend(s, d, mth::blend_mode_add), colour<float> { 1.0f, 0.8f, 1.0f, 1.0f }, 1e-6);

    const colour<float> half_s { 0.8f, 0.4f, 0.2f, 0.5f };
    const colour<float> half_d { 0.2f, 0.4f, 0.8f, 0.5f };
    const colour<float> blended = mth::blend(half_s, half_d, mth::blend_mode_normal);
    check_double("blend 的 α == sa + da * (1 - sa)", double{ blended.a() }, 0.75, 1e-6);
    check_colour_near("blend 不做预乘（RGB 仍是 src）", blended, colour<float> { 0.8f, 0.4f, 0.2f, 0.75f }, 1e-6);

    check_colour_near("composite multiply（半透明）", mth::composite(half_s, half_d, mth::blend_mode_multiply), colour<float> { 0.3866667f, 0.32f, 0.3866667f, 0.75f }, 1e-6);
    check_colour_near("composite screen（半透明）", mth::composite(half_s, half_d, mth::blend_mode_screen), colour<float> { 0.6133334f, 0.48f, 0.6133334f, 0.75f }, 1e-6);
}

// MARK: 8. gamma
void test_gamma()
{
    section("8. gamma：to_linear / to_srgb / to_linear_approx / to_srgb_approx");

    check_color_near("to_linear(0.5) ≈ 0.2140411", mth::to_linear(color<float> { 0.5f, 0.5f, 0.5f }), color<float> { 0.21404114f, 0.21404114f, 0.21404114f }, 1e-5);
    check_color("to_linear(黑) == 0", mth::to_linear(color<float> { 0.0f, 0.0f, 0.0f }), color<float> { 0.0f, 0.0f, 0.0f });
    check_color("to_linear(白) == 1", mth::to_linear(color<float> { 1.0f, 1.0f, 1.0f }), color<float> { 1.0f, 1.0f, 1.0f });
    check_double("to_linear(0.02) == 0.02 / 12.92", double{ mth::to_linear(color<float> { 0.02f, 0.0f, 0.0f }).r() }, 0.02 / 12.92, 1e-6);

    const color<float> c { 0.2f, 0.6f, 0.8f };
    check_color_near("to_srgb(to_linear(c)) == c", mth::to_srgb(mth::to_linear(c)), c, 1e-5);
    check_color_near("to_srgb_approx(to_linear_approx(c)) == c", mth::to_srgb_approx(mth::to_linear_approx(c)), c, 1e-5);

    check_color_near("to_linear_approx(0.5) == 0.5^2.2", mth::to_linear_approx(color<float> { 0.5f, 0.5f, 0.5f }), color<float> { 0.21763764f, 0.21763764f, 0.21763764f }, 1e-5);
    check_color("to_srgb(0) == 0", mth::to_srgb(color<float> { 0.0f, 0.0f, 0.0f }), color<float> { 0.0f, 0.0f, 0.0f });
    check_double("to_linear 不动 colour_t 的 α", double{ mth::to_linear(colour<float> { 0.5f, 0.5f, 0.5f, 0.5f }).a() }, 0.5, 0.0);
}

// MARK: 9. 调整
void test_adjust()
{
    section("9. 调整：brighten / darken / adjust_saturation / adjust_contrast / adjust_exposure");

    const color<float> c { 0.25f, 0.5f, 0.75f };
    check_color_near("brighten(c, 0.125)", mth::brighten(c, 0.125f), color<float> { 0.375f, 0.625f, 0.875f }, 1e-6);
    check_color_near("darken(c, 0.125)", mth::darken(c, 0.125f), color<float> { 0.125f, 0.375f, 0.625f }, 1e-6);

    check_color_near("adjust_saturation(红, 0.5)", mth::adjust_saturation(color<float> { 1.0f, 0.0f, 0.0f }, 0.5f), color<float> { 0.6063f, 0.1063f, 0.1063f }, 1e-5);
    check_color_near("adjust_saturation(灰, 2) 不变", mth::adjust_saturation(color<float> { 0.5f, 0.5f, 0.5f }, 2.0f), color<float> { 0.5f, 0.5f, 0.5f }, 1e-6);

    check_color_near("adjust_contrast(c, 2)", mth::adjust_contrast(c, 2.0f), color<float> { 0.0f, 0.5f, 1.0f }, 1e-6);
    check_color_near("adjust_contrast(c, 0) == 全 0.5", mth::adjust_contrast(c, 0.0f), color<float> { 0.5f, 0.5f, 0.5f }, 1e-6);

    check_color("adjust_exposure(c, 1) 曝光 +1 档", mth::adjust_exposure(c, 1.0f), color<float> { 0.5f, 1.0f, 1.5f });
    check_color("adjust_exposure(c, -1) 曝光 -1 档", mth::adjust_exposure(c, -1.0f), color<float> { 0.125f, 0.25f, 0.375f });
    check_color("adjust_exposure(白, -2) == 0.25", mth::adjust_exposure(color<float> { 1.0f, 1.0f, 1.0f }, -2.0f), color<float> { 0.25f, 0.25f, 0.25f });

    check_double("brighten 不动 colour_t 的 α", double{ mth::brighten(colour<float> { 0.25f, 0.5f, 0.75f, 0.125f }, 0.5f).a() }, 0.125, 0.0);
    check_double("darken 不动 colour_t 的 α", double{ mth::darken(colour<float> { 0.25f, 0.5f, 0.75f, 0.125f }, 0.5f).a() }, 0.125, 0.0);
    check_double("adjust_contrast 不动 colour_t 的 α", double{ mth::adjust_contrast(colour<float> { 0.25f, 0.5f, 0.75f, 0.125f }, 2.0f).a() }, 0.125, 0.0);
    check_double("adjust_exposure 不动 colour_t 的 α", double{ mth::adjust_exposure(colour<float> { 0.25f, 0.5f, 0.75f, 0.125f }, 2.0f).a() }, 0.125, 0.0);
}

// MARK: 10. 色空间与色差
void test_space()
{
    section("10. 色空间与色差：to_xyz / from_xyz / to_lab / from_lab / difference / difference_cie76");

    const mth::xyz<float> white = mth::to_xyz(color<float> { 1.0f, 1.0f, 1.0f });
    check_double("to_xyz(白).x == 0.95047", double{ white.x }, 0.95047, 1e-4);
    check_double("to_xyz(白).y == 1", double{ white.y }, 1.0, 1e-4);
    check_double("to_xyz(白).z == 1.08883", double{ white.z }, 1.08883, 1e-4);
    check_color_near("from_xyz(to_xyz(c)) == c", mth::from_xyz<float>(mth::to_xyz(color<float> { 0.25f, 0.5f, 0.75f })), color<float> { 0.25f, 0.5f, 0.75f }, 1e-4);

    const mth::lab<float> lab_white = mth::to_lab(color<float> { 1.0f, 1.0f, 1.0f });
    check_double("to_lab(白).l ≈ 100", double{ lab_white.l }, 100.0, 1e-3);
    check_double("to_lab(白).a ≈ 0", double{ lab_white.a }, 0.0, 1e-3);
    check_double("to_lab(白).b ≈ 0", double{ lab_white.b }, 0.0, 1e-3);

    const mth::lab<float> lab_black = mth::to_lab(color<float> { 0.0f, 0.0f, 0.0f });
    check_double("to_lab(黑).l == 0", double{ lab_black.l }, 0.0, 0.0);
    check_double("to_lab(黑).a == 0", double{ lab_black.a }, 0.0, 0.0);
    check_double("to_lab(黑).b == 0", double{ lab_black.b }, 0.0, 0.0);

    check_color_near("from_lab(to_lab(c)) == c", mth::from_lab<float>(mth::to_lab(color<float> { 0.25f, 0.5f, 0.75f })), color<float> { 0.25f, 0.5f, 0.75f }, 1e-4);
    check_color_near("from_lab((100, 0, 0)) == 白", mth::from_lab<float>(mth::lab<float> { 100.0f, 0.0f, 0.0f }), color<float> { 1.0f, 1.0f, 1.0f }, 1e-3);
    check_color("from_lab((0, 0, 0)) == 黑", mth::from_lab<float>(mth::lab<float> { 0.0f, 0.0f, 0.0f }), color<float> { 0.0f, 0.0f, 0.0f });

    check_double("difference(红, 蓝) == sqrt(2)", double{ mth::difference(color<float> { 1.0f, 0.0f, 0.0f }, color<float> { 0.0f, 0.0f, 1.0f }) }, std::sqrt(2.0), 1e-6);
    check_double("difference(红, (0.5, 0, 0)) == 0.5", double{ mth::difference(color<float> { 1.0f, 0.0f, 0.0f }, color<float> { 0.5f, 0.0f, 0.0f }) }, 0.5, 0.0);
    check_double("difference(c, c) == 0", double{ mth::difference(color<float> { 0.25f, 0.5f, 0.75f }, color<float> { 0.25f, 0.5f, 0.75f }) }, 0.0, 0.0);

    check_double("difference_cie76(白, 黑) ≈ 100", double{ mth::difference_cie76(color<float> { 1.0f, 1.0f, 1.0f }, color<float> { 0.0f, 0.0f, 0.0f }) }, 100.0, 1e-3);
    check_double("difference_cie76(c, c) == 0", double{ mth::difference_cie76(color<float> { 0.25f, 0.5f, 0.75f }, color<float> { 0.25f, 0.5f, 0.75f }) }, 0.0, 0.0);
    check_bool("difference_cie76 与顺序无关", mth::approx_equal(
        mth::difference_cie76(color<float> { 1.0f, 0.0f, 0.0f }, color<float> { 0.0f, 0.0f, 1.0f }),
        mth::difference_cie76(color<float> { 0.0f, 0.0f, 1.0f }, color<float> { 1.0f, 0.0f, 0.0f }), 1e-4f));
}

// MARK: 11. color_t 的静态颜色构造
void test_palette()
{
    section("11. color_t 的静态颜色构造");

    check_color("color<float>::red()", color<float>::red(), color<float> { 1.0f, 0.0f, 0.0f });
    check_color("color<float>::lime()", color<float>::lime(), color<float> { 0.0f, 1.0f, 0.0f });
    check_color_near("color<float>::green() == #008000", color<float>::green(), color<float> { 0.0f, 128.0f / 255.0f, 0.0f }, 1e-6);
    check_color("color<float>::blue()", color<float>::blue(), color<float> { 0.0f, 0.0f, 1.0f });
    check_color("color<float>::white()", color<float>::white(), color<float> { 1.0f, 1.0f, 1.0f });
    check_color("color<float>::black()", color<float>::black(), color<float> { 0.0f, 0.0f, 0.0f });
    check_color_near("color<float>::orange() == #FFA500", color<float>::orange(), color<float> { 1.0f, 165.0f / 255.0f, 0.0f }, 1e-6);
    check_color_near("color<float>::purple() == #800080", color<float>::purple(), color<float> { 128.0f / 255.0f, 0.0f, 128.0f / 255.0f }, 1e-6);
    check_color_near("color<float>::gray() == #808080", color<float>::gray(), color<float> { 128.0f / 255.0f, 128.0f / 255.0f, 128.0f / 255.0f }, 1e-6);

    check_color("color<float>::aqua() == cyan()", color<float>::aqua(), color<float>::cyan());
    check_color("color<float>::gray() == grey()", color<float>::gray(), color<float>::grey());
    check_color("color<float>::fuchsia() == magenta()", color<float>::fuchsia(), color<float>::magenta());

    check_color_near("color<float>::alice_blue() == #F0F8FF", color<float>::alice_blue(), color<float> { 240.0f / 255.0f, 248.0f / 255.0f, 1.0f }, 1e-6);
    check_color_near("color<float>::cornflower_blue() == #6495ED", color<float>::cornflower_blue(), color<float> { 100.0f / 255.0f, 149.0f / 255.0f, 237.0f / 255.0f }, 1e-6);
    check_color_near("color<float>::rebecca_purple() == #663399", color<float>::rebecca_purple(), color<float> { 102.0f / 255.0f, 51.0f / 255.0f, 153.0f / 255.0f }, 1e-6);
    check_color_near("color<float>::tomato() == #FF6347", color<float>::tomato(), color<float> { 1.0f, 99.0f / 255.0f, 71.0f / 255.0f }, 1e-6);

    check_color("color<double>::red()", color<double>::red(), color<double> { 1.0, 0.0, 0.0 });
    check_color_near("color<double>::green() == #008000", color<double>::green(), color<double> { 0.0, 128.0 / 255.0, 0.0 }, 1e-12);

    check_colour("colour<float>::transparent()", colour<float>::transparent(), colour<float> { 0.0f, 0.0f, 0.0f, 0.0f });

    const color<float> crimson_c = color<float>::crimson();
    check_colour_near("colour<float> { crimson_c 的 r/g/b, 1.0f }", colour<float> { crimson_c.r(), crimson_c.g(), crimson_c.b(), 1.0f }, colour<float> { 220.0f / 255.0f, 20.0f / 255.0f, 60.0f / 255.0f, 1.0f }, 1e-6);

    const color<float> lime_c = color<float>::lime();
    check_colour("colour<float> { vec3 { lime_c.rgb() } } 补 α = 1", colour<float> { vec3<float> { lime_c.rgb() } }, colour<float> { 0.0f, 1.0f, 0.0f, 1.0f });
}
}

// MARK: main
int main()
{
    useUTF8();

    printf(
        "%s%s mth_05_colour: 颜色（colour_t / color_t）的模型、打包、合成与调整检验 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(colour<float>) = %zu, sizeof(color<float>) = %zu, colour_t 分量顺序 (r, g, b, a)\n",
        sizeof(colour<float>), sizeof(color<float>)
    );

    test_basics();
    test_elementwise();
    test_models();
    test_pack();
    test_luminance();
    test_alpha();
    test_blend();
    test_gamma();
    test_adjust();
    test_space();
    test_palette();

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
