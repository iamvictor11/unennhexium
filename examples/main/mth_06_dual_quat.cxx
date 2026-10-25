// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// mth_06_dual_quat —— 检验 kawaii::mth::dual_quat 的构造 / 分解 / 刚体复合 / 插值
//
//   1. 构造 / identity / from_rotation_translation / to_rotation / to_translation
//   2. multiply（与 mat4 复合一致）
//   3. conjugate / inverse
//   4. rotate / rotate_direction
//   5. to_matrix4 / from_matrix4 往返
//   6. normalize / dot / approx_equal
//   7. nlerp
//   8. sclerp

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/mth/kawaii_mth_dual_quat.hxx"
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <initializer_list>
#include <type_traits>

namespace mth  = kawaii::mth;
namespace ansi = kawaii::ansi;

template <typename T> using vec3 = mth::vec3<T>;
template <typename T> using mat3 = mth::mat3<T, mth::storage_order_col_major>;
template <typename T> using mat4 = mth::mat4<T, mth::storage_order_col_major>;
template <typename T> using quat = mth::quat<T>;
template <typename T> using dual_quat = mth::dual_quat<T>;

// MARK: 编译期不变量
static_assert(sizeof(dual_quat<float>) == sizeof(float) * 8);
static_assert(std::is_trivially_copyable_v<dual_quat<float> >);
static_assert(std::is_same_v<decltype(dual_quat<float> {}.real), quat<float> >);
static_assert(std::is_same_v<decltype(dual_quat<float> {}.dual), quat<float> >);
static_assert(std::is_same_v<decltype(mth::to_rotation(dual_quat<float> {})), quat<float> >);
static_assert(std::is_same_v<decltype(mth::to_translation(dual_quat<float> {})), vec3<float> >);
static_assert(std::is_same_v<decltype(mth::to_matrix4(dual_quat<float> {})), mat4<float> >);
static_assert(std::is_same_v<decltype(mth::rotate(dual_quat<float> {}, vec3<float> {})), vec3<float> >);
static_assert(std::is_same_v<decltype(mth::multiply(dual_quat<float> {}, dual_quat<float> {})), dual_quat<float> >);
static_assert(std::is_same_v<
    decltype(mth::from_rotation_translation(quat<float> {}, vec3<double> {})), dual_quat<double> >);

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

template <typename Q>
void print_quat(const Q& q)
{
    printf("[x %g y %g z %g w %g]", double{ q.x() }, double{ q.y() }, double{ q.z() }, double{ q.w() });
}

template <typename D>
void print_dual_quat(const D& dq)
{
    printf("real ");
    print_quat(dq.real);
    printf(" dual ");
    print_quat(dq.dual);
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

template <typename Q>
void check_quat_near(const char* label, const Q& got, const Q& want, double eps)
{
    const bool same = mth::approx_equal(got, want, eps);
    const bool flipped = mth::approx_equal(got, -want, eps);
    record(same || flipped, label);
    printf("got ");
    print_quat(got);
    printf(" want ");
    print_quat(want);
    printf("%s (eps %g)\n", same ? "" : " (取反后相等)", eps);
}

// dual quat 的 q 与 -q 表示同一个刚体变换，所以按“同向或反向”比较
template <typename D>
void check_dual_quat_near(const char* label, const D& got, const D& want, double eps)
{
    const bool same = mth::approx_equal(got, want, eps);
    const bool flipped = mth::approx_equal(got, -want, eps);
    record(same || flipped, label);
    printf("got ");
    print_dual_quat(got);
    printf(" want ");
    print_dual_quat(want);
    printf("%s (eps %g)\n", same ? "" : " (取反后相等)", eps);
}

// MARK: 1. 构造 / identity / from_rotation_translation / to_rotation / to_translation
void test_basics()
{
    section("1. 构造 / identity / from_rotation_translation / to_rotation / to_translation");

    const dual_quat<float> id;
    check_dual_quat_near("默认构造 == identity", id, dual_quat<float>::identity(), 0.0);
    check_bool("dual_quat::identity() 的 real == quat::identity()", id.real == quat<float>::identity());
    check_bool("dual_quat::identity() 的 dual == 0", id.dual == quat<float> { 0, 0, 0, 0 });
    check_vec_near("to_translation(identity) == 0", mth::to_translation(id), vec3<float> { 0, 0, 0 }, 0.0);
    check_quat_near("to_rotation(identity) == identity", mth::to_rotation(id), quat<float>::identity(), 0.0);

    constexpr float half_pi_f = 1.5707964f;
    const quat<float> qz = mth::axis_angle(vec3<float> { 0, 0, 1 }, half_pi_f);
    const vec3<float> t { 1.0f, 2.0f, 3.0f };
    const dual_quat<float> dq = mth::from_rotation_translation(qz, t);

    check_quat_near("to_rotation(from_rotation_translation(q, t)) == q", mth::to_rotation(dq), qz, 1e-6);
    check_vec_near("to_translation(from_rotation_translation(q, t)) == t", mth::to_translation(dq), t, 1e-6);

    // dual = 1/2 · (0, t) ⊗ real
    check_vec_near(
        "dual 的向量部分 == 1/2 (qw·t + t × qv)",
        dq.dual.vector(), vec3<float> { 1.0606602f, 0.35355339f, 1.0606602f }, 1e-5
    );
    check_double("dual 的标量部分 == -1/2 (t · qv)", double{ dq.dual.scalar() }, -1.0606602, 1e-5);

    check_dual_quat_near("multiply(identity, dq) == dq", mth::multiply(dual_quat<float>::identity(), dq), dq, 1e-6);
    check_dual_quat_near("multiply(dq, identity) == dq", mth::multiply(dq, dual_quat<float>::identity()), dq, 1e-6);

    check_bool("a + b 是逐元素的",
        (dq + id).real == dq.real + id.real && (dq + id).dual == dq.dual + id.dual);
    check_bool("a * 2.0f 是逐元素的",
        (dq * 2.0f).real == dq.real * 2.0f && (dq * 2.0f).dual == dq.dual * 2.0f);
}

// MARK: 2. multiply（与 mat4 复合一致）
void test_multiply()
{
    section("2. multiply（刚体复合，a 后作用）");

    constexpr float half_pi_f = 1.5707964f;
    const quat<float> qz = mth::axis_angle(vec3<float> { 0, 0, 1 }, half_pi_f);
    const quat<float> qx = mth::axis_angle(vec3<float> { 1, 0, 0 }, half_pi_f);
    const vec3<float> ta { 1.0f, 0.0f, -2.0f };
    const vec3<float> tb { 0.0f, 3.0f, 1.0f };
    const dual_quat<float> a = mth::from_rotation_translation(qz, ta);
    const dual_quat<float> b = mth::from_rotation_translation(qx, tb);
    const dual_quat<float> ab = mth::multiply(a, b);

    check_mat_near(
        "to_matrix4(multiply(a, b)) == to_matrix4(a) * to_matrix4(b)",
        mth::to_matrix4(ab), mth::multiply(mth::to_matrix4(a), mth::to_matrix4(b)), 1e-5
    );
    check_mat_near(
        "to_matrix4(a) == compose(t, q, 1)",
        mth::to_matrix4(a), mth::compose(ta, qz, vec3<float> { 1, 1, 1 }), 1e-6
    );

    const vec3<float> p { 1.0f, -2.0f, 0.5f };
    check_vec_near(
        "rotate(multiply(a, b), p) == rotate(a, rotate(b, p))",
        mth::rotate(ab, p), mth::rotate(a, mth::rotate(b, p)), 1e-5
    );
    check_bool("multiply 非交换", !mth::approx_equal(mth::multiply(a, b), mth::multiply(b, a), 1e-3));
}

// MARK: 3. conjugate / inverse
void test_inverse()
{
    section("3. conjugate / inverse");

    const quat<float> q = mth::axis_angle(vec3<float> { 1, 2, 3 }, 0.7f);
    const dual_quat<float> dq = mth::from_rotation_translation(q, vec3<float> { 1.0f, -2.0f, 3.0f });
    const dual_quat<float> id = dual_quat<float>::identity();

    check_dual_quat_near("multiply(dq, inverse(dq)) == identity", mth::multiply(dq, mth::inverse(dq)), id, 1e-5);
    check_dual_quat_near("multiply(inverse(dq), dq) == identity", mth::multiply(mth::inverse(dq), dq), id, 1e-5);
    check_dual_quat_near("单位 dual quat 的 inverse == conjugate", mth::inverse(dq), mth::conjugate(dq), 1e-5);
    check_dual_quat_near("inverse(identity) == identity", mth::inverse(id), id, 0.0);

    const vec3<float> p { 1.0f, 2.0f, 0.0f };
    check_vec_near(
        "rotate(inverse(dq), rotate(dq, p)) == p",
        mth::rotate(mth::inverse(dq), mth::rotate(dq, p)), p, 1e-5
    );
}

// MARK: 4. rotate / rotate_direction
void test_rotate()
{
    section("4. rotate / rotate_direction");

    constexpr float half_pi_f = 1.5707964f;
    const quat<float> qz = mth::axis_angle(vec3<float> { 0, 0, 1 }, half_pi_f);
    const vec3<float> t { 10.0f, 20.0f, 30.0f };
    const dual_quat<float> dq = mth::from_rotation_translation(qz, t);

    check_vec_near("rotate(dq, 原点) == t", mth::rotate(dq, vec3<float> { 0, 0, 0 }), t, 1e-5);
    check_vec_near(
        "绕 Z 90° 再平移：(1,0,0) -> t + (0,1,0)",
        mth::rotate(dq, vec3<float> { 1, 0, 0 }), vec3<float> { 10.0f, 21.0f, 30.0f }, 1e-5
    );

    const vec3<float> d { 1.0f, 0.0f, 0.0f };
    check_vec_near("rotate_direction(dq, d) == rotate(qz, d)", mth::rotate_direction(dq, d), mth::rotate(qz, d), 1e-6);
    check_vec_near(
        "rotate_direction 不受平移影响",
        mth::rotate_direction(dq, d),
        mth::rotate_direction(mth::from_rotation_translation(qz, vec3<float> { 0, 0, 0 }), d), 1e-6
    );
    check_double("rotate_direction 保持长度", double{ mth::norm(mth::rotate_direction(dq, d)) }, 1.0, 1e-6);
}

// MARK: 5. to_matrix4 / from_matrix4 往返
void test_matrix()
{
    section("5. to_matrix4 / from_matrix4 往返");

    constexpr float half_pi_f = 1.5707964f;
    const dual_quat<float> dq = mth::from_rotation_translation(
        mth::axis_angle(vec3<float> { 0, 1, 0 }, 0.9f), vec3<float> { 1.0f, 2.0f, 3.0f });

    const mat4<float> m = mth::to_matrix4(dq);
    check_double("to_matrix4 的 (3,3) == 1", double{ m(3, 3) }, 1.0, 0.0);
    check_vec_near(
        "平移落在第 4 列",
        vec3<float> { m(0, 3), m(1, 3), m(2, 3) }, vec3<float> { 1.0f, 2.0f, 3.0f }, 1e-6
    );

    mat3<float> r3;
    for (size_t i = 0; i < 3; ++i)
        for (size_t j = 0; j < 3; ++j)
            r3(i, j) = m(i, j);
    check_mat_near("3x3 部分 == to_matrix3(to_rotation(dq))", r3, mth::to_matrix3(mth::to_rotation(dq)), 1e-6);

    check_dual_quat_near("from_matrix4(to_matrix4(dq)) == dq", mth::from_matrix4(m), dq, 1e-5);
    check_mat_near("to_matrix4(from_matrix4(m)) == m", mth::to_matrix4(mth::from_matrix4(m)), m, 1e-5);
    check_mat_near(
        "to_matrix4(identity) == I",
        mth::to_matrix4(dual_quat<float>::identity()), mth::identity<float, 4>(), 0.0
    );
}

// MARK: 6. normalize / dot / approx_equal
void test_normalize()
{
    section("6. normalize / dot / approx_equal");

    const dual_quat<float> dq = mth::from_rotation_translation(
        mth::axis_angle(vec3<float> { 0, 0, 1 }, 0.7f), vec3<float> { 1.0f, 2.0f, 3.0f });

    const dual_quat<float> dn = mth::normalize(dq * 2.0f);
    check_double("normalize 后 |real| == 1", double{ mth::norm(dn.real) }, 1.0, 1e-6);
    check_double("normalize 后 dot(real, dual) == 0（dual 正交化）", double{ mth::dot(dn.real, dn.dual) }, 0.0, 1e-6);
    check_vec_near("normalize 不改变平移", mth::to_translation(dn), vec3<float> { 1.0f, 2.0f, 3.0f }, 1e-5);
    check_quat_near("normalize 不改变旋转", mth::to_rotation(dn), mth::to_rotation(dq), 1e-6);

    check_bool("approx_equal(dq, dq)", mth::approx_equal(dq, dq));
    check_bool("!approx_equal(dq, -dq)", !mth::approx_equal(dq, -dq));
    check_bool("!approx_equal(dq, -dq, 1e-3f)", !mth::approx_equal(dq, -dq, 1e-3f));
    check_bool("approx_equal(dq * 2.0f, dq, 10.0f)", mth::approx_equal(dq * 2.0f, dq, 10.0f));

    check_double("dot(a, b) == dot(b, a)", double{ mth::dot(dq, dn) }, double{ mth::dot(dn, dq) }, 1e-6);
    check_double(
        "dot(dq, dq) == |real|^2 + |dual|^2",
        double{ mth::dot(dq, dq) }, 1.0 + double{ mth::dot(dq.dual, dq.dual) }, 1e-5
    );
}

// MARK: 7. nlerp
void test_nlerp()
{
    section("7. nlerp");

    const dual_quat<float> id = dual_quat<float>::identity();
    const dual_quat<float> dq = mth::from_rotation_translation(
        mth::axis_angle(vec3<float> { 0, 0, 1 }, 1.5707964f), vec3<float> { 4.0f, 0.0f, 2.0f });

    check_dual_quat_near("nlerp(id, dq, 0) == id", mth::nlerp(id, dq, 0.0f), id, 1e-6);
    check_dual_quat_near("nlerp(id, dq, 1) == dq", mth::nlerp(id, dq, 1.0f), dq, 1e-6);
    check_dual_quat_near(
        "nlerp 走最短路径：nlerp(id, -dq, 0.5) == nlerp(id, dq, 0.5)",
        mth::nlerp(id, -dq, 0.5f), mth::nlerp(id, dq, 0.5f), 1e-6
    );

    const dual_quat<float> mid = mth::nlerp(id, dq, 0.5f);
    check_double(
        "nlerp 中点的旋转角是一半",
        double{ mth::angle(mth::to_rotation(mid)) },
        0.5 * double{ mth::angle(mth::to_rotation(dq)) }, 1e-5
    );
    check_double("nlerp 结果的 |real| == 1", double{ mth::norm(mid.real) }, 1.0, 1e-6);
    check_double("nlerp 结果 dot(real, dual) == 0", double{ mth::dot(mid.real, mid.dual) }, 0.0, 1e-6);

    const dual_quat<float> ta = mth::from_rotation_translation(quat<float>::identity(), vec3<float> { 0, 0, 0 });
    const dual_quat<float> tb = mth::from_rotation_translation(quat<float>::identity(), vec3<float> { 4, -2, 6 });
    check_vec_near(
        "纯平移时 nlerp 中点 == 平移中点",
        mth::to_translation(mth::nlerp(ta, tb, 0.5f)), vec3<float> { 2.0f, -1.0f, 3.0f }, 1e-6
    );
}

// MARK: 8. sclerp
void test_sclerp()
{
    section("8. sclerp（螺旋插值）");

    const dual_quat<float> id = dual_quat<float>::identity();
    const dual_quat<float> dq = mth::from_rotation_translation(
        mth::axis_angle(vec3<float> { 0, 0, 1 }, 1.5707964f), vec3<float> { 1.0f, 2.0f, 3.0f });
    const dual_quat<float> other = mth::from_rotation_translation(
        mth::axis_angle(vec3<float> { 1, 0, 0 }, -0.4f), vec3<float> { -2.0f, 1.0f, 0.0f });

    check_dual_quat_near("sclerp(dq, other, 0) 精确等于 dq", mth::sclerp(dq, other, 0.0f), dq, 0.0);
    check_dual_quat_near("sclerp(dq, other, 1) 精确等于 other", mth::sclerp(dq, other, 1.0f), other, 0.0);
    check_dual_quat_near("sclerp(dq, dq, 0.5) == dq", mth::sclerp(dq, dq, 0.5f), dq, 1e-5);

    const dual_quat<float> mid = mth::sclerp(id, dq, 0.5f);
    check_double(
        "sclerp 中点的旋转角是一半",
        double{ mth::angle(mth::to_rotation(mid)) },
        0.5 * double{ mth::angle(mth::to_rotation(dq)) }, 1e-5
    );
    check_vec_near("sclerp 中点的平移是一半", mth::to_translation(mid), vec3<float> { 0.5f, 1.0f, 1.5f }, 1e-4);
    check_double("sclerp 结果的 |real| == 1", double{ mth::norm(mid.real) }, 1.0, 1e-6);

    const dual_quat<float> ta = mth::from_rotation_translation(quat<float>::identity(), vec3<float> { 0, 0, 0 });
    const dual_quat<float> tb = mth::from_rotation_translation(quat<float>::identity(), vec3<float> { 4, -2, 6 });
    check_vec_near(
        "纯平移 sclerp 中点 == 平移中点（角度≈0 退化情况）",
        mth::to_translation(mth::sclerp(ta, tb, 0.5f)), vec3<float> { 2.0f, -1.0f, 3.0f }, 1e-5
    );
    check_bool("纯平移 sclerp 不产生 NaN", mth::all_finite(mth::to_translation(mth::sclerp(ta, tb, 0.25f))));
}
}

// MARK: main
int main()
{
    useUTF8();

    printf(
        "%s%s mth_06_dual_quat: dual_quat 的刚体变换与插值检验 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(dual_quat<float>) = %zu, 分量顺序 (real, dual)\n",
        sizeof(dual_quat<float>)
    );

    test_basics();
    test_multiply();
    test_inverse();
    test_rotate();
    test_matrix();
    test_normalize();
    test_nlerp();
    test_sclerp();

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
