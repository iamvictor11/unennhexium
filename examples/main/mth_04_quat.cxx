// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// mth_04_quat —— 检验 kawaii::mth::quat 的构造、逐元素运算、四元数代数与旋转转换
//
//   1. 构造 / 访问 / identity / 逐元素运算符
//   2. conjugate / norm / normalize / inverse / dot
//   3. multiply（Hamilton 积）
//   4. rotate
//   5. axis_angle / to_matrix3 / to_matrix4 / from_matrix
//   6. slerp / nlerp
//   7. 与 mat 的 rotation 交叉验证

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/mth/kawaii_mth_quat.hxx"
#include "kawaii/mth/kawaii_mth_half.hxx"
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <initializer_list>
#include <type_traits>

namespace mth  = kawaii::mth;
namespace ansi = kawaii::ansi;

using mth::half;

template <typename T> using vec3 = mth::vec3<T>;
template <typename T> using vec4 = mth::vec4<T>;
template <typename T> using mat3 = mth::mat3<T, mth::storage_order_col_major>;
template <typename T> using mat4 = mth::mat4<T, mth::storage_order_col_major>;
template <typename T> using quat = mth::quat<T>;

// MARK: 编译期不变量
static_assert(sizeof(quat<float>) == sizeof(float) * 4);
static_assert(std::is_trivially_copyable_v<quat<float> >);
static_assert(std::is_same_v<decltype(mth::conjugate(quat<float> {})), quat<float> >);
static_assert(std::is_same_v<decltype(mth::to_matrix3(quat<float> {})), mat3<float> >);
static_assert(std::is_same_v<decltype(mth::to_matrix4(quat<float> {})), mat4<float> >);
static_assert(std::is_same_v<decltype(mth::axis_angle(vec3<float> {}, 0.0f)), quat<float> >);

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

template <typename Q>
void check_quat(const char* label, const Q& got, const Q& want)
{
    record(got == want, label);
    printf("got ");
    print_quat(got);
    printf(" want ");
    print_quat(want);
    printf("\n");
}

// 四元数 q 与 -q 表示同一个旋转，所以按“同向或反向”比较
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

// MARK: 1. 构造 / 访问 / identity / 逐元素运算符
void test_basics()
{
    section("1. 构造 / 访问 / identity / 逐元素运算符");

    const quat<float> q { 1.0f, 2.0f, 3.0f, 4.0f };
    check_double("q.x()", double{ q.x() }, 1.0, 0.0);
    check_double("q.y()", double{ q.y() }, 2.0, 0.0);
    check_double("q.z()", double{ q.z() }, 3.0, 0.0);
    check_double("q.w()", double{ q.w() }, 4.0, 0.0);
    check_vec_near("q.vector()", q.vector(), vec3<float> { 1, 2, 3 }, 0.0);
    check_double("q.scalar()", double{ q.scalar() }, 4.0, 0.0);

    const quat<float> id;
    check_quat("默认构造 == identity", id, quat<float> { 0, 0, 0, 1 });
    check_quat("quat::identity()", quat<float>::identity(), quat<float> { 0, 0, 0, 1 });

    check_bool("q == q", q == q);
    check_bool("q != identity", q != id);

    // 运算符都是逐元素的
    const quat<float> a { 1, 2, 3, 4 };
    const quat<float> b { 5, 6, 7, 8 };
    check_quat("a + b", a + b, quat<float> { 6, 8, 10, 12 });
    check_quat("a - b", a - b, quat<float> { -4, -4, -4, -4 });
    check_quat("a * b（逐元素）", a * b, quat<float> { 5, 12, 21, 32 });
    check_quat("a / b", a / b, quat<float> { 1.0f / 5.0f, 2.0f / 6.0f, 3.0f / 7.0f, 4.0f / 8.0f });
    check_quat("a * 2.0f", a * 2.0f, quat<float> { 2, 4, 6, 8 });
    check_quat("2.0f * a", 2.0f * a, quat<float> { 2, 4, 6, 8 });
    check_quat("-a", -a, quat<float> { -1, -2, -3, -4 });

    quat<float> acc { 1, 1, 1, 1 };
    acc += a;
    check_quat("acc += a", acc, quat<float> { 2, 3, 4, 5 });
    acc *= 2.0f;
    check_quat("acc *= 2.0f", acc, quat<float> { 4, 6, 8, 10 });
}

// MARK: 2. conjugate / norm / normalize / inverse / dot
void test_norm()
{
    section("2. conjugate / norm / normalize / inverse / dot");

    const quat<float> q { 1, 2, 3, 4 };
    check_quat("conjugate", mth::conjugate(q), quat<float> { -1, -2, -3, 4 });
    check_double("norm_sq", double{ mth::norm_sq(q) }, 30.0, 1e-6);
    check_double("norm", double{ mth::norm(q) }, std::sqrt(30.0), 1e-6);
    check_double("dot(q, q) == norm_sq", double{ mth::dot(q, q) }, 30.0, 1e-6);

    const quat<float> n = mth::normalize(q);
    check_double("norm(normalize(q)) == 1", double{ mth::norm(n) }, 1.0, 1e-6);

    check_quat_near("q * inverse(q) == identity", mth::multiply(q, mth::inverse(q)), quat<float>::identity(), 1e-6);
    check_quat_near("inverse(单位四元数) == 单位四元数", mth::inverse(quat<float>::identity()), quat<float>::identity(), 0.0);

    // 单位四元数的逆就是共轭
    check_quat_near("inverse(normalize(q)) == conjugate", mth::inverse(n), mth::conjugate(n), 1e-6);
}

// MARK: 3. multiply
void test_multiply()
{
    section("3. multiply（Hamilton 积）");

    constexpr float half_pi_f = 1.5707964f;
    const quat<float> qz = mth::axis_angle(vec3<float> { 0, 0, 1 }, half_pi_f);

    // 两次 90° 绕 Z 等于一次 180°
    check_quat_near("qz * qz == axis_angle(Z,180°)", mth::multiply(qz, qz), mth::axis_angle(vec3<float> { 0, 0, 1 }, 2.0f * half_pi_f), 1e-6);

    // 单位四元数是乘法单位元
    check_quat_near("identity * q == q", mth::multiply(quat<float>::identity(), qz), qz, 1e-6);
    check_quat_near("q * identity == q", mth::multiply(qz, quat<float>::identity()), qz, 1e-6);

    // 非交换：先绕 X 再绕 Z 与反过来不同
    const quat<float> qx = mth::axis_angle(vec3<float> { 1, 0, 0 }, half_pi_f);
    check_bool("multiply 非交换", !mth::approx_equal(mth::multiply(qz, qx), mth::multiply(qx, qz), 1e-3f));

    // (q1 q2) 作用在向量上 == q1 作用在 (q2 作用的结果) 上
    const vec3<float> v { 1, 0, 0 };
    check_vec_near("(qz qx) v == qz (qx v)", mth::rotate(mth::multiply(qz, qx), v), mth::rotate(qz, mth::rotate(qx, v)), 1e-6);
}

// MARK: 4. rotate
void test_rotate()
{
    section("4. rotate");

    constexpr float half_pi_f = 1.5707964f;
    const quat<float> qz = mth::axis_angle(vec3<float> { 0, 0, 1 }, half_pi_f);
    const quat<float> qx = mth::axis_angle(vec3<float> { 1, 0, 0 }, half_pi_f);

    check_vec_near("绕 Z 90°: (1,0,0) -> (0,1,0)", mth::rotate(qz, vec3<float> { 1, 0, 0 }), vec3<float> { 0, 1, 0 }, 1e-6);
    check_vec_near("绕 X 90°: (0,1,0) -> (0,0,1)", mth::rotate(qx, vec3<float> { 0, 1, 0 }), vec3<float> { 0, 0, 1 }, 1e-6);
    check_vec_near("单位四元数不改变向量", mth::rotate(quat<float>::identity(), vec3<float> { 1, 2, 3 }), vec3<float> { 1, 2, 3 }, 0.0);
    check_vec_near("rotate 保持长度", mth::rotate(qz, vec3<float> { 1, 2, 2 }), vec3<float> { -2, 1, 2 }, 1e-6);
    // 非单位四元数也能正确旋转（内部按 |q|^2 归一）
    const quat<float> q2 { 0, 0, 1.4142135f, 1.4142135f };
    check_vec_near("rotate 对非单位四元数也正确", mth::rotate(q2, vec3<float> { 1, 0, 0 }), vec3<float> { 0, 1, 0 }, 1e-6);
}

// MARK: 5. axis_angle / 矩阵互转
void test_matrix()
{
    section("5. axis_angle / to_matrix3 / to_matrix4 / from_matrix");

    constexpr float half_pi_f = 1.5707964f;
    const quat<float> qz = mth::axis_angle(vec3<float> { 0, 0, 1 }, half_pi_f);

    const mat3<float> rz = mth::to_matrix3(qz);
    check_mat_near("to_matrix3(绕 Z 90°)", rz, from_rows<mat3<float> >({ 0, -1, 0, 1, 0, 0, 0, 0, 1 }), 1e-6);

    const mat4<float> rz4 = mth::to_matrix4(qz);
    check_double("to_matrix4 的 (3,3) == 1", double{ rz4(3, 3) }, 1.0, 0.0);

    // 与 mat::rotation 的 3x3 部分一致
    const mat4<float> r4 = mth::rotation(vec3<float> { 1, 2, 3 }, 0.7f);
    mat3<float> r3;
    for (size_t i = 0; i < 3; ++i)
        for (size_t j = 0; j < 3; ++j)
            r3(i, j) = r4(i, j);
    check_mat_near("to_matrix3(axis_angle) == rotation 的 3x3", mth::to_matrix3(mth::axis_angle(vec3<float> { 1, 2, 3 }, 0.7f)), r3, 1e-6);

    // from_matrix 往返（q 与 -q 等价）
    check_quat_near("from_matrix(to_matrix3(q)) == q", mth::from_matrix(mth::to_matrix3(qz)), qz, 1e-6);
    check_quat_near("from_matrix(to_matrix4(q)) == q", mth::from_matrix(mth::to_matrix4(qz)), qz, 1e-6);
    check_quat_near("from_matrix(rotation 的 3x3)", mth::from_matrix(r3), mth::axis_angle(vec3<float> { 1, 2, 3 }, 0.7f), 1e-5);

    // 轴长度不影响结果（内部归一化）
    check_quat_near("axis_angle 轴自动归一化", mth::axis_angle(vec3<float> { 0, 0, 5 }, half_pi_f), qz, 1e-6);
}

// MARK: 6. slerp / nlerp
void test_interp()
{
    section("6. slerp / nlerp");

    constexpr float half_pi_f = 1.5707964f;
    const quat<float> id = quat<float>::identity();
    const quat<float> qz = mth::axis_angle(vec3<float> { 0, 0, 1 }, half_pi_f);
    const quat<float> half_z = mth::axis_angle(vec3<float> { 0, 0, 1 }, half_pi_f * 0.5f);

    check_quat_near("slerp(q, q, 0.5) == q", mth::slerp(qz, qz, 0.5f), qz, 1e-6);
    check_quat_near("slerp(id, qz, 0) == id", mth::slerp(id, qz, 0.0f), id, 1e-6);
    check_quat_near("slerp(id, qz, 1) == qz", mth::slerp(id, qz, 1.0f), qz, 1e-6);
    check_quat_near("slerp(id, qz, 0.5) == 45°", mth::slerp(id, qz, 0.5f), half_z, 1e-6);
    check_quat_near("nlerp(id, qz, 0.5) == 45°", mth::nlerp(id, qz, 0.5f), half_z, 1e-5);

    // 走最短路径：qz 与 -qz 表示同一旋转，插值应仍落在 0..90°
    check_quat_near("slerp 走最短路径", mth::slerp(id, -qz, 0.5f), half_z, 1e-6);
    check_quat_near("nlerp 走最短路径", mth::nlerp(id, -qz, 0.5f), half_z, 1e-5);

    // 插值结果的模长仍为 1
    check_double("norm(slerp(id, qz, 0.3)) == 1", double{ mth::norm(mth::slerp(id, qz, 0.3f)) }, 1.0, 1e-6);
    check_double("norm(nlerp(id, qz, 0.3)) == 1", double{ mth::norm(mth::nlerp(id, qz, 0.3f)) }, 1.0, 1e-6);
}

// MARK: 7. 与 mat 交叉验证
void test_cross()
{
    section("7. 与 mat / vec 的交叉验证");

    constexpr float half_pi_f = 1.5707964f;
    const vec3<float> axis { 1, 2, 3 };
    const float angle = 0.7f;

    const quat<float> q = mth::axis_angle(axis, angle);
    const mat4<float> m = mth::rotation(axis, angle);
    const vec3<float> v { 1, -2, 0.5f };

    // 四元数旋转 == 矩阵旋转
    const vec4<float> mv = mth::multiply(m, vec4<float> { v[0], v[1], v[2], 1.0f });
    check_vec_near("rotate(q, v) == rotation(axis, angle) * v", mth::rotate(q, v), vec3<float> { mv[0], mv[1], mv[2] }, 1e-6);

    // 矩阵 -> 四元数 -> 矩阵
    mat3<float> m3;
    for (size_t i = 0; i < 3; ++i)
        for (size_t j = 0; j < 3; ++j)
            m3(i, j) = m(i, j);
    check_mat_near("to_matrix3(from_matrix(m3)) == m3", mth::to_matrix3(mth::from_matrix(m3)), m3, 1e-6);
}

// MARK: 8. look_rotation / rotation_euler / to_euler
void test_orientation()
{
    section("8. look_rotation / from_euler / to_euler");

    // 朝 -Z、上为 +Y 就是单位四元数
    check_quat_near(
        "look_rotation((0,0,-1), (0,1,0)) == identity",
        mth::look_rotation(vec3<float> { 0, 0, -1 }, vec3<float> { 0, 1, 0 }),
        quat<float>::identity(), 1e-6
    );

    const vec3<float> fwd { 1, 0, 0 };
    const quat<float> ql = mth::look_rotation(fwd, vec3<float> { 0, 1, 0 });
    check_vec_near("rotate(look_rotation(f, up), (0,0,-1)) == f", mth::rotate(ql, vec3<float> { 0, 0, -1 }), fwd, 1e-6);
    check_vec_near("look_rotation 保持 up 朝上", mth::rotate(ql, vec3<float> { 0, 1, 0 }), vec3<float> { 0, 1, 0 }, 1e-6);

    // 欧拉角：单轴时就是轴角
    check_quat_near(
        "from_euler(x,0,0) == axis_angle(X,x)",
        mth::from_euler(vec3<float> { 0.3f, 0, 0 }),
        mth::axis_angle(vec3<float> { 1, 0, 0 }, 0.3f), 1e-6
    );
    check_quat_near(
        "from_euler(0,y,0) == axis_angle(Y,y)",
        mth::from_euler(vec3<float> { 0, 0.4f, 0 }),
        mth::axis_angle(vec3<float> { 0, 1, 0 }, 0.4f), 1e-6
    );
    check_quat_near(
        "from_euler(0,0,z) == axis_angle(Z,z)",
        mth::from_euler(vec3<float> { 0, 0, 0.5f }),
        mth::axis_angle(vec3<float> { 0, 0, 1 }, 0.5f), 1e-6
    );

    // angle / axis 与 axis_angle 往返
    const quat<float> qa = mth::axis_angle(vec3<float> { 0, 0, 1 }, 0.9f);
    check_double("angle(axis_angle(Z, 0.9)) == 0.9", double{ mth::angle(qa) }, 0.9, 1e-6);
    check_vec_near("axis(axis_angle(Z, 0.9)) == (0,0,1)", mth::axis(qa), vec3<float> { 0, 0, 1 }, 1e-6);
    check_quat_near("axis_angle(axis(q), angle(q)) == q", mth::axis_angle(mth::axis(qa), mth::angle(qa)), qa, 1e-6);
    check_mat_near("rotation(q) == to_matrix4(q)", mth::rotation(qa), mth::to_matrix4(qa), 0.0);

    // 往返
    const vec3<float> euler { 0.3f, -0.2f, 0.7f };
    const quat<float> qe = mth::from_euler(euler);
    check_vec_near("to_euler(from_euler(e)) == e", mth::to_euler(qe), euler, 1e-5);
    check_quat_near("from_euler(to_euler(q)) == q", mth::from_euler(mth::to_euler(qe)), qe, 1e-5);

    // 自定义顺序（attitude）：zyx 就是 qz * qy * qx
    const vec3<float> e2 { 0.3f, -0.2f, 0.7f };
    check_quat_near("from_euler(e, zyx) == qz * qy * qx",
        mth::from_euler(e2, mth::axis_order_zyx),
        mth::multiply(
            mth::axis_angle(vec3<float> { 0, 0, 1 }, e2[2]),
            mth::multiply(
                mth::axis_angle(vec3<float> { 0, 1, 0 }, e2[1]),
                mth::axis_angle(vec3<float> { 1, 0, 0 }, e2[0]))), 1e-6);
    check_vec_near("to_euler(from_euler(e, zyx), zyx) == e",
        mth::to_euler(mth::from_euler(e2, mth::axis_order_zyx), mth::axis_order_zyx), e2, 1e-5);
    check_vec_near("to_euler(from_euler(e, xzy), xzy) == e",
        mth::to_euler(mth::from_euler(e2, mth::axis_order_xzy),
            mth::axis_order_xzy), e2, 1e-5);

    // proper Euler（首尾同轴，ZXZ）：中间角取 [0, π]
    const vec3<float> e3 { 0.3f, 0.4f, 0.7f };
    check_vec_near(
        "to_euler(from_euler(e, zxz), zxz) == e",
        mth::to_euler(mth::from_euler(e3, mth::axis_order_zxz),
        mth::axis_order_zxz), e3, 1e-5
    );
    check_quat_near("from_euler(e, zxz) == qz * qx * qz",
        mth::from_euler(e3, mth::axis_order_zxz),
        mth::multiply(
            mth::axis_angle(vec3<float> { 0, 0, 1 }, e3[0]),
            mth::multiply(
                mth::axis_angle(vec3<float> { 1, 0, 0 }, e3[1]),
                mth::axis_angle(vec3<float> { 0, 0, 1 }, e3[2])
            )
        ), 1e-6
    );

    // swing-twist 分解
    const quat<float> qs = mth::axis_angle(vec3<float> { 1, 2, 3 }, 0.7f);
    mth::quat<float> sw;
    mth::quat<float> tw2;
    mth::swing_twist(qs, vec3<float> { 0, 0, 1 }, &sw, &tw2);
    check_quat_near("swing * twist == q", mth::multiply(sw, tw2), qs, 1e-6);
    check_vec_near("twist 的轴就是给定的轴", mth::axis(tw2), vec3<float> { 0, 0, 1 }, 1e-5);

    // 左手版 look_rotation：相机朝 +Z
    const quat<float> lh = mth::look_rotation(vec3<float> { 0, 0, 1 }, vec3<float> { 0, 1, 0 }, mth::handedness_left);
    check_quat_near("左手 look_rotation((0,0,1),(0,1,0)) == identity", lh, quat<float>::identity(), 1e-6);
    check_vec_near("左手：rotate(q,(0,0,1)) == forward", mth::rotate(lh, vec3<float> { 0, 0, 1 }), vec3<float> { 0, 0, 1 }, 1e-6);
}
}

// MARK: main
int main()
{
    useUTF8();

    printf(
        "%s%s mth_04_quat: quat 的代数运算与旋转转换检验 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(quat<float>) = %zu, 分量顺序 (x, y, z, w)\n",
        sizeof(quat<float>)
    );

    test_basics();
    test_norm();
    test_multiply();
    test_rotate();
    test_matrix();
    test_interp();
    test_cross();
    test_orientation();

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
