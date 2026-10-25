// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// mth_03_mat —— 检验 kawaii::mth::mat 的构造、矩阵代数、变换与投影 / 视图矩阵
//
//   1. 构造 / 访问 / row / col / diag / traits
//   2. mul：mat * mat / mat * vec / vec * mat
//   3. transpose / identity / diagonal / determinant / trace / inverse
//   4. 元素级函数
//   5. translation / scaling / rotation
//   6. perspective：手性 × 深度范围 × y 轴正方向
//   7. ortho / frustum
//   8. look_at
//   9. 矩阵函数：sqrt / exp / ln / pow
//   10. 矩阵分解 / 合成（平移 / 旋转 / 缩放 / 偏斜 / 透视）
//   11. perspective_infinite / reflection / 2D 变换
//   12. viewport / project / unproject（屏幕空间 ↔ 世界空间）

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/mth/kawaii_mth_mat.hxx"
#include "kawaii/mth/kawaii_mth_half.hxx"
#include "kawaii/mth/kawaii_mth_quat.hxx"
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <initializer_list>
#include <type_traits>

namespace mth  = kawaii::mth;
namespace ansi = kawaii::ansi;

using mth::half;

template <typename T> using vec2 = mth::vec2<T>;
template <typename T> using vec3 = mth::vec3<T>;
template <typename T> using vec4 = mth::vec4<T>;
template <typename T> using mat2 = mth::mat2<T, mth::storage_order_col_major>;
template <typename T> using mat3 = mth::mat3<T, mth::storage_order_col_major>;
template <typename T> using mat4 = mth::mat4<T, mth::storage_order_col_major>;
template <typename T> using mat2x3 = mth::mat2x3<T, mth::storage_order_col_major>;

// MARK: 编译期不变量
static_assert(sizeof(mat3<float>) == sizeof(float) * 9);
static_assert(std::is_trivially_copyable_v<mat3<float> >);
static_assert(!std::is_arithmetic_v<mat3<float> >);
static_assert(mth::is_mat_v<mat3<float> >);
static_assert(mth::is_mat_v<const mat2<double>&>);
static_assert(!mth::is_mat_v<vec3<float> >);
static_assert(mth::mat_rows_v<mat2x3<float> > == 2 && mth::mat_cols_v<mat2x3<float> > == 3);
static_assert(mth::mat_storage_order_v<mat3<float> > == mth::storage_order_col_major);
static_assert(std::is_same_v<mth::mat_value_t<mat3<half> >, half>);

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

template <typename M>
void print_mat(const M& m)
{
    printf("[");
    for (size_t r = 0; r < mth::mat_rows_v<M>; ++r)
    {
        if (r != 0) printf("; ");
        for (size_t c = 0; c < mth::mat_cols_v<M>; ++c)
        {
            if (c != 0) printf(" ");
            printf("%g", double(m(r, c)));
        }
    }
    printf("]");
}

// 按“行优先”的直观顺序填一个矩阵，避免受 Order 布局影响
template <typename M>
M from_rows(std::initializer_list<double> vals)
{
    using E = mth::mat_value_t<M>;
    M m;
    const size_t cols = mth::mat_cols_v<M>;
    size_t i = 0;
    for (double v : vals)
    {
        m.at(i / cols, i % cols) = static_cast<E>(v);
        ++i;
    }
    return m;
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

template <typename M>
void check_mat(const char* label, const M& got, const M& want)
{
    record(got == want, label);
    printf("got ");
    print_mat(got);
    printf(" want ");
    print_mat(want);
    printf("\n");
}

template <typename M>
void check_mat_near(const char* label, const M& got, const M& want, double eps)
{
    bool ok = true;
    for (size_t r = 0; r < mth::mat_rows_v<M>; ++r)
        for (size_t c = 0; c < mth::mat_cols_v<M>; ++c)
            ok = ok && near_scalar(double(got(r, c)), double(want(r, c)), eps);

    record(ok, label);
    printf("got ");
    print_mat(got);
    printf(" want ");
    print_mat(want);
    printf(" (eps %g)\n", eps);
}

// 把 eye 空间的点用投影矩阵变换，再做透视除法
template <typename T>
vec3<double> ndc_of(const mth::mat4<T, mth::storage_order_col_major>& p, double x, double y, double z)
{
    const vec4<T> v { static_cast<T>(x), static_cast<T>(y), static_cast<T>(z), T{ 1 } };
    const vec4<T> c = mth::multiply(p, v);
    const double w = double(c[3]);
    return vec3<double> { double(c[0]) / w, double(c[1]) / w, double(c[2]) / w };
}

// MARK: 1. 构造 / 访问 / row / col / diag / traits
void test_basics()
{
    section("1. 构造 / 访问 / row / col / diag / traits");

    const mat3<float> a = from_rows<mat3<float> >({ 1, 2, 3, 4, 5, 6, 7, 8, 9 });
    check_double("a(0,1)", double(a(0, 1)), 2.0, 0.0);
    check_double("a(2,0)", double(a(2, 0)), 7.0, 0.0);
    // col_major 下线性下标 3 落在 (0,1)
    check_double("a.at(3) == a(0,1)", double(a.at(3)), 2.0, 0.0);

    check_vec("a.row(1).get()", a.row(1).get(), vec3<float> { 4, 5, 6 });
    check_vec("a.col(2).get()", a.col(2).get(), vec3<float> { 3, 6, 9 });
    check_vec("a.diag().get()", a.diag().get(), vec3<float> { 1, 5, 9 });
    check_vec("a.anti_diag().get()", a.anti_diag().get(), vec3<float> { 3, 5, 7 });

    mat3<float> b = a;
    b.row(0) = vec3<float> { 9, 8, 7 };
    check_vec("b.row(0) = {9,8,7}", b.row(0).get(), vec3<float> { 9, 8, 7 });
    b.col(2) = vec3<float> { 1, 1, 1 };
    check_vec("b.col(2) = {1,1,1}", b.col(2).get(), vec3<float> { 1, 1, 1 });
    b.diag() = 0.0f;
    check_vec("b.diag() = 0", b.diag().get(), vec3<float> { 0, 0, 0 });

    // 同一个逻辑矩阵、两种布局
    const mth::mat3<float, mth::storage_order_row_major> a_rm =
        from_rows<mth::mat3<float, mth::storage_order_row_major> >({ 1, 2, 3, 4, 5, 6, 7, 8, 9 });
    check_double("row_major a(0,1)", double(a_rm(0, 1)), 2.0, 0.0);
    check_double("row_major at(3) == (1,0)", double(a_rm.at(3)), 4.0, 0.0);
    check_bool("不同布局要用 to_col_major 转换后再比较：to_col_major(a_rm) == a", mth::to_col_major(a_rm) == a);
    check_bool("不同布局要用 to_row_major 转换后再比较：to_row_major(a) == a_rm", mth::to_row_major(a) == a_rm);

    check_bool("is_mat_v<mat3<float>>", mth::is_mat_v<mat3<float> >);
    check_bool("mat_rows_v<mat3<float>> == 3", mth::mat_rows_v<mat3<float> > == 3);
    check_bool("mat_cols_v<mat2x3<float>> == 3", mth::mat_cols_v<mat2x3<float> > == 3);
    check_bool("mat_order_v 是 col_major", mth::mat_storage_order_v<mat3<float> > == mth::storage_order_col_major);
    check_bool("!is_mat_v<vec3<float>>", !mth::is_mat_v<vec3<float> >);
}

// MARK: 2. mul：mat * mat / mat * vec / vec * mat
void test_mul()
{
    section("2. mul：mat * mat / mat * vec / vec * mat");

    const mat2<float> m2 = from_rows<mat2<float> >({ 1, 2, 3, 4 });
    const mat2<float> n2 = from_rows<mat2<float> >({ 5, 6, 7, 8 });
    check_mat("mat2 * mat2", mth::multiply(m2, n2), from_rows<mat2<float> >({ 19, 22, 43, 50 }));

    const mat3<float> a = from_rows<mat3<float> >({ 4, 7, 2, 3, 6, 1, 2, 5, 3 });
    check_mat("mat3 * identity", mth::multiply(a, mth::identity<float, 3>()), a);

    const vec3<float> v { 1, 2, 3 };
    check_vec("mat3 * vec3", mth::multiply(a, v), vec3<float> { 24, 18, 21 });

    const vec2<float> rv { 1, 2 };
    const mat2x3<float> rect = from_rows<mat2x3<float> >({ 1, 2, 3, 4, 5, 6 });
    check_vec("vec2 * mat2x3", mth::multiply(rv, rect), vec3<float> { 9, 12, 15 });

    check_vec(
        "translation * vec4",
        mth::multiply(mth::translation(vec3<float> { 1, 2, 3 }), vec4<float> { 0, 0, 0, 1 }),
        vec4<float> { 1, 2, 3, 1 }
    );
    check_bool("mul 维度：2x3 * 3x2 -> 2x2", std::is_same_v<decltype(mth::multiply(rect, mth::transpose(rect))), mat2<float> >);
    check_bool("mul 维度：vec3 * mat3x2 -> vec2", std::is_same_v<decltype(mth::multiply(v, mth::transpose(rect))), vec2<float> >);

    // 结合律：(A B) v == A (B v)
    const mat3<float> b = from_rows<mat3<float> >({ 1, 0, 2, 0, 1, 0, 3, 0, 1 });
    check_vec_near("(A B) v == A (B v)", mth::multiply(mth::multiply(a, b), v), mth::multiply(a, mth::multiply(b, v)), 1e-6);
}

// MARK: 3. transpose / identity / diagonal / determinant / trace / inverse
void test_algebra()
{
    section("3. transpose / identity / diagonal / determinant / trace / inverse");

    const mat3<float> a = from_rows<mat3<float> >({ 4, 7, 2, 3, 6, 1, 2, 5, 3 });
    check_mat("transpose(transpose(a)) == a", mth::transpose(mth::transpose(a)), a);
    check_double("transpose(a)(0,1) == a(1,0)", double(mth::transpose(a)(0, 1)), 3.0, 0.0);

    const mat2x3<float> rect = from_rows<mat2x3<float> >({ 1, 2, 3, 4, 5, 6 });
    check_mat("transpose(mat2x3) -> mat3x2",
        mth::transpose(rect), from_rows<mth::mat3x2<float, mth::storage_order_col_major> >({ 1, 4, 2, 5, 3, 6 }));

    check_mat("identity<float, 3>()", mth::identity<float, 3>(), from_rows<mat3<float> >({ 1, 0, 0, 0, 1, 0, 0, 0, 1 }));
    check_mat("diagonal({1,2,3})", mth::diagonal(vec3<float> { 1, 2, 3 }), from_rows<mat3<float> >({ 1, 0, 0, 0, 2, 0, 0, 0, 3 }));

    check_double("determinant(a) == 9", double(mth::determinant(a)), 9.0, 1e-5);
    check_double("determinant(mat2{1,2,3,4}) == -2", double(mth::determinant(from_rows<mat2<float> >({ 1, 2, 3, 4 }))), -2.0, 1e-6);
    check_double("determinant(identity4) == 1", double(mth::determinant(mth::identity<float, 4>())), 1.0, 0.0);
    check_double("trace(a) == 13", double(mth::trace(a)), 13.0, 0.0);

    check_mat_near("a * inverse(a) == I", mth::multiply(a, mth::inverse(a)), mth::identity<float, 3>(), 1e-5);
    check_mat_near("inverse(a) * a == I", mth::multiply(mth::inverse(a), a), mth::identity<float, 3>(), 1e-5);
    check_double("determinant(inverse(a)) == 1/9", double(mth::determinant(mth::inverse(a))), 1.0 / 9.0, 1e-5);
    check_double("trace(inverse(a)) == 8/3", double(mth::trace(mth::inverse(a))), 24.0 / 9.0, 1e-5);
    check_mat_near(
        "inverse(translation) 平移到相反方向",
        mth::inverse(mth::translation(vec3<float> { 1, 2, 3 })),
        mth::translation(vec3<float> { -1, -2, -3 }), 1e-6
    );
}

// MARK: 4. 元素级函数
void test_elementwise()
{
    section("4. 元素级函数");

    const mat3<float> e = from_rows<mat3<float> >({ -1.5, 2.5, -0.5, 3.5, -2.5, 0.5, 1.5, -3.5, 2.5 });
    check_mat("abs", mth::abs(e), from_rows<mat3<float> >({ 1.5, 2.5, 0.5, 3.5, 2.5, 0.5, 1.5, 3.5, 2.5 }));
    check_mat("sign", mth::sign(e), from_rows<mat3<float> >({ -1, 1, -1, 1, -1, 1, 1, -1, 1 }));
    check_mat("floor", mth::floor(e), from_rows<mat3<float> >({ -2, 2, -1, 3, -3, 0, 1, -4, 2 }));
    check_mat("ceil", mth::ceil(e), from_rows<mat3<float> >({ -1, 3, 0, 4, -2, 1, 2, -3, 3 }));
    check_mat("round", mth::round(e), from_rows<mat3<float> >({ -2, 3, -1, 4, -3, 1, 2, -4, 3 }));
    check_mat("trunc", mth::trunc(e), from_rows<mat3<float> >({ -1, 2, 0, 3, -2, 0, 1, -3, 2 }));
    check_mat("fract", mth::fract(e), from_rows<mat3<float> >({ 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5 }));
    check_mat("saturate", mth::saturate(e), from_rows<mat3<float> >({ 0, 1, 0, 1, 0, 0.5, 1, 0, 1 }));

    const mat3<float> g = from_rows<mat3<float> >({ -2, 1, 4, 3, 0, -1, 2, 5, 6 });
    check_mat("min(g, 1.0f)", mth::min(g, 1.0f), from_rows<mat3<float> >({ -2, 1, 1, 1, 0, -1, 1, 1, 1 }));
    check_mat("max(g, 1.0f)", mth::max(g, 1.0f), from_rows<mat3<float> >({ 1, 1, 4, 3, 1, 1, 2, 5, 6 }));
    check_mat(
        "min(g, g2)",
        mth::min(g, from_rows<mat3<float> >({ 0, 0, 0, 0, 0, 0, 0, 0, 0 })),
        from_rows<mat3<float> >({ -2, 0, 0, 0, 0, -1, 0, 0, 0 })
    );
    check_mat("clamp(g, 0.0f, 2.0f)", mth::clamp(g, 0.0f, 2.0f), from_rows<mat3<float> >({ 0, 1, 2, 2, 0, 0, 2, 2, 2 }));
    check_mat(
        "lerp(0, g, 0.5f)",
        mth::lerp(from_rows<mat3<float> >({ 0, 0, 0, 0, 0, 0, 0, 0, 0 }), g, 0.5f),
        from_rows<mat3<float> >({ -1, 0.5, 2, 1.5, 0, -0.5, 1, 2.5, 3 })
    );

    check_bool("approx_equal(a, a)", mth::approx_equal(g, g));
    check_bool("!approx_equal(g, g + 1)", !mth::approx_equal(g, g + 1.0f));
    check_bool("approx_equal(g, g + 1, 1.0f)", mth::approx_equal(g, g + 1.0f, 1.0f));
    check_bool("all_finite(g)", mth::all_finite(g));
    check_bool("!any_nan(g)", !mth::any_nan(g));
}

// MARK: 5. translation / scaling / rotation
void test_transform()
{
    section("5. translation / scaling / rotation");

    check_vec("translation({1,2,3}) * (0,0,0,1)", mth::multiply(mth::translation(vec3<float> { 1, 2, 3 }), vec4<float> { 0, 0, 0, 1 }), vec4<float> { 1, 2, 3, 1 });
    check_vec("scaling({2,3,4}) * (1,1,1,1)", mth::multiply(mth::scaling(vec3<float> { 2, 3, 4 }), vec4<float> { 1, 1, 1, 1 }), vec4<float> { 2, 3, 4, 1 });
    check_vec("scaling(2.0f) * (1,2,3,1)", mth::multiply(mth::scaling(2.0f), vec4<float> { 1, 2, 3, 1 }), vec4<float> { 2, 4, 6, 1 });

    // 先缩放再平移
    check_vec(
        "T(10,0,0) * S(2) * (1,1,1,1)",
        mth::multiply(mth::translation(vec3<float> { 10, 0, 0 }), mth::multiply(mth::scaling(2.0f), vec4<float> { 1, 1, 1, 1 })),
        vec4<float> { 12, 2, 2, 1 }
    );

    // 绕 +Z 旋转 90°：右手系下 (1,0,0) -> (0,1,0)
    constexpr float half_pi_f = 1.5707964f;
    check_vec_near(
        "rotation(+Z, 90°) * (1,0,0)",
        mth::multiply(mth::rotation(vec3<float> { 0, 0, 1 }, half_pi_f), vec4<float> { 1, 0, 0, 1 }),
        vec4<float> { 0, 1, 0, 1 }, 1e-6
    );
    check_vec_near(
        "rotation(+X, 90°) * (0,1,0)",
        mth::multiply(mth::rotation(vec3<float> { 1, 0, 0 }, half_pi_f), vec4<float> { 0, 1, 0, 1 }),
        vec4<float> { 0, 0, 1, 1 }, 1e-6
    );
    // 轴向量长度不影响结果（内部归一化）
    check_mat_near(
        "rotation 轴自动归一化",
        mth::rotation(vec3<float> { 0, 0, 5 }, half_pi_f),
        mth::rotation(vec3<float> { 0, 0, 1 }, half_pi_f), 1e-6
    );
    check_mat_near(
        "rotation 的 3x3 部分正交：R * R^T == I",
        mth::multiply(mth::rotation(vec3<float> { 1, 2, 3 }, 0.7f), mth::transpose(mth::rotation(vec3<float> { 1, 2, 3 }, 0.7f))),
        mth::identity<float, 4>(), 1e-5
    );
    check_double("rotation 保持行列式为 1", double(mth::determinant(mth::rotation(vec3<float> { 1, 2, 3 }, 0.7f))), 1.0, 1e-5);
}

// MARK: 6. perspective：手性 × 深度范围 × y 轴正方向
void test_perspective()
{
    section("6. perspective：手性 × 深度范围 × y 轴正方向");

    struct cfg_t final { mth::handedness hand; mth::depth_range depth; const char* name; };
    const cfg_t cfgs[] {
        { mth::handedness_right, mth::depth_range_zero_to_one, "RH depth[0,1]" },
        { mth::handedness_right, mth::depth_range_minus_one_to_one, "RH depth[-1,1]" },
        { mth::handedness_left, mth::depth_range_zero_to_one, "LH depth[0,1]" },
        { mth::handedness_left, mth::depth_range_minus_one_to_one, "LH depth[-1,1]" },
    };

    constexpr float half_pi_f = 1.5707964f;
    char label[128];

    for (const cfg_t& c : cfgs)
    {
        const bool rh = (c.hand == mth::handedness_right);
        const bool z01 = (c.depth == mth::depth_range_zero_to_one);
        const double near_z = rh ? -1.0 : 1.0;
        const double far_z = rh ? -100.0 : 100.0;
        const double want_near = z01 ? 0.0 : -1.0;

        const mat4<float> p = mth::perspective(half_pi_f, 1.0f, 1.0f, 100.0f, c.hand, c.depth, mth::y_axis_up);

        snprintf(label, sizeof(label), "perspective %s: near -> %g", c.name, want_near);
        check_double(label, ndc_of(p, 0, 0, near_z)[2], want_near, 1e-6);

        snprintf(label, sizeof(label), "perspective %s: far -> 1", c.name);
        check_double(label, ndc_of(p, 0, 0, far_z)[2], 1.0, 1e-6);

        snprintf(label, sizeof(label), "perspective %s: x=1 近平面 -> ndc.x = 1", c.name);
        check_double(label, ndc_of(p, 1, 1, near_z)[0], 1.0, 1e-6);
    }

    // y 轴正方向：同一点在裁剪空间里的 y 符号
    const mat4<float> p_up = mth::perspective(
        half_pi_f, 1.0f, 1.0f, 100.0f, mth::handedness_right,
        mth::depth_range_zero_to_one, mth::y_axis_up
    );
    const mat4<float> p_down = mth::perspective(
        half_pi_f, 1.0f, 1.0f, 100.0f, mth::handedness_right,
        mth::depth_range_zero_to_one, mth::y_axis_down
    );
    check_double("y_axis_up: (0,1,-1) -> ndc.y = +1", ndc_of(p_up, 0, 1, -1)[1], 1.0, 1e-6);
    check_double("y_axis_down: (0,1,-1) -> ndc.y = -1", ndc_of(p_down, 0, 1, -1)[1], -1.0, 1e-6);

    // 宽高比：aspect = 2 时 x = 2 落在右边界
    const mat4<float> p2 = mth::perspective(
        half_pi_f, 2.0f, 1.0f, 100.0f, mth::handedness_right,
        mth::depth_range_zero_to_one, mth::y_axis_up
    );
    check_double("aspect = 2: (2,0,-1) -> ndc.x = 1", ndc_of(p2, 2, 0, -1)[0], 1.0, 1e-6);

    // 端到端：相机在 (0,0,5) 看原点，n = 1、f = 100、RH [0,1] 下原点应落在 80/99
    const mat4<float> view = mth::look_at(vec3<float> { 0, 0, 5 }, vec3<float> { 0, 0, 0 }, vec3<float> { 0, 1, 0 });
    const mat4<float> pv = mth::multiply(p_up, view);
    check_double("P * V：世界原点 (0,0,0) 的 ndc.z", ndc_of(pv, 0, 0, 0)[2], 80.0 / 99.0, 1e-6);
}

// MARK: 7. ortho / frustum
void test_ortho_frustum()
{
    section("7. ortho / frustum");

    const mat4<float> o = mth::orthographic(
        -2.0f, 2.0f, -1.0f, 1.0f, 1.0f, 100.0f,
        mth::handedness_right, mth::depth_range_zero_to_one, mth::y_axis_up
    );
    const vec3<double> n00 = ndc_of(o, -2, -1, -1);
    check_double("ortho: 近平面左下 -> (-1,-1,0)", n00[0], -1.0, 1e-6);
    check_double("ortho: 近平面左下 y", n00[1], -1.0, 1e-6);
    check_double("ortho: 近平面 z = 0", n00[2], 0.0, 1e-6);
    const vec3<double> f11 = ndc_of(o, 2, 1, -100);
    check_double("ortho: 远平面右上 -> (1,1,1)", f11[0], 1.0, 1e-6);
    check_double("ortho: 远平面 y", f11[1], 1.0, 1e-6);
    check_double("ortho: 远平面 z = 1", f11[2], 1.0, 1e-6);

    const mat4<float> o_dn =
        mth::orthographic(
            -2.0f, 2.0f, -1.0f, 1.0f, 1.0f, 100.0f,
            mth::handedness_right, mth::depth_range_zero_to_one, mth::y_axis_down
        );
    check_double("ortho y_axis_down: y 翻转", ndc_of(o_dn, 0, 1, -1)[1], -1.0, 1e-6);

    const mat4<float> o_lh =
        mth::orthographic(
            -2.0f, 2.0f, -1.0f, 1.0f, 1.0f, 100.0f,
            mth::handedness_left, mth::depth_range_zero_to_one, mth::y_axis_up
        );
    check_double("ortho LH: +z 为前方，near -> 0", ndc_of(o_lh, 0, 0, 1)[2], 0.0, 1e-6);
    check_double("ortho LH: far -> 1", ndc_of(o_lh, 0, 0, 100)[2], 1.0, 1e-6);

    // frustum(-1,1,-1,1,n,f) 应当与 perspective(90°, 1, n, f) 等价
    const mat4<float> fr =
        mth::frustum(
            -1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 100.0f,
            mth::handedness_right, mth::depth_range_zero_to_one, mth::y_axis_up
        );
    const mat4<float> pe =
        mth::perspective(
            1.5707964f, 1.0f, 1.0f, 100.0f,
            mth::handedness_right, mth::depth_range_zero_to_one, mth::y_axis_up
        );
    check_mat_near("frustum(-1,1,-1,1) == perspective(90°,1)", fr, pe, 1e-6);
    check_double("frustum: 近平面角点 -> (-1,-1)", ndc_of(fr, -1, -1, -1)[0], -1.0, 1e-6);
    check_double("frustum: 近平面角点 y", ndc_of(fr, -1, -1, -1)[1], -1.0, 1e-6);
}

// MARK: 8. look_at
void test_look_at()
{
    section("8. look_at");

    const vec3<float> eye_rh { 0, 0, 5 };
    const vec3<float> center { 0, 0, 0 };
    const vec3<float> up { 0, 1, 0 };

    const mat4<float> view_rh = mth::look_at(eye_rh, center, up, mth::handedness_right);
    check_vec_near("RH: eye -> 原点", mth::multiply(view_rh, vec4<float> { 0, 0, 5, 1 }), vec4<float> { 0, 0, 0, 1 }, 1e-6);
    check_vec_near("RH: center -> (0,0,-5)", mth::multiply(view_rh, vec4<float> { 0, 0, 0, 1 }), vec4<float> { 0, 0, -5, 1 }, 1e-6);
    check_vec_near("RH: 世界 +X -> 视图 +X", mth::multiply(view_rh, vec4<float> { 1, 0, 5, 1 }), vec4<float> { 1, 0, 0, 1 }, 1e-6);
    check_vec_near("RH: 世界 +Y -> 视图 +Y", mth::multiply(view_rh, vec4<float> { 0, 1, 5, 1 }), vec4<float> { 0, 1, 0, 1 }, 1e-6);

    const mat4<float> view_lh = mth::look_at(vec3<float> { 0, 0, -5 }, center, up, mth::handedness_left);
    check_vec_near(
        "LH: center -> (0,0,+5)",
        mth::multiply(view_lh, vec4<float> { 0, 0, 0, 1 }),
        vec4<float> { 0, 0, 5, 1 }, 1e-6
    );

    const mat4<float> view_dn = mth::look_at(eye_rh, center, up, mth::handedness_right, mth::y_axis_down);
    check_vec_near("y_axis_down: 世界 +Y -> 视图 -Y", mth::multiply(view_dn, vec4<float> { 0, 1, 5, 1 }), vec4<float> { 0, -1, 0, 1 }, 1e-6);

    check_mat_near(
        "view * inverse(view) == I",
        mth::multiply(view_rh, mth::inverse(view_rh)),
        mth::identity<float, 4>(), 1e-5
    );
    mat3<float> view_r3;
    for (size_t r = 0; r < 3; ++r)
        for (size_t c = 0; c < 3; ++c)
            view_r3(r, c) = view_rh(r, c);
    check_mat_near("view 的 3x3 部分正交：R * R^T == I", mth::multiply(view_r3, mth::transpose(view_r3)), mth::identity<float, 3>(), 1e-6);

    // 斜视角：相机在 (1,2,3) 看原点，center 应落在 -|eye| 的 -Z 上
    const mat4<float> view_oblique = mth::look_at(vec3<float> { 1, 2, 3 }, center, up);
    const double dist = std::sqrt(14.0);
    check_vec_near(
        "RH 斜视角: center -> (0,0,-|eye|)",
        mth::multiply(view_oblique, vec4<float> { 0, 0, 0, 1 }),
        vec4<float> { 0, 0, static_cast<float>(-dist), 1 }, 1e-6
    );
}
}

// MARK: 9. 矩阵函数：sqrt / exp / ln / pow
void test_matrix_functions()
{
    section("9. 矩阵函数：sqrt / exp / ln / pow");

    const mat3<float> d3 = from_rows<mat3<float> >({ 4, 0, 0, 0, 9, 0, 0, 0, 16 });
    check_mat_near("sqrt(diag(4,9,16))", mth::sqrt(d3), from_rows<mat3<float> >({ 2, 0, 0, 0, 3, 0, 0, 0, 4 }), 1e-5);

    const mat2<float> spd = from_rows<mat2<float> >({ 2, 1, 1, 2 });
    check_mat_near("sqrt(m) * sqrt(m) == m", mth::multiply(mth::sqrt(spd), mth::sqrt(spd)), spd, 1e-5);

    check_mat("exp(0) == I", mth::exp(from_rows<mat2<float> >({ 0, 0, 0, 0 })), mth::identity<float, 2>());
    check_mat_near("exp(diag(1,2))", mth::exp(from_rows<mat2<float> >({ 1, 0, 0, 2 })), from_rows<mat2<float> >({ 2.7182818f, 0, 0, 7.389056f }), 1e-5);
    check_mat_near("exp([[0,-1],[1,0]]) 是旋转矩阵", mth::exp(from_rows<mat2<float> >({ 0, -1, 1, 0 })), from_rows<mat2<float> >({ 0.5403023f, -0.84147096f, 0.84147096f, 0.5403023f }), 1e-5);

    check_mat("ln(I) == 0", mth::ln(mth::identity<float, 3>()), from_rows<mat3<float> >({ 0, 0, 0, 0, 0, 0, 0, 0, 0 }));
    check_mat_near(
        "ln(diag(1,e,e^2))",
        mth::ln(from_rows<mat3<float> >({ 1, 0, 0, 0, 2.7182818f, 0, 0, 0, 7.389056f })),
        from_rows<mat3<float> >({ 0, 0, 0, 0, 1, 0, 0, 0, 2 }), 1e-5
    );
    check_mat_near("exp(ln(m)) == m", mth::exp(mth::ln(spd)), spd, 1e-5);

    const mat3<float> a = from_rows<mat3<float> >({ 4, 7, 2, 3, 6, 1, 2, 5, 3 });
    check_mat("pow(m, 2) == m * m", mth::pow(a, 2), mth::multiply(a, a));
    check_mat("pow(m, 0) == I", mth::pow(a, 0), mth::identity<float, 3>());
    check_mat("pow(m, -1) == inverse(m)", mth::pow(a, -1), mth::inverse(a));
    check_mat_near("pow(diag(4,9,16), 0.5)", mth::pow(d3, 0.5f), from_rows<mat3<float> >({ 2, 0, 0, 0, 3, 0, 0, 0, 4 }), 1e-4);
}

// MARK: 10. 矩阵分解 / 合成（平移 / 旋转 / 缩放 / 偏斜 / 透视）
void test_decompose_compose()
{
    section("10. 矩阵分解 / 合成（平移 / 旋转 / 缩放 / 偏斜 / 透视）");

    const mth::quat<float> qz = mth::axis_angle(vec3<float> { 0, 0, 1 }, 1.5707964f);

    vec4<float> persp;
    vec3<float> trans;
    mth::quat<float> rot;
    vec3<float> skew;
    vec3<float> scale;

    const vec4<float> persp0 { 0, 0, 0, 1 };
    const vec3<float> trans0 { 1, 2, 3 };
    const vec3<float> skew0 { 0, 0, 0 };
    const vec3<float> scale0 { 2, 3, 4 };

    const mat4<float> m_trs = mth::compose(persp0, trans0, qz, skew0, scale0);
    mth::decompose(m_trs, &persp, &trans, &rot, &skew, &scale);
    check_vec_near("decompose TRS: translation", trans, trans0, 1e-5);
    check_vec_near("decompose TRS: scaling", scale, scale0, 1e-5);
    check_vec_near("decompose TRS: skew == 0", skew, skew0, 1e-5);
    check_vec_near("decompose TRS: perspective", persp, persp0, 1e-6);
    check_mat_near("decompose TRS: rotation", mth::to_matrix3(rot), mth::to_matrix3(qz), 1e-5);
    check_mat_near("compose(decompose(TRS)) == TRS", mth::compose(persp, trans, rot, skew, scale), m_trs, 1e-5);

    const vec3<float> skew1 { 0.25f, -0.5f, 0.75f };
    const vec3<float> scale1 { 1, 2, 3 };
    const vec3<float> trans1 { -1, 0.5f, 2 };
    const mth::quat<float> rot1 = mth::axis_angle(vec3<float> { 1, 2, 3 }, 0.7f);
    const mat4<float> m_sk = mth::compose(persp0, trans1, rot1, skew1, scale1);
    mth::decompose(m_sk, &persp, &trans, &rot, &skew, &scale);
    check_mat_near("compose(decompose(skew)) == 原矩阵", mth::compose(persp, trans, rot, skew, scale), m_sk, 1e-4);
    check_bool("decompose 报出非零偏斜", std::fabs(double(skew[0])) > 1e-3);

    mth::decompose(mth::identity<float, 4>(), &persp, &trans, &rot, &skew, &scale);
    check_vec_near("decompose(I): translation", trans, vec3<float> { 0, 0, 0 }, 0.0);
    check_vec_near("decompose(I): scaling", scale, vec3<float> { 1, 1, 1 }, 0.0);
    check_mat_near("decompose(I): rotation", mth::to_matrix3(rot), mth::identity<float, 3>(), 0.0);
    check_vec_near("decompose(I): perspective", persp, persp0, 0.0);

    const vec3<float> trans2 { 0, 0, -2 };
    const vec4<float> persp2 { 0, 0, -0.1f, 1 };
    const mat4<float> m_persp = mth::compose(persp2, trans2, mth::quat<float>::identity(), skew0, vec3<float> { 1, 1, 1 });
    mth::decompose(m_persp, &persp, &trans, &rot, &skew, &scale);
    check_bool("decompose 报出非零透视", std::fabs(double(persp[2])) > 1e-4);
    // decompose 会先除以 m(3,3)，所以还原出来的是 M / m(3,3)
    check_mat_near("compose(decompose(透视)) == M / m(3,3)", mth::compose(persp, trans, rot, skew, scale), m_persp * (1.0f / m_persp(3, 3)), 1e-4);
    check_double("decompose 的 perspective.w == 1 - p·t", double(persp[3]), double(1.0f - mth::dot(vec3<float> { persp[0], persp[1], persp[2] }, trans)), 1e-5);

    const vec3<float> scale_r { 1, 1, -1 };
    const mat4<float> m_refl = mth::compose(vec3<float> { 0, 0, 0 }, mth::quat<float>::identity(), scale_r);
    mth::decompose(m_refl, nullptr, nullptr, &rot, nullptr, &scale);
    check_mat_near("compose(decompose(反射)) == 反射矩阵", mth::compose(vec3<float> { 0, 0, 0 }, rot, scale), m_refl, 1e-5);

    // 只取需要的分量：其余传 nullptr
    mth::decompose(m_trs, nullptr, &trans, nullptr, nullptr, nullptr);
    check_vec_near("只取 translation，其余传 nullptr", trans, trans0, 1e-5);
}

// MARK: 11. perspective_infinite / reflection / 2D 变换
void test_graphics_extra()
{
    section("11. perspective_infinite / reflection / 2D 变换");

    const mat4<float> p_inf = mth::perspective_infinite(1.5707964f, 1.0f, 1.0f);
    check_double("infinite: 近平面 -> ndc.z = 0", ndc_of(p_inf, 0, 0, -1)[2], 0.0, 1e-6);
    check_double("infinite: z = -1e4 -> ndc.z ≈ 1", ndc_of(p_inf, 0, 0, -1e4)[2], 1.0, 1e-4);
    check_double(
        "infinite: 横向与 perspective 一致",
        ndc_of(p_inf, 1, 0, -1)[0],
        ndc_of(mth::perspective(1.5707964f, 1.0f, 1.0f, 100.0f), 1, 0, -1)[0], 1e-6
    );

    const mat4<float> mirror = mth::reflection(vec3<float> { 1, 0, 0 }, 1.0f);
    const vec4<float> mp = mth::multiply(mirror, vec4<float> { 2, 0, 0, 1 });
    check_vec_near("reflection: (2,0,0) 跨 x=1 -> (0,0,0)",
        vec3<float> { mp[0], mp[1], mp[2] }, vec3<float> { 0, 0, 0 }, 1e-6);
    const vec4<float> mp2 = mth::multiply(mirror, vec4<float> { 0, 2, 3, 1 });
    check_vec_near("reflection: (0,2,3) 跨 x=1 -> (2,2,3)", vec3<float> { mp2[0], mp2[1], mp2[2] }, vec3<float> { 2, 2, 3 }, 1e-6);

    const mat3<float> t2d = mth::translation(mth::vec2<float> { 1, 2 });
    check_vec_near("2D 平移", mth::multiply(t2d, vec3<float> { 0.5f, 0.5f, 1 }), vec3<float> { 1.5f, 2.5f, 1 }, 1e-6);
    const mat3<float> s2d = mth::scaling(mth::vec2<float> { 2, 3 });
    check_vec_near("2D 缩放", mth::multiply(s2d, vec3<float> { 1, 1, 1 }), vec3<float> { 2, 3, 1 }, 1e-6);
    const mat3<float> r2d = mth::rotation(1.5707964f);
    check_vec_near("2D 旋转 90°", mth::multiply(r2d, vec3<float> { 1, 0, 1 }), vec3<float> { 0, 1, 1 }, 1e-6);

    const mat3<float> o2d = mth::orthographic(-2.0f, 2.0f, -1.0f, 1.0f);
    check_vec_near("2D orthographic: (2,1) -> (1,1)", mth::multiply(o2d, vec3<float> { 2, 1, 1 }), vec3<float> { 1, 1, 1 }, 1e-6);

    vec3<float> c_right;
    vec3<float> c_up;
    vec3<float> c_back;
    mth::camera_basis(mth::look_at(vec3<float> { 0, 0, 5 }, vec3<float> { 0, 0, 0 }, vec3<float> { 0, 1, 0 }), &c_right, &c_up, &c_back);
    check_vec_near("camera_basis: right", c_right, vec3<float> { 1, 0, 0 }, 1e-6);
    check_vec_near("camera_basis: up", c_up, vec3<float> { 0, 1, 0 }, 1e-6);
    check_vec_near("camera_basis: back", c_back, vec3<float> { 0, 0, 1 }, 1e-6);

    const mat3<float> nm = mth::normal_matrix(mth::scaling(vec3<float> { 2, 3, 4 }));
    check_vec_near(
        "normal_matrix(diag(2,3,4)) 的对角",
        vec3<float> { nm(0, 0), nm(1, 1), nm(2, 2) },
        vec3<float> { 0.5f, 1.0f / 3.0f, 0.25f }, 1e-6
    );
}

// MARK: 12. viewport / project / unproject
void test_viewport()
{
    section("12. viewport / project / unproject");

    constexpr float half_pi_f = 1.5707964f;
    const mat4<float> proj = mth::perspective(half_pi_f, 1.0f, 1.0f, 100.0f);
    const mat4<float> view = mth::look_at(vec3<float> { 0, 0, 5 }, vec3<float> { 0, 0, 0 }, vec3<float> { 0, 1, 0 });
    const mat4<float> vpm = mth::multiply(proj, view);
    const mat4<float> ivpm = mth::inverse(vpm);

    const mth::viewport<float> vp {
        mth::vec2<float> { 10.0f, 20.0f },
        mth::vec2<float> { 800.0f, 600.0f },
        0.0f,
        1.0f
    };
    const mth::viewport<float> vp_depth {
        mth::vec2<float> { 0.0f, 0.0f },
        mth::vec2<float> { 800.0f, 600.0f },
        0.5f,
        100.0f
    };

    const vec3<float> world { 1.0f, 2.0f, 0.0f };
    const vec3<float> ndc = mth::project_ndc(vpm, world);

    check_vec_near(
        "project_ndc(世界原点)",
        mth::project_ndc(vpm, vec3<float> { 0, 0, 0 }),
        vec3<float> { 0.0f, 0.0f, 80.0f / 99.0f }, 1e-5
    );
    check_vec_near("unproject_ndc(project_ndc(w)) == w", mth::unproject_ndc(ivpm, ndc), world, 1e-4);
    check_bool("w≈0 时 project_ndc 不产生 NaN", mth::all_finite(mth::project_ndc(vpm, vec3<float> { 0, 0, 5 })));

    const vec3<float> window = mth::project(vpm, world, vp);
    check_vec_near("project -> unproject 往返", mth::unproject(ivpm, window, vp), world, 1e-3);
    check_vec_near(
        "视口中心对应世界原点",
        mth::project(vpm, vec3<float> { 0, 0, 0 }, vp),
        vec3<float> { 410.0f, 320.0f, 80.0f / 99.0f }, 1e-5
    );

    check_vec_near(
        "to_window: ndc (0,0) -> 视口中心",
        mth::to_window(vec3<float> { 0, 0, 0 }, vp), vec3<float> { 410.0f, 320.0f, 0.0f }, 1e-6
    );
    check_vec_near(
        "to_window: ndc (-1,-1) -> offset",
        mth::to_window(vec3<float> { -1, -1, 0 }, vp), vec3<float> { 10.0f, 20.0f, 0.0f }, 1e-6
    );
    check_vec_near(
        "to_window: ndc (1,1) -> offset + size",
        mth::to_window(vec3<float> { 1, 1, 1 }, vp), vec3<float> { 810.0f, 620.0f, 1.0f }, 1e-6
    );

    const vec3<float> ndc_sample { 0.25f, -0.5f, 0.75f };
    check_vec_near(
        "from_window(to_window(ndc)) == ndc",
        mth::from_window(mth::to_window(ndc_sample, vp), vp), ndc_sample, 1e-6
    );

    const mth::ray<float> ray = mth::unproject_ray(ivpm, window, vp);
    check_double("unproject_ray 的 origin 落在近平面上", double{ ray.origin[2] }, 4.0, 1e-4);
    check_double("unproject_ray 的 direction 长度为 1", double{ mth::norm(ray.direction) }, 1.0, 1e-6);
    check_double(
        "direction 指向世界点",
        double{ mth::dot(ray.direction, mth::normalize(world - ray.origin)) }, 1.0, 1e-5
    );
    const float ray_s = mth::dot(world - ray.origin, ray.direction);
    check_bool("射线参数 s > 0（世界点在射线正方向）", ray_s > 0.0f);
    check_vec_near("origin + direction * s == world", ray.origin + ray.direction * ray_s, world, 1e-3);

    check_double(
        "depth_range_zero_to_one: ndc.z = 0 -> near",
        double{ mth::to_window(vec3<float> { 0, 0, 0 }, vp_depth, mth::depth_range_zero_to_one)[2] }, 0.5, 1e-6
    );
    check_double(
        "depth_range_zero_to_one: ndc.z = 1 -> far",
        double{ mth::to_window(vec3<float> { 0, 0, 1 }, vp_depth, mth::depth_range_zero_to_one)[2] }, 100.0, 1e-6
    );
    check_double(
        "depth_range_minus_one_to_one: ndc.z = -1 -> near",
        double{ mth::to_window(vec3<float> { 0, 0, -1 }, vp_depth, mth::depth_range_minus_one_to_one)[2] }, 0.5, 1e-6
    );
    check_double(
        "depth_range_minus_one_to_one: ndc.z = 1 -> far",
        double{ mth::to_window(vec3<float> { 0, 0, 1 }, vp_depth, mth::depth_range_minus_one_to_one)[2] }, 100.0, 1e-6
    );

    const vec3<float> z01 = mth::to_window(vec3<float> { 0.3f, -0.7f, 0.4f }, vp_depth, mth::depth_range_zero_to_one);
    const vec3<float> zm1 = mth::to_window(vec3<float> { 0.3f, -0.7f, -0.2f }, vp_depth, mth::depth_range_minus_one_to_one);
    check_bool(
        "depth_range 重载的 z 落在 [near, far]",
        z01[2] >= vp_depth.near && z01[2] <= vp_depth.far && zm1[2] >= vp_depth.near && zm1[2] <= vp_depth.far
    );
    check_vec_near(
        "from_window(to_window(ndc, range), range) == ndc",
        mth::from_window(zm1, vp_depth, mth::depth_range_minus_one_to_one),
        vec3<float> { 0.3f, -0.7f, -0.2f }, 1e-5
    );
    // z 的解释方式必须和投影矩阵一致：[-1,1] 的检查配 [-1,1] 的投影矩阵
    const mat4<float> proj_m11 = mth::perspective(1.5707964f, 1.0f, 1.0f, 100.0f,
        mth::handedness_right, mth::depth_range_minus_one_to_one);
    const mat4<float> vpm_m11 = mth::multiply(proj_m11, view);
    const mat4<float> ivpm_m11 = mth::inverse(vpm_m11);

    check_vec_near(
        "带 depth_range 的 project -> unproject 往返",
        mth::unproject(
            ivpm_m11,
            mth::project(vpm_m11, world, vp_depth, mth::depth_range_minus_one_to_one),
            vp_depth, mth::depth_range_minus_one_to_one
        ),
        world, 1e-3
    );

    const vec3<float> window_world = mth::project(vpm_m11, world, vp_depth, mth::depth_range_minus_one_to_one);
    const mth::ray<float> ray_m11 = mth::unproject_ray(ivpm_m11, window_world, vp_depth, mth::depth_range_minus_one_to_one);
    check_double("depth_range_minus_one_to_one 的 ray origin 也在近平面上", double{ ray_m11.origin[2] }, 4.0, 1e-3);
    check_double("depth_range_minus_one_to_one 的 direction 长度为 1", double{ mth::norm(ray_m11.direction) }, 1.0, 1e-6);
}

// MARK: main
int main()
{
    useUTF8();

    printf(
        "%s%s mth_03_mat: mat 的代数运算 / 变换 / 投影与视图检验 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(mat4<float>) = %zu, rows = %zu, cols = %zu\n",
        sizeof(mat4<float>), mth::mat_rows_v<mat4<float> >, mth::mat_cols_v<mat4<float> >
    );

    test_basics();
    test_mul();
    test_algebra();
    test_elementwise();
    test_transform();
    test_perspective();
    test_ortho_frustum();
    test_look_at();
    test_matrix_functions();
    test_decompose_compose();
    test_graphics_extra();
    test_viewport();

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
