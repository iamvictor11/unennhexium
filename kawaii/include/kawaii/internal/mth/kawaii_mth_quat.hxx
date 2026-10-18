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
    T x, y, z, w;
    constexpr quat_t() : x(T(0)), y(T(0)), z(T(0)), w(T(1)) {}
    constexpr quat_t(T x, T y, T z, T w) : x(x), y(y), z(z), w(w) {}
    explicit constexpr quat_t(const vec_t<T, 3>& v, T s) : x(v[0]), y(v[1]), z(v[2]), w(s) {}
public:
    constexpr auto operator[](size_t i) -> T&
    {
        if (i == 0) return x;
        if (i == 1) return y;
        if (i == 2) return z;
        return w;
    }
    constexpr auto operator[](size_t i) const -> const T&
    {
        if (i == 0) return x;
        if (i == 1) return y;
        if (i == 2) return z;
        return w;
    }
public:
    constexpr auto data() -> T* { return &x; }
    constexpr auto data() const -> const T* { return &x; }
public:
    static constexpr auto identity() -> quat_t { return {}; }
public:
    constexpr friend bool operator==(const quat_t& a, const quat_t& b)
    {
        return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
    }
    constexpr friend bool operator!=(const quat_t& a, const quat_t& b) { return !(a == b); }
public:
    constexpr friend quat_t operator+(const quat_t& a, const quat_t& b)
    {
        return quat_t{a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
    }
    constexpr friend quat_t operator-(const quat_t& a, const quat_t& b)
    {
        return quat_t{a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
    }
    constexpr friend quat_t operator*(const quat_t& a, const quat_t& b)
    {
        return quat_t{
            a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
            a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
            a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w,
            a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z
        };
    }
    constexpr friend quat_t operator*(const quat_t& a, T s)
    {
        return quat_t{a.x * s, a.y * s, a.z * s, a.w * s};
    }
    constexpr friend quat_t operator*(T s, const quat_t& a) { return a * s; }
    constexpr friend quat_t operator/(const quat_t& a, T s)
    {
        return quat_t{a.x / s, a.y / s, a.z / s, a.w / s};
    }
    constexpr friend quat_t operator-(const quat_t& a)
    {
        return quat_t{-a.x, -a.y, -a.z, -a.w};
    }
    constexpr friend quat_t operator+(const quat_t& a) { return a; }
    constexpr quat_t& operator+=(const quat_t& other)
    {
        x += other.x; y += other.y; z += other.z; w += other.w;
        return *this;
    }
    constexpr quat_t& operator-=(const quat_t& other)
    {
        x -= other.x; y -= other.y; z -= other.z; w -= other.w;
        return *this;
    }
    constexpr quat_t& operator*=(const quat_t& other)
    {
        *this = *this * other;
        return *this;
    }
    constexpr quat_t& operator*=(T s)
    {
        x *= s; y *= s; z *= s; w *= s;
        return *this;
    }
    constexpr quat_t& operator/=(T s)
    {
        x /= s; y /= s; z /= s; w /= s;
        return *this;
    }
};
}
namespace kawaii::mth
{
template <arithmetic T>
using quat = ::kawaii_internal::mth::quat_t<T>;
}
