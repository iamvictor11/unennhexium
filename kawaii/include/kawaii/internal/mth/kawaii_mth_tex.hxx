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
    vec4_t<T> m_data;
public:
    constexpr tex_t() : m_data(T{0}, T{0}, T{0}, T{0}) {}
    constexpr tex_t(T s, T t, T p, T q) : m_data(s, t, p, q) {}
    explicit constexpr tex_t(const vec3_t<T>& v, T q) : m_data(v[0], v[1], v[2], q) {}
    template <arithmetic U>
    explicit constexpr tex_t(const tex_t<U>& other) :
        m_data(static_cast<T>(other[0]), static_cast<T>(other[1]),
               static_cast<T>(other[2]), static_cast<T>(other[3])) {}
public:
    constexpr auto operator[](size_t i) -> T& { return m_data[i]; }
    constexpr auto operator[](size_t i) const -> const T& { return m_data[i]; }
    constexpr auto at(size_t i) -> T& { return m_data.at(i); }
    constexpr auto at(size_t i) const -> const T& { return m_data.at(i); }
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
    constexpr auto swizzle() -> typename vec4_t<T>::template swizzle_ref_t<Idxs...>
    {
        return m_data.template swizzle<Idxs...>();
    }
    template <size_t... Idxs>
    constexpr auto swizzle() const -> typename vec4_t<T>::template const_swizzle_ref_t<Idxs...>
    {
        return m_data.template swizzle<Idxs...>();
    }
public:
    constexpr auto st() -> typename vec4_t<T>::template swizzle_ref_t<0, 1> { return m_data.template swizzle<0, 1>(); }
    constexpr auto st() const -> typename vec4_t<T>::template const_swizzle_ref_t<0, 1> { return m_data.template swizzle<0, 1>(); }
    constexpr auto stp() -> typename vec4_t<T>::template swizzle_ref_t<0, 1, 2> { return m_data.template swizzle<0, 1, 2>(); }
    constexpr auto stp() const -> typename vec4_t<T>::template const_swizzle_ref_t<0, 1, 2> { return m_data.template swizzle<0, 1, 2>(); }
    constexpr auto stpq() -> typename vec4_t<T>::template swizzle_ref_t<0, 1, 2, 3> { return m_data.template swizzle<0, 1, 2, 3>(); }
    constexpr auto stpq() const -> typename vec4_t<T>::template const_swizzle_ref_t<0, 1, 2, 3> { return m_data.template swizzle<0, 1, 2, 3>(); }
public:
    constexpr auto begin() { return m_data.begin(); }
    constexpr auto end() { return m_data.end(); }
    constexpr auto begin() const { return m_data.begin(); }
    constexpr auto end() const { return m_data.end(); }
    constexpr auto cbegin() const { return m_data.cbegin(); }
    constexpr auto cend() const { return m_data.cend(); }
    constexpr auto rbegin() { return m_data.rbegin(); }
    constexpr auto rend() { return m_data.rend(); }
    constexpr auto rbegin() const { return m_data.rbegin(); }
    constexpr auto rend() const { return m_data.rend(); }
    constexpr auto crbegin() const { return m_data.crbegin(); }
    constexpr auto crend() const { return m_data.crend(); }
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
    constexpr friend tex_t operator/(T scalar, const tex_t& a)
    {
        return tex_t{scalar / a.s(), scalar / a.t(), scalar / a.p(), scalar / a.q()};
    }
    constexpr friend tex_t operator%(const tex_t& a, const tex_t& b)
    {
        return tex_t{a.m_data % b.m_data};
    }
    constexpr friend tex_t operator%(const tex_t& a, T scalar)
    {
        return tex_t{a.m_data % scalar};
    }
    constexpr friend tex_t operator%(T scalar, const tex_t& a)
    {
        return tex_t{scalar % a.m_data};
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
    constexpr tex_t& operator%=(const tex_t& other)
    {
        m_data %= other.m_data;
        return *this;
    }
    constexpr tex_t& operator%=(T scalar)
    {
        m_data %= scalar;
        return *this;
    }
};
}
namespace kawaii::mth
{
template <arithmetic T>
using tex = ::kawaii_internal::mth::tex_t<T>;
}
