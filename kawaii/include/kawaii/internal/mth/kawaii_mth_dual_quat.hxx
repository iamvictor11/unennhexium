// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/mth/kawaii_mth_quat.hxx"
#include "kawaii/internal/mth/kawaii_mth_vec.hxx"

namespace kawaii_internal::mth
{
// MARK: dual_quat_t
template <arithmetic T>
struct dual_quat_t final
{
public:
    quat_t<T> real;
    quat_t<T> dual;
public:
    constexpr dual_quat_t() : real(quat_t<T>::identity()), dual(T{ 0 }, T{ 0 }, T{ 0 }, T{ 0 }) {}
    constexpr dual_quat_t(const quat_t<T>& r, const quat_t<T>& d) : real(r), dual(d) {}
    template <arithmetic U>
    explicit constexpr dual_quat_t(const dual_quat_t<U>& other) :
        real(quat_t<T>(other.real)), dual(quat_t<T>(other.dual)) {}
public:
    static constexpr auto identity() -> dual_quat_t
    {
        return dual_quat_t{ quat_t<T>::identity(), quat_t<T>{ T{ 0 }, T{ 0 }, T{ 0 }, T{ 0 } } };
    }
public:
    constexpr friend bool operator==(const dual_quat_t& a, const dual_quat_t& b) { return a.real == b.real && a.dual == b.dual; }
    constexpr friend bool operator!=(const dual_quat_t& a, const dual_quat_t& b) { return !(a == b); }
public:
    constexpr friend dual_quat_t operator+(const dual_quat_t& a, const dual_quat_t& b)
    {
        return dual_quat_t{ a.real + b.real, a.dual + b.dual };
    }
    constexpr friend dual_quat_t operator-(const dual_quat_t& a, const dual_quat_t& b)
    {
        return dual_quat_t{ a.real - b.real, a.dual - b.dual };
    }
    constexpr friend dual_quat_t operator*(const dual_quat_t& a, const dual_quat_t& b)
    {
        return dual_quat_t{ a.real * b.real, a.dual * b.dual };
    }
    constexpr friend dual_quat_t operator/(const dual_quat_t& a, const dual_quat_t& b)
    {
        return dual_quat_t{ a.real / b.real, a.dual / b.dual };
    }
    constexpr friend dual_quat_t operator+(const dual_quat_t& a, T s)
    {
        return dual_quat_t{ a.real + s, a.dual + s };
    }
    constexpr friend dual_quat_t operator+(T s, const dual_quat_t& a) { return a + s; }
    constexpr friend dual_quat_t operator-(const dual_quat_t& a, T s)
    {
        return dual_quat_t{ a.real - s, a.dual - s };
    }
    constexpr friend dual_quat_t operator-(T s, const dual_quat_t& a)
    {
        return dual_quat_t{ s - a.real, s - a.dual };
    }
    constexpr friend dual_quat_t operator*(const dual_quat_t& a, T s)
    {
        return dual_quat_t{ a.real * s, a.dual * s };
    }
    constexpr friend dual_quat_t operator*(T s, const dual_quat_t& a) { return a * s; }
    constexpr friend dual_quat_t operator/(const dual_quat_t& a, T s)
    {
        return dual_quat_t{ a.real / s, a.dual / s };
    }
    constexpr friend dual_quat_t operator/(T s, const dual_quat_t& a)
    {
        return dual_quat_t{ s / a.real, s / a.dual };
    }
    constexpr friend dual_quat_t operator-(const dual_quat_t& a)
    {
        return dual_quat_t{ -a.real, -a.dual };
    }
    constexpr friend dual_quat_t operator+(const dual_quat_t& a) { return a; }
    constexpr dual_quat_t& operator+=(const dual_quat_t& other)
    {
        real += other.real;
        dual += other.dual;
        return *this;
    }
    constexpr dual_quat_t& operator-=(const dual_quat_t& other)
    {
        real -= other.real;
        dual -= other.dual;
        return *this;
    }
    constexpr dual_quat_t& operator*=(const dual_quat_t& other)
    {
        real *= other.real;
        dual *= other.dual;
        return *this;
    }
    constexpr dual_quat_t& operator/=(const dual_quat_t& other)
    {
        real /= other.real;
        dual /= other.dual;
        return *this;
    }
    constexpr dual_quat_t& operator+=(T s)
    {
        real += s;
        dual += s;
        return *this;
    }
    constexpr dual_quat_t& operator-=(T s)
    {
        real -= s;
        dual -= s;
        return *this;
    }
    constexpr dual_quat_t& operator*=(T s)
    {
        real *= s;
        dual *= s;
        return *this;
    }
    constexpr dual_quat_t& operator/=(T s)
    {
        real /= s;
        dual /= s;
        return *this;
    }
};

// MARK: detail
namespace dual_quat_detail
{
template <arithmetic T, arithmetic U>
constexpr auto quat_cast(const quat_t<U>& q) noexcept -> quat_t<T>
{
    return quat_t<T>{
        math_detail::make_num<T>(q.x()),
        math_detail::make_num<T>(q.y()),
        math_detail::make_num<T>(q.z()),
        math_detail::make_num<T>(q.w())
    };
}
template <arithmetic T, arithmetic S>
constexpr auto scale_quat(const quat_t<T>& q, S s) noexcept -> quat_t<T>
{
    using F = math_detail::promote_t<T>;
    const F k = static_cast<F>(s);
    return quat_t<T>{
        math_detail::make_num<T>(static_cast<F>(q.x()) * k),
        math_detail::make_num<T>(static_cast<F>(q.y()) * k),
        math_detail::make_num<T>(static_cast<F>(q.z()) * k),
        math_detail::make_num<T>(static_cast<F>(q.w()) * k)
    };
}
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto lerp_quat(const quat_t<T>& a, const quat_t<U>& b, V s) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using F = math_detail::promote_t<R>;
    const F t = static_cast<F>(s);
    return quat_t<R>{
        math_detail::make_num<R>(static_cast<F>(a.x()) + (static_cast<F>(b.x()) - static_cast<F>(a.x())) * t),
        math_detail::make_num<R>(static_cast<F>(a.y()) + (static_cast<F>(b.y()) - static_cast<F>(a.y())) * t),
        math_detail::make_num<R>(static_cast<F>(a.z()) + (static_cast<F>(b.z()) - static_cast<F>(a.z())) * t),
        math_detail::make_num<R>(static_cast<F>(a.w()) + (static_cast<F>(b.w()) - static_cast<F>(a.w())) * t)
    };
}
template <arithmetic T>
constexpr auto exp_quat(const quat_t<T>& q) noexcept -> quat_t<T>
{
    using F = math_detail::promote_t<T>;
    const F x = static_cast<F>(q.x());
    const F y = static_cast<F>(q.y());
    const F z = static_cast<F>(q.z());
    const F w = static_cast<F>(q.w());
    const F len = ::kawaii_internal::mth::sqrt(x * x + y * y + z * z);
    const F ew = ::kawaii_internal::mth::exp(w);
    F s = ew;
    F c = ew;
    if (len > F{ 0 })
    {
        s = ew * ::kawaii_internal::mth::sin(len) / len;
        c = ew * ::kawaii_internal::mth::cos(len);
    }
    return quat_t<T>{
        math_detail::make_num<T>(x * s),
        math_detail::make_num<T>(y * s),
        math_detail::make_num<T>(z * s),
        math_detail::make_num<T>(c)
    };
}
}

// MARK: from / to
template <arithmetic T, arithmetic U>
constexpr auto from_rotation_translation(
    const quat_t<T>& rotation, const vec_t<U, 3>& translation
) noexcept
{
    using R = math_detail::unify_t<T, U>;
    const quat_t<R> r = dual_quat_detail::quat_cast<R>(rotation);
    const quat_t<R> t {
        math_detail::make_num<R>(translation[0]),
        math_detail::make_num<R>(translation[1]),
        math_detail::make_num<R>(translation[2]),
        R{ 0 }
    };
    return dual_quat_t<R>{ r, ::kawaii_internal::mth::multiply(t, r) * R{ 0.5 } };
}
template <arithmetic T>
constexpr auto to_rotation(const dual_quat_t<T>& dq) noexcept
{
    return ::kawaii_internal::mth::normalize(dq.real);
}
template <arithmetic T>
constexpr auto to_translation(const dual_quat_t<T>& dq) noexcept
{
    using F = math_detail::promote_t<T>;
    const quat_t<T> t = ::kawaii_internal::mth::multiply(dq.dual, ::kawaii_internal::mth::conjugate(dq.real));
    const F n2 = static_cast<F>(::kawaii_internal::mth::norm_sq(dq.real));
    const F k = (n2 > F{ 0 }) ? F{ 2 } / n2 : F{ 0 };
    return vec_t<T, 3>{
        math_detail::make_num<T>(static_cast<F>(t.x()) * k),
        math_detail::make_num<T>(static_cast<F>(t.y()) * k),
        math_detail::make_num<T>(static_cast<F>(t.z()) * k)
    };
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto to_matrix4(const dual_quat_t<T>& dq) noexcept
{
    const quat_t<T> r = ::kawaii_internal::mth::normalize(dq.real);
    const vec_t<T, 3> t = ::kawaii_internal::mth::to_translation(dq);
    const mat_t<T, 3, 3, Order> rot = ::kawaii_internal::mth::to_matrix3<T, Order>(r);

    mat_t<T, 4, 4, Order> m;
    for (size_t i = 0; i < 3; ++i)
        for (size_t j = 0; j < 3; ++j)
            m(i, j) = rot(i, j);
    m(0, 3) = t[0];
    m(1, 3) = t[1];
    m(2, 3) = t[2];
    m(3, 3) = T{ 1 };
    return m;
}
template <arithmetic T, storage_order_t Order>
constexpr auto from_matrix4(const mat_t<T, 4, 4, Order>& m) noexcept
{
    return ::kawaii_internal::mth::from_rotation_translation(
        ::kawaii_internal::mth::from_matrix(m),
        vec_t<T, 3>{ m(0, 3), m(1, 3), m(2, 3) }
    );
}

// MARK: multiply
template <arithmetic T, arithmetic U>
constexpr auto multiply(const dual_quat_t<T>& a, const dual_quat_t<U>& b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    const quat_t<R> ar = dual_quat_detail::quat_cast<R>(a.real);
    const quat_t<R> ad = dual_quat_detail::quat_cast<R>(a.dual);
    const quat_t<R> br = dual_quat_detail::quat_cast<R>(b.real);
    const quat_t<R> bd = dual_quat_detail::quat_cast<R>(b.dual);
    return dual_quat_t<R>{
        ::kawaii_internal::mth::multiply(ar, br),
        ::kawaii_internal::mth::multiply(ar, bd) + ::kawaii_internal::mth::multiply(ad, br)
    };
}

// MARK: conjugate / inverse / normalize
template <arithmetic T>
constexpr auto conjugate(const dual_quat_t<T>& dq) noexcept
{
    return dual_quat_t<T>{
        ::kawaii_internal::mth::conjugate(dq.real),
        ::kawaii_internal::mth::conjugate(dq.dual)
    };
}
template <arithmetic T>
constexpr auto inverse(const dual_quat_t<T>& dq) noexcept
{
    using F = math_detail::promote_t<T>;
    const F n2 = static_cast<F>(::kawaii_internal::mth::norm_sq(dq.real));
    const F k = (n2 > F{ 0 }) ? F{ 1 } / n2 : F{ 0 };
    return dual_quat_t<T>{
        dual_quat_detail::scale_quat(::kawaii_internal::mth::conjugate(dq.real), k),
        dual_quat_detail::scale_quat(::kawaii_internal::mth::conjugate(dq.dual), k)
    };
}
template <arithmetic T>
constexpr auto normalize(const dual_quat_t<T>& dq) noexcept
{
    using F = math_detail::promote_t<T>;
    const F n = static_cast<F>(::kawaii_internal::mth::norm(dq.real));
    if (!(n > F{ 0 }))
        return dual_quat_t<T>::identity();

    const quat_t<T> r = ::kawaii_internal::mth::normalize(dq.real);
    const quat_t<T> d = dual_quat_detail::scale_quat(dq.dual, F{ 1 } / n);
    const F c = static_cast<F>(::kawaii_internal::mth::dot(r, d));
    return dual_quat_t<T>{
        r,
        quat_t<T>{
            math_detail::make_num<T>(static_cast<F>(d.x()) - static_cast<F>(r.x()) * c),
            math_detail::make_num<T>(static_cast<F>(d.y()) - static_cast<F>(r.y()) * c),
            math_detail::make_num<T>(static_cast<F>(d.z()) - static_cast<F>(r.z()) * c),
            math_detail::make_num<T>(static_cast<F>(d.w()) - static_cast<F>(r.w()) * c)
        }
    };
}

// MARK: dot / approx_equal
template <arithmetic T, arithmetic U>
constexpr auto dot(const dual_quat_t<T>& a, const dual_quat_t<U>& b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F acc = static_cast<F>(::kawaii_internal::mth::dot(a.real, b.real)) +
        static_cast<F>(::kawaii_internal::mth::dot(a.dual, b.dual));
    return math_detail::make_num<R>(acc);
}
template <arithmetic T, arithmetic U>
constexpr bool approx_equal(const dual_quat_t<T>& a, const dual_quat_t<U>& b) noexcept
{
    return ::kawaii_internal::mth::approx_equal(a.real, b.real) &&
        ::kawaii_internal::mth::approx_equal(a.dual, b.dual);
}
template <arithmetic T, arithmetic U, arithmetic E>
constexpr bool approx_equal(const dual_quat_t<T>& a, const dual_quat_t<U>& b, E eps) noexcept
{
    return ::kawaii_internal::mth::approx_equal(a.real, b.real, eps) &&
        ::kawaii_internal::mth::approx_equal(a.dual, b.dual, eps);
}

// MARK: rotate
template <arithmetic T, arithmetic U>
constexpr auto rotate(const dual_quat_t<T>& dq, const vec_t<U, 3>& point) noexcept
{
    using R = math_detail::unify_t<T, U>;
    const vec_t<R, 3> rotated = ::kawaii_internal::mth::rotate(dq.real, point);
    const vec_t<T, 3> trans = ::kawaii_internal::mth::to_translation(dq);
    return vec_t<R, 3>{
        rotated[0] + math_detail::make_num<R>(trans[0]),
        rotated[1] + math_detail::make_num<R>(trans[1]),
        rotated[2] + math_detail::make_num<R>(trans[2])
    };
}
template <arithmetic T, arithmetic U>
constexpr auto rotate_direction(const dual_quat_t<T>& dq, const vec_t<U, 3>& direction) noexcept
{
    return ::kawaii_internal::mth::rotate(dq.real, direction);
}

// MARK: exp / log
template <arithmetic T>
constexpr auto exp(const dual_quat_t<T>& dq) noexcept
{
    const quat_t<T> r = dual_quat_detail::exp_quat(dq.real);
    return dual_quat_t<T>{ r, ::kawaii_internal::mth::multiply(dq.dual, r) };
}
template <arithmetic T>
constexpr auto log(const dual_quat_t<T>& dq) noexcept
{
    using F = math_detail::promote_t<T>;
    const quat_t<T> r = ::kawaii_internal::mth::normalize(dq.real);
    const F x = static_cast<F>(r.x());
    const F y = static_cast<F>(r.y());
    const F z = static_cast<F>(r.z());
    const F w = static_cast<F>(r.w());
    const F len = ::kawaii_internal::mth::sqrt(x * x + y * y + z * z);
    const F k = (len > F{ 0 }) ? ::kawaii_internal::mth::atan2(len, w) / len : F{ 0 };
    const vec_t<T, 3> trans = ::kawaii_internal::mth::to_translation(dq);
    return dual_quat_t<T>{
        quat_t<T>{
            math_detail::make_num<T>(x * k),
            math_detail::make_num<T>(y * k),
            math_detail::make_num<T>(z * k),
            T{ 0 }
        },
        quat_t<T>{
            math_detail::make_num<T>(static_cast<F>(trans[0]) * F{ 0.5 }),
            math_detail::make_num<T>(static_cast<F>(trans[1]) * F{ 0.5 }),
            math_detail::make_num<T>(static_cast<F>(trans[2]) * F{ 0.5 }),
            T{ 0 }
        }
    };
}

// MARK: nlerp / sclerp
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto nlerp(const dual_quat_t<T>& a, const dual_quat_t<U>& b, V t) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    dual_quat_t<R> qa{
        dual_quat_detail::quat_cast<R>(a.real),
        dual_quat_detail::quat_cast<R>(a.dual)
    };
    dual_quat_t<R> qb{
        dual_quat_detail::quat_cast<R>(b.real),
        dual_quat_detail::quat_cast<R>(b.dual)
    };
    if (::kawaii_internal::mth::dot(qa, qb) < R{ 0 })
        qb = dual_quat_t<R>{ -qb.real, -qb.dual };

    return ::kawaii_internal::mth::normalize(dual_quat_t<R>{
        dual_quat_detail::lerp_quat(qa.real, qb.real, t),
        dual_quat_detail::lerp_quat(qa.dual, qb.dual, t)
    });
}
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto sclerp(const dual_quat_t<T>& a, const dual_quat_t<U>& b, V t) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using F = math_detail::promote_t<R>;
    const dual_quat_t<R> qa{
        dual_quat_detail::quat_cast<R>(a.real),
        dual_quat_detail::quat_cast<R>(a.dual)
    };
    const dual_quat_t<R> qb{
        dual_quat_detail::quat_cast<R>(b.real),
        dual_quat_detail::quat_cast<R>(b.dual)
    };
    const F s = static_cast<F>(t);
    if (s == F{ 0 }) return qa;
    if (s == F{ 1 }) return qb;

    const dual_quat_t<R> delta = ::kawaii_internal::mth::multiply(::kawaii_internal::mth::inverse(qa), qb);
    const dual_quat_t<R> tangent = ::kawaii_internal::mth::log(delta) * math_detail::make_num<R>(s);
    return ::kawaii_internal::mth::multiply(qa, ::kawaii_internal::mth::exp(tangent));
}
}
namespace kawaii::mth
{
template <arithmetic T>
using dual_quat = ::kawaii_internal::mth::dual_quat_t<T>;
using ::kawaii_internal::mth::from_rotation_translation;
using ::kawaii_internal::mth::to_rotation;
using ::kawaii_internal::mth::to_translation;
using ::kawaii_internal::mth::to_matrix4;
using ::kawaii_internal::mth::from_matrix4;
using ::kawaii_internal::mth::multiply;
using ::kawaii_internal::mth::conjugate;
using ::kawaii_internal::mth::inverse;
using ::kawaii_internal::mth::normalize;
using ::kawaii_internal::mth::dot;
using ::kawaii_internal::mth::approx_equal;
using ::kawaii_internal::mth::rotate;
using ::kawaii_internal::mth::rotate_direction;
using ::kawaii_internal::mth::exp;
using ::kawaii_internal::mth::log;
using ::kawaii_internal::mth::nlerp;
using ::kawaii_internal::mth::sclerp;
}
