// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/mth/kawaii_mth_mat.hxx"
#include "kawaii/internal/mth/kawaii_mth_vec.hxx"

namespace kawaii_internal::mth
{
// MARK: quat_t
template <arithmetic T>
struct quat_t final
{
private:
    vec4_t<T> m_data;
public:
    constexpr quat_t() : m_data(T{ 0 }, T{ 0 }, T{ 0 }, T{ 1 }) {}
    constexpr quat_t(T x, T y, T z, T w) : m_data(x, y, z, w) {}
    explicit constexpr quat_t(const vec4_t<T>& v) : m_data(v) {}
    explicit constexpr quat_t(const vec3_t<T>& v, T w) : m_data(v[0], v[1], v[2], w) {}
    template <arithmetic U>
    explicit constexpr quat_t(const quat_t<U>& other) :
        m_data(static_cast<T>(other[0]), static_cast<T>(other[1]), static_cast<T>(other[2]), static_cast<T>(other[3])) {}
public:
    constexpr auto operator[](size_t i) -> T& { return m_data[i]; }
    constexpr auto operator[](size_t i) const -> const T& { return m_data[i]; }
    constexpr auto at(size_t i) -> T& { return m_data[i]; }
    constexpr auto at(size_t i) const -> const T& { return m_data[i]; }
public:
    constexpr auto data() -> T* { return m_data.data(); }
    constexpr auto data() const -> const T* { return m_data.data(); }
public:
    constexpr auto x() -> T& { return m_data[0]; }
    constexpr auto x() const -> const T& { return m_data[0]; }
    constexpr auto y() -> T& { return m_data[1]; }
    constexpr auto y() const -> const T& { return m_data[1]; }
    constexpr auto z() -> T& { return m_data[2]; }
    constexpr auto z() const -> const T& { return m_data[2]; }
    constexpr auto w() -> T& { return m_data[3]; }
    constexpr auto w() const -> const T& { return m_data[3]; }
public:
    constexpr auto vector() const -> vec3_t<T> { return vec3_t<T>{ m_data[0], m_data[1], m_data[2] }; }
    constexpr auto scalar() const -> T { return m_data[3]; }
public:
    static constexpr auto identity() -> quat_t { return quat_t { T{ 0 }, T{ 0 }, T{ 0 }, T{ 1 } }; }
public:
    constexpr friend bool operator==(const quat_t& a, const quat_t& b) { return a.m_data == b.m_data; }
    constexpr friend bool operator!=(const quat_t& a, const quat_t& b) { return !(a == b); }
public:
    constexpr friend quat_t operator+(const quat_t& a, const quat_t& b)
    {
        return quat_t { a.x() + b.x(), a.y() + b.y(), a.z() + b.z(), a.w() + b.w() };
    }
    constexpr friend quat_t operator-(const quat_t& a, const quat_t& b)
    {
        return quat_t { a.x() - b.x(), a.y() - b.y(), a.z() - b.z(), a.w() - b.w() };
    }
    constexpr friend quat_t operator*(const quat_t& a, const quat_t& b)
    {
        return quat_t { a.x() * b.x(), a.y() * b.y(), a.z() * b.z(), a.w() * b.w() };
    }
    constexpr friend quat_t operator/(const quat_t& a, const quat_t& b)
    {
        return quat_t { a.x() / b.x(), a.y() / b.y(), a.z() / b.z(), a.w() / b.w() };
    }
    constexpr friend quat_t operator+(const quat_t& a, T s)
    {
        return quat_t { a.x() + s, a.y() + s, a.z() + s, a.w() + s };
    }
    constexpr friend quat_t operator+(T s, const quat_t& a) { return a + s; }
    constexpr friend quat_t operator-(const quat_t& a, T s)
    {
        return quat_t { a.x() - s, a.y() - s, a.z() - s, a.w() - s };
    }
    constexpr friend quat_t operator-(T s, const quat_t& a)
    {
        return quat_t { s - a.x(), s - a.y(), s - a.z(), s - a.w() };
    }
    constexpr friend quat_t operator*(const quat_t& a, T s)
    {
        return quat_t { a.x() * s, a.y() * s, a.z() * s, a.w() * s };
    }
    constexpr friend quat_t operator*(T s, const quat_t& a) { return a * s; }
    constexpr friend quat_t operator/(const quat_t& a, T s)
    {
        return quat_t { a.x() / s, a.y() / s, a.z() / s, a.w() / s };
    }
    constexpr friend quat_t operator/(T s, const quat_t& a)
    {
        return quat_t { s / a.x(), s / a.y(), s / a.z(), s / a.w() };
    }
    constexpr friend quat_t operator-(const quat_t& a)
    {
        return quat_t { -a.x(), -a.y(), -a.z(), -a.w() };
    }
    constexpr friend quat_t operator+(const quat_t& a) { return a; }
    constexpr quat_t& operator+=(const quat_t& other)
    {
        m_data += other.m_data;
        return *this;
    }
    constexpr quat_t& operator-=(const quat_t& other)
    {
        m_data -= other.m_data;
        return *this;
    }
    constexpr quat_t& operator*=(const quat_t& other)
    {
        m_data *= other.m_data;
        return *this;
    }
    constexpr quat_t& operator/=(const quat_t& other)
    {
        m_data /= other.m_data;
        return *this;
    }
    constexpr quat_t& operator+=(T s)
    {
        m_data += s;
        return *this;
    }
    constexpr quat_t& operator-=(T s)
    {
        m_data -= s;
        return *this;
    }
    constexpr quat_t& operator*=(T s)
    {
        m_data *= s;
        return *this;
    }
    constexpr quat_t& operator/=(T s)
    {
        m_data /= s;
        return *this;
    }
};

// MARK: conjugate / norm
template <arithmetic T>
constexpr auto conjugate(const quat_t<T>& q) noexcept
{
    return quat_t<T>{ -q.x(), -q.y(), -q.z(), q.w() };
}
template <arithmetic T>
constexpr auto norm_sq(const quat_t<T>& q) noexcept
{
    using F = math_detail::promote_t<T>;
    const F x = static_cast<F>(q.x());
    const F y = static_cast<F>(q.y());
    const F z = static_cast<F>(q.z());
    const F w = static_cast<F>(q.w());
    return math_detail::make_num<T>(x * x + y * y + z * z + w * w);
}
template <arithmetic T>
constexpr auto norm(const quat_t<T>& q) noexcept
{
    return ::kawaii_internal::mth::sqrt(norm_sq(q));
}
template <arithmetic T>
constexpr auto normalize(const quat_t<T>& q) noexcept
{
    using F = math_detail::promote_t<T>;
    const F n = static_cast<F>(::kawaii_internal::mth::norm(q));
    return quat_t<T>{
        math_detail::make_num<T>(static_cast<F>(q.x()) / n),
        math_detail::make_num<T>(static_cast<F>(q.y()) / n),
        math_detail::make_num<T>(static_cast<F>(q.z()) / n),
        math_detail::make_num<T>(static_cast<F>(q.w()) / n)
    };
}
template <arithmetic T>
constexpr auto inverse(const quat_t<T>& q) noexcept
{
    using F = math_detail::promote_t<T>;
    const F n2 = static_cast<F>(norm_sq(q));
    return quat_t<T>{
        math_detail::make_num<T>(-static_cast<F>(q.x()) / n2),
        math_detail::make_num<T>(-static_cast<F>(q.y()) / n2),
        math_detail::make_num<T>(-static_cast<F>(q.z()) / n2),
        math_detail::make_num<T>(static_cast<F>(q.w()) / n2)
    };
}
template <arithmetic T, arithmetic U>
constexpr auto dot(const quat_t<T>& a, const quat_t<U>& b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    F acc = static_cast<F>(a.x()) * static_cast<F>(b.x());
    acc += static_cast<F>(a.y()) * static_cast<F>(b.y());
    acc += static_cast<F>(a.z()) * static_cast<F>(b.z());
    acc += static_cast<F>(a.w()) * static_cast<F>(b.w());
    return math_detail::make_num<R>(acc);
}

// MARK: multiply
template <arithmetic T, arithmetic U>
constexpr auto multiply(const quat_t<T>& a, const quat_t<U>& b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F ax = static_cast<F>(a.x());
    const F ay = static_cast<F>(a.y());
    const F az = static_cast<F>(a.z());
    const F aw = static_cast<F>(a.w());
    const F bx = static_cast<F>(b.x());
    const F by = static_cast<F>(b.y());
    const F bz = static_cast<F>(b.z());
    const F bw = static_cast<F>(b.w());
    return quat_t<R>{
        math_detail::make_num<R>(aw * bx + ax * bw + ay * bz - az * by),
        math_detail::make_num<R>(aw * by - ax * bz + ay * bw + az * bx),
        math_detail::make_num<R>(aw * bz + ax * by - ay * bx + az * bw),
        math_detail::make_num<R>(aw * bw - ax * bx - ay * by - az * bz)
    };
}

// MARK: rotate
template <arithmetic T, arithmetic U>
constexpr auto rotate(const quat_t<T>& q, const vec_t<U, 3>& v) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F ux = static_cast<F>(q.x());
    const F uy = static_cast<F>(q.y());
    const F uz = static_cast<F>(q.z());
    const F w = static_cast<F>(q.w());
    const F vx = static_cast<F>(v[0]);
    const F vy = static_cast<F>(v[1]);
    const F vz = static_cast<F>(v[2]);
    const F n2 = ux * ux + uy * uy + uz * uz + w * w;
    const F cx = uy * vz - uz * vy;
    const F cy = uz * vx - ux * vz;
    const F cz = ux * vy - uy * vx;
    const F k = F{ 2 } / n2;
    return vec_t<R, 3>{
        math_detail::make_num<R>(vx + k * (w * cx + (uy * cz - uz * cy))),
        math_detail::make_num<R>(vy + k * (w * cy + (uz * cx - ux * cz))),
        math_detail::make_num<R>(vz + k * (w * cz + (ux * cy - uy * cx)))
    };
}

// MARK: mk
template <arithmetic T>
constexpr auto axis_angle(const vec_t<T, 3>& axis, T angle) noexcept
{
    using F = math_detail::promote_t<T>;
    const F ax = static_cast<F>(axis[0]);
    const F ay = static_cast<F>(axis[1]);
    const F az = static_cast<F>(axis[2]);
    const F len = ::kawaii_internal::mth::sqrt(ax * ax + ay * ay + az * az);
    const F half = static_cast<F>(angle) * F{ 0.5 };
    const F s = ::kawaii_internal::mth::sin(half) / len;
    const F c = ::kawaii_internal::mth::cos(half);
    return quat_t<T>{
        math_detail::make_num<T>(ax * s),
        math_detail::make_num<T>(ay * s),
        math_detail::make_num<T>(az * s),
        math_detail::make_num<T>(c)
    };
}
template <arithmetic T, storage_order_t Order>
constexpr auto from_matrix(const mat_t<T, 3, 3, Order>& m) noexcept
{
    using F = math_detail::promote_t<T>;
    const F m00 = static_cast<F>(m(0, 0));
    const F m01 = static_cast<F>(m(0, 1));
    const F m02 = static_cast<F>(m(0, 2));
    const F m10 = static_cast<F>(m(1, 0));
    const F m11 = static_cast<F>(m(1, 1));
    const F m12 = static_cast<F>(m(1, 2));
    const F m20 = static_cast<F>(m(2, 0));
    const F m21 = static_cast<F>(m(2, 1));
    const F m22 = static_cast<F>(m(2, 2));

    const F trace = m00 + m11 + m22;
    F x = F{ 0 }, y = F{ 0 }, z = F{ 0 }, w = F{ 1 };
    if (trace > F{ 0 })
    {
        const F s = ::kawaii_internal::mth::sqrt(trace + F{ 1 }) * F{ 2 };
        w = F{ 0.25 } * s;
        x = (m21 - m12) / s;
        y = (m02 - m20) / s;
        z = (m10 - m01) / s;
    }
    else if (m00 > m11 && m00 > m22)
    {
        const F s = ::kawaii_internal::mth::sqrt(F{ 1 } + m00 - m11 - m22) * F{ 2 };
        w = (m21 - m12) / s;
        x = F{ 0.25 } * s;
        y = (m01 + m10) / s;
        z = (m02 + m20) / s;
    }
    else if (m11 > m22)
    {
        const F s = ::kawaii_internal::mth::sqrt(F{ 1 } + m11 - m00 - m22) * F{ 2 };
        w = (m02 - m20) / s;
        x = (m01 + m10) / s;
        y = F{ 0.25 } * s;
        z = (m12 + m21) / s;
    }
    else
    {
        const F s = ::kawaii_internal::mth::sqrt(F{ 1 } + m22 - m00 - m11) * F{ 2 };
        w = (m10 - m01) / s;
        x = (m02 + m20) / s;
        y = (m12 + m21) / s;
        z = F{ 0.25 } * s;
    }
    return quat_t<T>{
        math_detail::make_num<T>(x),
        math_detail::make_num<T>(y),
        math_detail::make_num<T>(z),
        math_detail::make_num<T>(w)
    };
}
template <arithmetic T, storage_order_t Order>
constexpr auto from_matrix(const mat_t<T, 4, 4, Order>& m) noexcept
{
    mat_t<T, 3, 3, Order> r;
    for (size_t i = 0; i < 3; ++i)
        for (size_t j = 0; j < 3; ++j)
            r(i, j) = m(i, j);
    return from_matrix(r);
}

// MARK: to
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto to_matrix3(const quat_t<T>& q) noexcept
{
    using F = math_detail::promote_t<T>;
    const quat_t<T> n = normalize(q);
    const F x = static_cast<F>(n.x());
    const F y = static_cast<F>(n.y());
    const F z = static_cast<F>(n.z());
    const F w = static_cast<F>(n.w());
    const F xx = x * x, yy = y * y, zz = z * z;
    const F xy = x * y, xz = x * z, yz = y * z;
    const F wx = w * x, wy = w * y, wz = w * z;

    mat_t<T, 3, 3, Order> r;
    r(0, 0) = math_detail::make_num<T>(F{ 1 } - F{ 2 } * (yy + zz));
    r(0, 1) = math_detail::make_num<T>(F{ 2 } * (xy - wz));
    r(0, 2) = math_detail::make_num<T>(F{ 2 } * (xz + wy));
    r(1, 0) = math_detail::make_num<T>(F{ 2 } * (xy + wz));
    r(1, 1) = math_detail::make_num<T>(F{ 1 } - F{ 2 } * (xx + zz));
    r(1, 2) = math_detail::make_num<T>(F{ 2 } * (yz - wx));
    r(2, 0) = math_detail::make_num<T>(F{ 2 } * (xz - wy));
    r(2, 1) = math_detail::make_num<T>(F{ 2 } * (yz + wx));
    r(2, 2) = math_detail::make_num<T>(F{ 1 } - F{ 2 } * (xx + yy));
    return r;
}
template <arithmetic T>
constexpr auto to_matrix4(const quat_t<T>& q) noexcept
{
    const mat_t<T, 3, 3, storage_order_col_major> r3 = to_matrix3(q);
    mat_t<T, 4, 4, storage_order_col_major> r;
    for (size_t i = 0; i < 3; ++i)
        for (size_t j = 0; j < 3; ++j)
            r(i, j) = r3(i, j);
    r(3, 3) = T{ 1 };
    return r;
}

// MARK: rotation / angle / axis
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto rotation(const quat_t<T>& q) noexcept
{
    const mat_t<T, 3, 3, Order> r3 = to_matrix3<T, Order>(q);
    mat_t<T, 4, 4, Order> r;
    for (size_t i = 0; i < 3; ++i)
        for (size_t j = 0; j < 3; ++j)
            r(i, j) = r3(i, j);
    r(3, 3) = T{ 1 };
    return r;
}
template <arithmetic T>
constexpr auto angle(const quat_t<T>& q) noexcept
{
    using F = math_detail::promote_t<T>;
    const F x = static_cast<F>(q.x());
    const F y = static_cast<F>(q.y());
    const F z = static_cast<F>(q.z());
    const F len = ::kawaii_internal::mth::sqrt(x * x + y * y + z * z);
    return math_detail::make_num<T>(F{ 2 } * ::kawaii_internal::mth::atan2(len, static_cast<F>(q.w())));
}
template <arithmetic T>
constexpr auto axis(const quat_t<T>& q) noexcept
{
    using F = math_detail::promote_t<T>;
    const vec_t<F, 3> v { static_cast<F>(q.x()), static_cast<F>(q.y()), static_cast<F>(q.z()) };
    const F len = ::kawaii_internal::mth::norm(v);
    if (len == F{ 0 })
        return vec_t<T, 3> { T{ 1 }, T{ 0 }, T{ 0 } };

    const vec_t<F, 3> n = v / len;
    return vec_t<T, 3> {
        math_detail::make_num<T>(n[0]), math_detail::make_num<T>(n[1]), math_detail::make_num<T>(n[2])
    };
}

// MARK: slerp / nlerp
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto nlerp(const quat_t<T>& a, const quat_t<U>& b, V t) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using F = math_detail::promote_t<R>;
    const quat_t<R> qa { static_cast<R>(a.x()), static_cast<R>(a.y()), static_cast<R>(a.z()), static_cast<R>(a.w()) };
    quat_t<R> qb { static_cast<R>(b.x()), static_cast<R>(b.y()), static_cast<R>(b.z()), static_cast<R>(b.w()) };
    if (dot(qa, qb) < R{ 0 }) qb = -qb;

    const F s = static_cast<F>(t);
    return normalize(quat_t<R>{
        math_detail::make_num<R>(static_cast<F>(qa.x()) + (static_cast<F>(qb.x()) - static_cast<F>(qa.x())) * s),
        math_detail::make_num<R>(static_cast<F>(qa.y()) + (static_cast<F>(qb.y()) - static_cast<F>(qa.y())) * s),
        math_detail::make_num<R>(static_cast<F>(qa.z()) + (static_cast<F>(qb.z()) - static_cast<F>(qa.z())) * s),
        math_detail::make_num<R>(static_cast<F>(qa.w()) + (static_cast<F>(qb.w()) - static_cast<F>(qa.w())) * s)
    });
}
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto slerp(const quat_t<T>& a, const quat_t<U>& b, V t) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using F = math_detail::promote_t<R>;
    const quat_t<R> qa = normalize(quat_t<R>{
        static_cast<R>(a.x()), static_cast<R>(a.y()), static_cast<R>(a.z()), static_cast<R>(a.w()) });
    quat_t<R> qb = normalize(quat_t<R>{
        static_cast<R>(b.x()), static_cast<R>(b.y()), static_cast<R>(b.z()), static_cast<R>(b.w()) });

    F d = static_cast<F>(dot(qa, qb));
    if (d < F{ 0 })
    {
        qb = -qb;
        d = -d;
    }
    if (d > F{ 0.9995 })
        return nlerp(qa, qb, t);

    const F theta = ::kawaii_internal::mth::acos(d);
    const F sin_theta = ::kawaii_internal::mth::sin(theta);
    const F s = static_cast<F>(t);
    const F wa = ::kawaii_internal::mth::sin((F{ 1 } - s) * theta) / sin_theta;
    const F wb = ::kawaii_internal::mth::sin(s * theta) / sin_theta;
    return quat_t<R>{
        math_detail::make_num<R>(static_cast<F>(qa.x()) * wa + static_cast<F>(qb.x()) * wb),
        math_detail::make_num<R>(static_cast<F>(qa.y()) * wa + static_cast<F>(qb.y()) * wb),
        math_detail::make_num<R>(static_cast<F>(qa.z()) * wa + static_cast<F>(qb.z()) * wb),
        math_detail::make_num<R>(static_cast<F>(qa.w()) * wa + static_cast<F>(qb.w()) * wb)
    };
}

// MARK: approx_equal
template <arithmetic T, arithmetic U>
constexpr bool approx_equal(const quat_t<T>& a, const quat_t<U>& b) noexcept
{
    return ::kawaii_internal::mth::approx_equal(a.x(), b.x()) &&
        ::kawaii_internal::mth::approx_equal(a.y(), b.y()) &&
        ::kawaii_internal::mth::approx_equal(a.z(), b.z()) &&
        ::kawaii_internal::mth::approx_equal(a.w(), b.w());
}
template <arithmetic T, arithmetic U, arithmetic E>
constexpr bool approx_equal(const quat_t<T>& a, const quat_t<U>& b, E eps) noexcept
{
    return ::kawaii_internal::mth::approx_equal(a.x(), b.x(), eps) &&
        ::kawaii_internal::mth::approx_equal(a.y(), b.y(), eps) &&
        ::kawaii_internal::mth::approx_equal(a.z(), b.z(), eps) &&
        ::kawaii_internal::mth::approx_equal(a.w(), b.w(), eps);
}

// MARK: look_rotation
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto look_rotation(
    const vec_t<T, 3>& forward, const vec_t<T, 3>& up,
    handedness_t hand = handedness_right
) noexcept
{
    using F = math_detail::promote_t<T>;
    const vec_t<F, 3> f = normalize(vec_t<F, 3> { static_cast<F>(forward[0]), static_cast<F>(forward[1]), static_cast<F>(forward[2]) });
    const vec_t<F, 3> u0 { static_cast<F>(up[0]), static_cast<F>(up[1]), static_cast<F>(up[2]) };
    const bool rh = (hand == handedness_right);
    const vec_t<F, 3> s = rh
        ? normalize(::kawaii_internal::mth::cross(f, u0))
        : normalize(::kawaii_internal::mth::cross(u0, f));
    const vec_t<F, 3> u = rh
        ? ::kawaii_internal::mth::cross(s, f)
        : ::kawaii_internal::mth::cross(f, s);

    mat_t<F, 3, 3, Order> rot;
    for (size_t i = 0; i < 3; ++i)
    {
        rot(i, 0) = s[i];
        rot(i, 1) = u[i];
        rot(i, 2) = rh ? -f[i] : f[i];
    }
    return quat_t<T>(from_matrix(rot));
}

// MARK: axis_order
enum class axis_order_t : uint8_t
{
    xyz = 0,
    xzy,
    yxz,
    yzx,
    zxy,
    zyx,
    xyx,
    xzx,
    yxy,
    yzy,
    zxz,
    zyz
};
inline constexpr axis_order_t axis_order_xyz = axis_order_t::xyz;
inline constexpr axis_order_t axis_order_xzy = axis_order_t::xzy;
inline constexpr axis_order_t axis_order_yxz = axis_order_t::yxz;
inline constexpr axis_order_t axis_order_yzx = axis_order_t::yzx;
inline constexpr axis_order_t axis_order_zxy = axis_order_t::zxy;
inline constexpr axis_order_t axis_order_zyx = axis_order_t::zyx;
inline constexpr axis_order_t axis_order_xyx = axis_order_t::xyx;
inline constexpr axis_order_t axis_order_xzx = axis_order_t::xzx;
inline constexpr axis_order_t axis_order_yxy = axis_order_t::yxy;
inline constexpr axis_order_t axis_order_yzy = axis_order_t::yzy;
inline constexpr axis_order_t axis_order_zxz = axis_order_t::zxz;
inline constexpr axis_order_t axis_order_zyz = axis_order_t::zyz;

// MARK: euler
namespace quat_detail
{
struct axis_order_axes_t final
{
    size_t i = 0;
    size_t j = 1;
    size_t k = 2;
    int s = 1;
    bool proper = false;
};
constexpr auto axis_order_axes(axis_order_t order) noexcept
{
    switch (order)
    {
    case axis_order_t::xzy: return axis_order_axes_t { 0, 2, 1, -1, false };
    case axis_order_t::yxz: return axis_order_axes_t { 1, 0, 2, -1, false };
    case axis_order_t::yzx: return axis_order_axes_t { 1, 2, 0, 1, false };
    case axis_order_t::zxy: return axis_order_axes_t { 2, 0, 1, 1, false };
    case axis_order_t::zyx: return axis_order_axes_t { 2, 1, 0, -1, false };
    case axis_order_t::xyx: return axis_order_axes_t { 0, 1, 2, 1, true };
    case axis_order_t::xzx: return axis_order_axes_t { 0, 2, 1, -1, true };
    case axis_order_t::yxy: return axis_order_axes_t { 1, 0, 2, -1, true };
    case axis_order_t::yzy: return axis_order_axes_t { 1, 2, 0, 1, true };
    case axis_order_t::zxz: return axis_order_axes_t { 2, 0, 1, 1, true };
    case axis_order_t::zyz: return axis_order_axes_t { 2, 1, 0, -1, true };
    default: return axis_order_axes_t { 0, 1, 2, 1, false };
    }
}
}
template <arithmetic T>
constexpr auto from_euler(const vec_t<T, 3>& angles, axis_order_t order = axis_order_xyz) noexcept
{
    const quat_detail::axis_order_axes_t ax = quat_detail::axis_order_axes(order);
    const vec_t<T, 3> unit_i { ax.i == 0 ? T{ 1 } : T{ 0 }, ax.i == 1 ? T{ 1 } : T{ 0 }, ax.i == 2 ? T{ 1 } : T{ 0 } };
    const vec_t<T, 3> unit_j { ax.j == 0 ? T{ 1 } : T{ 0 }, ax.j == 1 ? T{ 1 } : T{ 0 }, ax.j == 2 ? T{ 1 } : T{ 0 } };
    const vec_t<T, 3> unit_k { ax.k == 0 ? T{ 1 } : T{ 0 }, ax.k == 1 ? T{ 1 } : T{ 0 }, ax.k == 2 ? T{ 1 } : T{ 0 } };

    if (!ax.proper)
        return multiply(
            axis_angle(unit_i, angles[ax.i]),
            multiply(axis_angle(unit_j, angles[ax.j]), axis_angle(unit_k, angles[ax.k]))
        );
    return multiply(
        axis_angle(unit_i, angles[0]),
        multiply(axis_angle(unit_j, angles[1]), axis_angle(unit_i, angles[2]))
    );
}
template <arithmetic T>
constexpr auto to_euler(const quat_t<T>& q, axis_order_t order = axis_order_xyz) noexcept
{
    using F = math_detail::promote_t<T>;
    const mat_t<F, 3, 3, storage_order_col_major> m = mat_detail::mat_cast<F>(to_matrix3(q));
    const F eps = static_cast<F>(1e-6);

    const quat_detail::axis_order_axes_t ax = quat_detail::axis_order_axes(order);
    const size_t i = ax.i;
    const size_t j = ax.j;
    const size_t k = ax.k;
    const F sf = static_cast<F>(ax.s);

    F a = F{ 0 };
    F b = F{ 0 };
    F c = F{ 0 };
    if (!ax.proper)
    {
        const F sb = sf * m(i, k);
        const F cb = ::kawaii_internal::mth::sqrt(F{ 1 } - sb * sb);
        b = ::kawaii_internal::mth::atan2(sb, cb);
        if (cb > eps)
        {
            a = ::kawaii_internal::mth::atan2(-sf * m(j, k), m(k, k));
            c = ::kawaii_internal::mth::atan2(-sf * m(i, j), m(i, i));
        }
        else
        {
            a = ::kawaii_internal::mth::atan2(sf * m(k, j), m(j, j));
        }
    }
    else
    {
        const F cb = m(i, i);
        const F sb = ::kawaii_internal::mth::sqrt(F{ 1 } - cb * cb);
        b = ::kawaii_internal::mth::atan2(sb, cb);
        if (sb > eps)
        {
            a = ::kawaii_internal::mth::atan2(m(j, i), -sf * m(k, i));
            c = ::kawaii_internal::mth::atan2(m(i, j), sf * m(i, k));
        }
        else
        {
            a = ::kawaii_internal::mth::atan2(m(k, j), m(k, k));
        }
    }

    vec_t<T, 3> out { T{ 0 }, T{ 0 }, T{ 0 } };
    if (!ax.proper)
    {
        out[i] = math_detail::make_num<T>(a);
        out[j] = math_detail::make_num<T>(b);
        out[k] = math_detail::make_num<T>(c);
    }
    else
    {
        out[0] = math_detail::make_num<T>(a);
        out[1] = math_detail::make_num<T>(b);
        out[2] = math_detail::make_num<T>(c);
    }
    return out;
}

// MARK: swing_twist
template <arithmetic T>
constexpr void swing_twist(
    const quat_t<T>& q,
    const vec_t<T, 3>& axis,
    quat_t<T>* swing,
    quat_t<T>* twist
) noexcept
{
    using F = math_detail::promote_t<T>;
    const vec_t<F, 3> n = normalize(vec_t<F, 3> { static_cast<F>(axis[0]), static_cast<F>(axis[1]), static_cast<F>(axis[2]) });
    const F d = static_cast<F>(q.x()) * n[0] + static_cast<F>(q.y()) * n[1] + static_cast<F>(q.z()) * n[2];

    quat_t<T> tw {
        math_detail::make_num<T>(n[0] * d),
        math_detail::make_num<T>(n[1] * d),
        math_detail::make_num<T>(n[2] * d),
        q.w()
    };
    const F len = static_cast<F>(::kawaii_internal::mth::norm(tw));
    tw = (len > F{ 0 })
        ? quat_t<T> {
            math_detail::make_num<T>(static_cast<F>(tw.x()) / len),
            math_detail::make_num<T>(static_cast<F>(tw.y()) / len),
            math_detail::make_num<T>(static_cast<F>(tw.z()) / len),
            math_detail::make_num<T>(static_cast<F>(tw.w()) / len)
        }
        : quat_t<T>::identity();

    if (twist != nullptr) *twist = tw;
    if (swing != nullptr) *swing = multiply(q, inverse(tw));
}

// MARK: decompose / compose
namespace quat_detail
{
template <typename P>
struct non_deduced final
{
    using type = P;
};
template <typename P>
using non_deduced_t = typename non_deduced<P>::type;
}
template <arithmetic T, storage_order_t Order>
constexpr void decompose(
    const mat_t<T, 4, 4, Order>& m,
    quat_detail::non_deduced_t<vec4_t<T>>* perspective = nullptr,
    quat_detail::non_deduced_t<vec3_t<T>>* translation = nullptr,
    quat_detail::non_deduced_t<quat_t<T>>* rotation = nullptr,
    quat_detail::non_deduced_t<vec3_t<T>>* skew = nullptr,
    quat_detail::non_deduced_t<vec3_t<T>>* scaling = nullptr
) noexcept
{
    using F = math_detail::promote_t<T>;

    const F w = static_cast<F>(m(3, 3));
    if (w == F{ 0 })
    {
        assert(false && "decompose: m(3, 3) must be non-zero");
        return;
    }

    F e[16] {};
    for (size_t r = 0; r < 4; ++r)
        for (size_t c = 0; c < 4; ++c)
            e[r * 4 + c] = static_cast<F>(m(r, c)) / w;

    mat_t<F, 3, 3, storage_order_col_major> u;
    for (size_t r = 0; r < 3; ++r)
        for (size_t c = 0; c < 3; ++c)
            u(r, c) = e[r * 4 + c];

    vec_t<F, 3> r0 { e[0], e[1], e[2] };
    vec_t<F, 3> r1 { e[4], e[5], e[6] };
    vec_t<F, 3> r2 { e[8], e[9], e[10] };

    F sx = ::kawaii_internal::mth::norm(r0);
    r0 = r0 / sx;
    F kxy = ::kawaii_internal::mth::dot(r0, r1);
    r1 = r1 - r0 * kxy;
    F sy = ::kawaii_internal::mth::norm(r1);
    r1 = r1 / sy;
    kxy = kxy / sy;
    F kxz = ::kawaii_internal::mth::dot(r0, r2);
    r2 = r2 - r0 * kxz;
    F kyz = ::kawaii_internal::mth::dot(r1, r2);
    r2 = r2 - r1 * kyz;
    F sz = ::kawaii_internal::mth::norm(r2);
    r2 = r2 / sz;
    kxz = kxz / sz;
    kyz = kyz / sz;

    if (::kawaii_internal::mth::dot(r0, ::kawaii_internal::mth::cross(r1, r2)) < F{ 0 })
    {
        sx = -sx;
        sy = -sy;
        sz = -sz;
        r0 = -r0;
        r1 = -r1;
        r2 = -r2;
    }

    const vec_t<F, 3> trans { e[3], e[7], e[11] };

    if (perspective != nullptr)
    {
        vec_t<F, 3> p { F{ 0 }, F{ 0 }, F{ 0 } };
        const vec_t<F, 3> q { e[12], e[13], e[14] };
        if (q[0] != F{ 0 } || q[1] != F{ 0 } || q[2] != F{ 0 })
            p = multiply(::kawaii_internal::mth::transpose(::kawaii_internal::mth::inverse(u)), q);
        *perspective = vec_t<T, 4> {
            math_detail::make_num<T>(p[0]),
            math_detail::make_num<T>(p[1]),
            math_detail::make_num<T>(p[2]),
            math_detail::make_num<T>(F{ 1 } - ::kawaii_internal::mth::dot(p, trans))
        };
    }
    if (translation != nullptr)
        *translation = vec_t<T, 3> {
            math_detail::make_num<T>(trans[0]),
            math_detail::make_num<T>(trans[1]),
            math_detail::make_num<T>(trans[2])
        };
    if (rotation != nullptr)
    {
        mat_t<F, 3, 3, storage_order_col_major> rot;
        for (size_t j = 0; j < 3; ++j)
        {
            rot(0, j) = r0[j];
            rot(1, j) = r1[j];
            rot(2, j) = r2[j];
        }
        *rotation = quat_t<T>(from_matrix(rot));
    }
    if (skew != nullptr)
        *skew = vec_t<T, 3> {
            math_detail::make_num<T>(kyz),
            math_detail::make_num<T>(kxz),
            math_detail::make_num<T>(kxy)
        };
    if (scaling != nullptr)
        *scaling = vec_t<T, 3> {
            math_detail::make_num<T>(sx),
            math_detail::make_num<T>(sy),
            math_detail::make_num<T>(sz)
        };
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto compose(
    const vec4_t<T>& perspective,
    const vec3_t<T>& translation,
    const quat_t<T>& rotation,
    const vec3_t<T>& skew,
    const vec3_t<T>& scaling
) noexcept
{
    using F = math_detail::promote_t<T>;

    const vec_t<F, 3> p {
        static_cast<F>(perspective[0]), static_cast<F>(perspective[1]), static_cast<F>(perspective[2])
    };
    const vec_t<F, 3> t {
        static_cast<F>(translation[0]), static_cast<F>(translation[1]), static_cast<F>(translation[2])
    };
    const vec_t<F, 3> s {
        static_cast<F>(scaling[0]), static_cast<F>(scaling[1]), static_cast<F>(scaling[2])
    };
    const vec_t<F, 3> k {
        static_cast<F>(skew[0]), static_cast<F>(skew[1]), static_cast<F>(skew[2])
    };
    const F pw = static_cast<F>(perspective[3]);

    mat_t<F, 3, 3, storage_order_col_major> lower;
    lower(0, 0) = F{ 1 };
    lower(1, 1) = F{ 1 };
    lower(2, 2) = F{ 1 };
    lower(1, 0) = k[2];
    lower(2, 0) = k[1];
    lower(2, 1) = k[0];

    mat_t<F, 3, 3, storage_order_col_major> diag;
    diag(0, 0) = s[0];
    diag(1, 1) = s[1];
    diag(2, 2) = s[2];

    const quat_t<T>& q = rotation;
    const mat_t<F, 3, 3, storage_order_col_major> rot = mat_detail::mat_cast<F>(to_matrix3(q));
    const mat_t<F, 3, 3, storage_order_col_major> u = multiply(multiply(diag, lower), rot);

    mat_t<T, 4, 4, Order> m;
    for (size_t r = 0; r < 3; ++r)
        for (size_t c = 0; c < 3; ++c)
            m(r, c) = math_detail::make_num<T>(u(r, c));
    for (size_t r = 0; r < 3; ++r)
        m(r, 3) = math_detail::make_num<T>(t[r]);
    for (size_t c = 0; c < 3; ++c)
    {
        F acc = F{ 0 };
        for (size_t r = 0; r < 3; ++r)
            acc += p[r] * u(r, c);
        m(3, c) = math_detail::make_num<T>(acc);
    }
    m(3, 3) = math_detail::make_num<T>(::kawaii_internal::mth::dot(p, t) + pw);
    return m;
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto compose(
    const vec3_t<T>& translation,
    const quat_t<T>& rotation,
    const vec3_t<T>& scaling
) noexcept
{
    return compose<T, Order>(
        vec4_t<T> { T{ 0 }, T{ 0 }, T{ 0 }, T{ 1 } },
        translation,
        rotation,
        vec3_t<T> { T{ 0 }, T{ 0 }, T{ 0 } },
        scaling
    );
}
}
namespace kawaii::mth
{
template <arithmetic T>
using quat = ::kawaii_internal::mth::quat_t<T>;
using ::kawaii_internal::mth::quat_t;
using ::kawaii_internal::mth::conjugate;
using ::kawaii_internal::mth::norm_sq;
using ::kawaii_internal::mth::norm;
using ::kawaii_internal::mth::normalize;
using ::kawaii_internal::mth::inverse;
using ::kawaii_internal::mth::dot;
using ::kawaii_internal::mth::multiply;
using ::kawaii_internal::mth::rotate;
using ::kawaii_internal::mth::axis_angle;
using ::kawaii_internal::mth::from_matrix;
using ::kawaii_internal::mth::to_matrix3;
using ::kawaii_internal::mth::to_matrix4;
using ::kawaii_internal::mth::rotation;
using ::kawaii_internal::mth::angle;
using ::kawaii_internal::mth::axis;
using ::kawaii_internal::mth::nlerp;
using ::kawaii_internal::mth::slerp;
using ::kawaii_internal::mth::approx_equal;
using ::kawaii_internal::mth::look_rotation;
using axis_order = ::kawaii_internal::mth::axis_order_t;
using ::kawaii_internal::mth::axis_order_t;
using ::kawaii_internal::mth::axis_order_xyz;
using ::kawaii_internal::mth::axis_order_xzy;
using ::kawaii_internal::mth::axis_order_yxz;
using ::kawaii_internal::mth::axis_order_yzx;
using ::kawaii_internal::mth::axis_order_zxy;
using ::kawaii_internal::mth::axis_order_zyx;
using ::kawaii_internal::mth::axis_order_xyx;
using ::kawaii_internal::mth::axis_order_xzx;
using ::kawaii_internal::mth::axis_order_yxy;
using ::kawaii_internal::mth::axis_order_yzy;
using ::kawaii_internal::mth::axis_order_zxz;
using ::kawaii_internal::mth::axis_order_zyz;
using ::kawaii_internal::mth::from_euler;
using ::kawaii_internal::mth::to_euler;
using ::kawaii_internal::mth::swing_twist;
using ::kawaii_internal::mth::to_euler;
using ::kawaii_internal::mth::decompose;
using ::kawaii_internal::mth::compose;
}
