// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/mth/kawaii_mth_vec.hxx"

namespace kawaii_internal::mth
{
// MARK: tex_t
template <arithmetic T>
struct tex_t final
{
private:
    vec_t<T, 4> m_data;
public:
    constexpr tex_t() : m_data(T(0), T(0), T(0), T(0)) {}
    constexpr tex_t(T s, T t, T p, T q) : m_data(s, t, p, q) {}
    explicit constexpr tex_t(const vec_t<T, 3>& v, T q) : m_data(v[0], v[1], v[2], q) {}
public:
    constexpr auto operator[](size_t i) -> T& { return m_data[i]; }
    constexpr auto operator[](size_t i) const -> const T& { return m_data[i]; }
public:
    constexpr auto data() -> T* { return m_data.data(); }
    constexpr auto data() const -> const T* { return m_data.data(); }
public:
    constexpr auto s() -> T& { return m_data[0]; }
    constexpr auto s() const -> const T& { return m_data[0]; }
    constexpr auto t() -> T& { return m_data[1]; }
    constexpr auto t() const -> const T& { return m_data[1]; }
    constexpr auto p() -> T& { return m_data[2]; }
    constexpr auto p() const -> const T& { return m_data[2]; }
    constexpr auto q() -> T& { return m_data[3]; }
    constexpr auto q() const -> const T& { return m_data[3]; }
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
    constexpr auto st() -> typename vec_t<T, 4>::template swizzle_ref_t<0, 1> { return m_data.template swizzle<0, 1>(); }
    constexpr auto st() const -> typename vec_t<T, 4>::template const_swizzle_ref_t<0, 1> { return m_data.template swizzle<0, 1>(); }
    constexpr auto stp() -> typename vec_t<T, 4>::template swizzle_ref_t<0, 1, 2> { return m_data.template swizzle<0, 1, 2>(); }
    constexpr auto stp() const -> typename vec_t<T, 4>::template const_swizzle_ref_t<0, 1, 2> { return m_data.template swizzle<0, 1, 2>(); }
    constexpr auto stpq() -> typename vec_t<T, 4>::template swizzle_ref_t<0, 1, 2, 3> { return m_data.template swizzle<0, 1, 2, 3>(); }
    constexpr auto stpq() const -> typename vec_t<T, 4>::template const_swizzle_ref_t<0, 1, 2, 3> { return m_data.template swizzle<0, 1, 2, 3>(); }
public:
    static constexpr auto zero() -> tex_t { return {}; }
public:
    constexpr friend bool operator==(const tex_t& a, const tex_t& b) { return a.m_data == b.m_data; }
    constexpr friend bool operator!=(const tex_t& a, const tex_t& b) { return !(a == b); }
public:
    constexpr friend tex_t operator+(const tex_t& a, const tex_t& b)
    {
        return tex_t{a.s() + b.s(), a.t() + b.t(), a.p() + b.p(), a.q() + b.q()};
    }
    constexpr friend tex_t operator-(const tex_t& a, const tex_t& b)
    {
        return tex_t{a.s() - b.s(), a.t() - b.t(), a.p() - b.p(), a.q() - b.q()};
    }
    constexpr friend tex_t operator*(const tex_t& a, T scalar)
    {
        return tex_t{a.s() * scalar, a.t() * scalar, a.p() * scalar, a.q() * scalar};
    }
    constexpr friend tex_t operator*(T scalar, const tex_t& a) { return a * scalar; }
    constexpr friend tex_t operator/(const tex_t& a, T scalar)
    {
        return tex_t{a.s() / scalar, a.t() / scalar, a.p() / scalar, a.q() / scalar};
    }
    constexpr friend tex_t operator-(const tex_t& a)
    {
        return tex_t{-a.s(), -a.t(), -a.p(), -a.q()};
    }
    constexpr friend tex_t operator+(const tex_t& a) { return a; }
    constexpr tex_t& operator+=(const tex_t& other)
    {
        s() += other.s(); t() += other.t(); p() += other.p(); q() += other.q();
        return *this;
    }
    constexpr tex_t& operator-=(const tex_t& other)
    {
        s() -= other.s(); t() -= other.t(); p() -= other.p(); q() -= other.q();
        return *this;
    }
    constexpr tex_t& operator*=(T scalar)
    {
        s() *= scalar; t() *= scalar; p() *= scalar; q() *= scalar;
        return *this;
    }
    constexpr tex_t& operator/=(T scalar)
    {
        s() /= scalar; t() /= scalar; p() /= scalar; q() /= scalar;
        return *this;
    }
};
}
namespace kawaii::mth
{
template <arithmetic T>
using tex = ::kawaii_internal::mth::tex_t<T>;
}
