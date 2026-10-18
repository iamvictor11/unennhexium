// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/mth/kawaii_mth_vec.hxx"


namespace kawaii_internal::mth
{
// MARK: quat_t
template <arithmetic T>
struct quat_t final
{
private:
    vec_t<T, 4> m_data;
public:
    constexpr quat_t() : m_data(T(0), T(0), T(0), T(1)) {}
    constexpr quat_t(T x, T y, T z, T w) : m_data(x, y, z, w) {}
    explicit constexpr quat_t(const vec_t<T, 3>& v, T s) : m_data(v[0], v[1], v[2], s) {}
public:
    constexpr auto operator[](size_t i) -> T& { return m_data[i]; }
    constexpr auto operator[](size_t i) const -> const T& { return m_data[i]; }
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
    template <size_t... Idxs>
    constexpr auto swizzle() -> typename vec_t<T, 4>::template swizzle_ref_t<Idxs...>
    {
        return m_data.template swizzle<Idxs...>();
    }
    template <size_t... Idxs>
    constexpr auto swizzle() const -> typename vec_t<T, 4>::template const_swizzle_ref_t<Idxs...>
    {
        return m_data.template swizzle<Idxs...>();
    }
public:
    constexpr auto xy() -> typename vec_t<T, 4>::template swizzle_ref_t<0, 1> { return m_data.template swizzle<0, 1>(); }
    constexpr auto xy() const -> typename vec_t<T, 4>::template const_swizzle_ref_t<0, 1> { return m_data.template swizzle<0, 1>(); }
    constexpr auto xyz() -> typename vec_t<T, 4>::template swizzle_ref_t<0, 1, 2> { return m_data.template swizzle<0, 1, 2>(); }
    constexpr auto xyz() const -> typename vec_t<T, 4>::template const_swizzle_ref_t<0, 1, 2> { return m_data.template swizzle<0, 1, 2>(); }
    constexpr auto xyzw() -> typename vec_t<T, 4>::template swizzle_ref_t<0, 1, 2, 3> { return m_data.template swizzle<0, 1, 2, 3>(); }
    constexpr auto xyzw() const -> typename vec_t<T, 4>::template const_swizzle_ref_t<0, 1, 2, 3> { return m_data.template swizzle<0, 1, 2, 3>(); }
public:
    static constexpr auto identity() -> quat_t { return {}; }
public:
    constexpr friend bool operator==(const quat_t& a, const quat_t& b)
    {
        return a.m_data == b.m_data;
    }
    constexpr friend bool operator!=(const quat_t& a, const quat_t& b) { return !(a == b); }
public:
    constexpr friend quat_t operator+(const quat_t& a, const quat_t& b)
    {
        return quat_t{a.x() + b.x(), a.y() + b.y(), a.z() + b.z(), a.w() + b.w()};
    }
    constexpr friend quat_t operator-(const quat_t& a, const quat_t& b)
    {
        return quat_t{a.x() - b.x(), a.y() - b.y(), a.z() - b.z(), a.w() - b.w()};
    }
    constexpr friend quat_t operator*(const quat_t& a, const quat_t& b)
    {
        return quat_t{
            a.w()*b.x() + a.x()*b.w() + a.y()*b.z() - a.z()*b.y(),
            a.w()*b.y() - a.x()*b.z() + a.y()*b.w() + a.z()*b.x(),
            a.w()*b.z() + a.x()*b.y() - a.y()*b.x() + a.z()*b.w(),
            a.w()*b.w() - a.x()*b.x() - a.y()*b.y() - a.z()*b.z()
        };
    }
    constexpr friend quat_t operator*(const quat_t& a, T s)
    {
        return quat_t{a.x() * s, a.y() * s, a.z() * s, a.w() * s};
    }
    constexpr friend quat_t operator*(T s, const quat_t& a) { return a * s; }
    constexpr friend quat_t operator/(const quat_t& a, T s)
    {
        return quat_t{a.x() / s, a.y() / s, a.z() / s, a.w() / s};
    }
    constexpr friend quat_t operator-(const quat_t& a)
    {
        return quat_t{-a.x(), -a.y(), -a.z(), -a.w()};
    }
    constexpr friend quat_t operator+(const quat_t& a) { return a; }
    constexpr quat_t& operator+=(const quat_t& other)
    {
        x() += other.x(); y() += other.y(); z() += other.z(); w() += other.w();
        return *this;
    }
    constexpr quat_t& operator-=(const quat_t& other)
    {
        x() -= other.x(); y() -= other.y(); z() -= other.z(); w() -= other.w();
        return *this;
    }
    constexpr quat_t& operator*=(const quat_t& other)
    {
        *this = *this * other;
        return *this;
    }
    constexpr quat_t& operator*=(T s)
    {
        x() *= s; y() *= s; z() *= s; w() *= s;
        return *this;
    }
    constexpr quat_t& operator/=(T s)
    {
        x() /= s; y() /= s; z() /= s; w() /= s;
        return *this;
    }
};
}
namespace kawaii::mth
{
template <arithmetic T>
using quat = ::kawaii_internal::mth::quat_t<T>;
}