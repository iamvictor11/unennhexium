// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/mth/kawaii_mth_math.hxx"
#include <array>
#include <cstdint>
#include <algorithm>

namespace kawaii_internal::mth
{
// MARK: vec_t
template <arithmetic T, size_t N>
struct vec_t final
{
    static_assert(N > 1 && N <= 4, "vec::N must in (1, 4]");
private:
    std::array<T, N> m_data;
public:
    constexpr vec_t() { m_data.fill(T(0)); }
    template <typename... Args>
    requires (sizeof...(Args) <= N) && (arithmetic<Args> && ...)
    constexpr vec_t(Args... args) : m_data{static_cast<T>(args)...}
    {
        if constexpr (sizeof...(Args) < N)
            for (size_t i = sizeof...(Args); i < N; ++i)
                m_data[i] = T(0);
    }
    explicit constexpr vec_t(const std::array<T, N>& arr) : m_data(arr) {}
    template <size_t M>
    requires (M > 1 && M <= 4)
    explicit constexpr vec_t(const vec_t<T, M>& other)
    {
        const size_t copy_count = (M < N) ? M : N;
        for (size_t i = 0; i < copy_count; ++i)
            m_data[i] = other[i];
        for (size_t i = copy_count; i < N; ++i)
            m_data[i] = T(0);
    }
public:
    constexpr auto data() -> T* { return m_data.data(); }
    constexpr auto data() const -> const T* { return m_data.data(); }
public:
    constexpr auto operator[](size_t i) -> T& { return m_data[i]; }
    constexpr auto operator[](size_t i) const -> const T& { return m_data[i]; }
public:
    constexpr auto at(size_t i) -> T& { return m_data[i]; }
    constexpr auto at(size_t i) const -> const T& { return m_data[i]; }
public:
    constexpr auto x() -> T& { return m_data[0]; }
    constexpr auto x() const -> const T& { return m_data[0]; }
    constexpr auto r() -> T& { return x(); }
    constexpr auto r() const -> const T& { return x(); }
    constexpr auto s() -> T& { return x(); }
    constexpr auto s() const -> const T& { return x(); }
    constexpr auto y() -> T& { static_assert(N >= 2, "vec has no y component"); return m_data[1]; }
    constexpr auto y() const -> const T& { static_assert(N >= 2, "vec has no y component"); return m_data[1]; }
    constexpr auto g() -> T& { return y(); }
    constexpr auto g() const -> const T& { return y(); }
    constexpr auto t() -> T& { return y(); }
    constexpr auto t() const -> const T& { return y(); }
    constexpr auto z() -> T& { static_assert(N >= 3, "vec has no z component"); return m_data[2]; }
    constexpr auto z() const -> const T& { static_assert(N >= 3, "vec has no z component"); return m_data[2]; }
    constexpr auto b() -> T& { return z(); }
    constexpr auto b() const -> const T& { return z(); }
    constexpr auto p() -> T& { return z(); }
    constexpr auto p() const -> const T& { return z(); }
    constexpr auto w() -> T& { static_assert(N >= 4, "vec has no w component"); return m_data[3]; }
    constexpr auto w() const -> const T& { static_assert(N >= 4, "vec has no w component"); return m_data[3]; }
    constexpr auto a() -> T& { return w(); }
    constexpr auto a() const -> const T& { return w(); }
    constexpr auto q() -> T& { return w(); }
    constexpr auto q() const -> const T& { return w(); }
public:
    template <size_t... Idxs>
    struct swizzle_ref_t final
    {
        vec_t& v;
        template <arithmetic U, size_t M>
        constexpr auto operator=(const vec_t<U, M>& other) -> swizzle_ref_t&
        {
            static_assert(sizeof...(Idxs) == M, "swizzle size mismatch");
            size_t idx = 0;
            ([&] { v[Idxs] = static_cast<T>(other[idx++]); }(), ...);
            return *this;
        }
        template <size_t... OtherIdxs>
        constexpr auto operator=(const swizzle_ref_t<OtherIdxs...>& other) -> swizzle_ref_t&
        {
            static_assert(sizeof...(Idxs) == sizeof...(OtherIdxs), "swizzle size mismatch");
            vec_t<T, sizeof...(Idxs)> temp = other.get();
            *this = temp;
            return *this;
        }
        constexpr auto operator=(T scalar) -> swizzle_ref_t&
        {
            ([&] { v[Idxs] = scalar; }(), ...);
            return *this;
        }
        constexpr operator vec_t<T, sizeof...(Idxs)>() const { return get(); }
        constexpr auto get() const -> vec_t<T, sizeof...(Idxs)>
        {
            vec_t<T, sizeof...(Idxs)> res;
            size_t idx = 0;
            ([&] { res[idx++] = v[Idxs]; }(), ...);
            return res;
        }
    };
    template <size_t... Idxs> constexpr auto swizzle() -> swizzle_ref_t<Idxs...> { return swizzle_ref_t<Idxs...>{*this}; }
    template <size_t... Idxs>
    struct const_swizzle_ref_t final
    {
        const vec_t& v;
        constexpr operator vec_t<T, sizeof...(Idxs)>() const { return get(); }
        constexpr auto get() const -> vec_t<T, sizeof...(Idxs)>
        {
            vec_t<T, sizeof...(Idxs)> res;
            size_t idx = 0;
            ([&] { res[idx++] = v[Idxs]; }(), ...);
            return res;
        }
    };
    template <size_t... Idxs> constexpr auto swizzle() const -> const_swizzle_ref_t<Idxs...> { return const_swizzle_ref_t<Idxs...>{*this}; }
public:
    constexpr auto xy() -> swizzle_ref_t<0, 1> { static_assert(N >= 2, "vec has no xy"); return {*this}; }
    constexpr auto xy() const -> const_swizzle_ref_t<0, 1> { static_assert(N >= 2, "vec has no xy"); return {*this}; }
    constexpr auto rg() -> swizzle_ref_t<0, 1> { static_assert(N >= 2, "vec has no rg"); return {*this}; }
    constexpr auto rg() const -> const_swizzle_ref_t<0, 1> { static_assert(N >= 2, "vec has no rg"); return {*this}; }
    constexpr auto st() -> swizzle_ref_t<0, 1> { static_assert(N >= 2, "vec has no st"); return {*this}; }
    constexpr auto st() const -> const_swizzle_ref_t<0, 1> { static_assert(N >= 2, "vec has no st"); return {*this}; }
    constexpr auto xyz() -> swizzle_ref_t<0, 1, 2> { static_assert(N >= 3, "vec has no xyz"); return {*this}; }
    constexpr auto xyz() const -> const_swizzle_ref_t<0, 1, 2> { static_assert(N >= 3, "vec has no xyz"); return {*this}; }
    constexpr auto rgb() -> swizzle_ref_t<0, 1, 2> { static_assert(N >= 3, "vec has no rgb"); return {*this}; }
    constexpr auto rgb() const -> const_swizzle_ref_t<0, 1, 2> { static_assert(N >= 3, "vec has no rgb"); return {*this}; }
    constexpr auto stp() -> swizzle_ref_t<0, 1, 2> { static_assert(N >= 3, "vec has no stp"); return {*this}; }
    constexpr auto stp() const -> const_swizzle_ref_t<0, 1, 2> { static_assert(N >= 3, "vec has no stp"); return {*this}; }
    constexpr auto xyzw() -> swizzle_ref_t<0, 1, 2, 3> { static_assert(N >= 4, "vec has no xyzw"); return {*this}; }
    constexpr auto xyzw() const -> const_swizzle_ref_t<0, 1, 2, 3> { static_assert(N >= 4, "vec has no xyzw"); return {*this}; }
    constexpr auto rgba() -> swizzle_ref_t<0, 1, 2, 3> { static_assert(N >= 4, "vec has no rgba"); return {*this}; }
    constexpr auto rgba() const -> const_swizzle_ref_t<0, 1, 2, 3> { static_assert(N >= 4, "vec has no rgba"); return {*this}; }
    constexpr auto stpq() -> swizzle_ref_t<0, 1, 2, 3> { static_assert(N >= 4, "vec has no stpq"); return {*this}; }
    constexpr auto stpq() const -> const_swizzle_ref_t<0, 1, 2, 3> { static_assert(N >= 4, "vec has no stpq"); return {*this}; }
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
    constexpr friend bool operator==(const vec_t& a, const vec_t& b)
    {
        for (size_t i = 0; i < N; ++i)
            if (a.m_data[i] != b.m_data[i])
                return false;
        return true;
    }
    constexpr friend bool operator!=(const vec_t& a, const vec_t& b) { return !(a == b); }
public:
    constexpr friend vec_t operator+(const vec_t& a, const vec_t& b)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = a.m_data[i] + b.m_data[i];
        return r;
    }
    constexpr friend vec_t operator-(const vec_t& a, const vec_t& b)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = a.m_data[i] - b.m_data[i];
        return r;
    }
    constexpr friend vec_t operator*(const vec_t& a, const vec_t& b)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = a.m_data[i] * b.m_data[i];
        return r;
    }
    constexpr friend vec_t operator/(const vec_t& a, const vec_t& b)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = a.m_data[i] / b.m_data[i];
        return r;
    }
    constexpr friend vec_t operator%(const vec_t& a, const vec_t& b)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = rem(a.m_data[i], b.m_data[i]);
        return r;
    }
    constexpr friend vec_t operator+(const vec_t& a, T s)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = a.m_data[i] + s;
        return r;
    }
    constexpr friend vec_t operator+(T s, const vec_t& a) { return a + s; }
    constexpr friend vec_t operator-(const vec_t& a, T s)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = a.m_data[i] - s;
        return r;
    }
    constexpr friend vec_t operator-(T s, const vec_t& a)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = s - a.m_data[i];
        return r;
    }
    constexpr friend vec_t operator*(const vec_t& a, T s)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = a.m_data[i] * s;
        return r;
    }
    constexpr friend vec_t operator*(T s, const vec_t& a) { return a * s; }
    constexpr friend vec_t operator/(const vec_t& a, T s)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = a.m_data[i] / s;
        return r;
    }
    constexpr friend vec_t operator/(T s, const vec_t& a)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = s / a.m_data[i];
        return r;
    }
    constexpr friend vec_t operator%(const vec_t& a, T s)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = rem(a.m_data[i], s);
        return r;
    }
    constexpr friend vec_t operator%(T s, const vec_t& a)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = rem(s, a.m_data[i]);
        return r;
    }
    constexpr friend vec_t operator-(const vec_t& a)
    {
        vec_t r;
        for (size_t i = 0; i < N; ++i)
            r.m_data[i] = -a.m_data[i];
        return r;
    }
    constexpr friend vec_t operator+(const vec_t& a) { return a; }
    constexpr vec_t& operator+=(const vec_t& other)
    {
        for (size_t i = 0; i < N; ++i)
            m_data[i] += other.m_data[i];
        return *this;
    }
    constexpr vec_t& operator-=(const vec_t& other)
    {
        for (size_t i = 0; i < N; ++i)
            m_data[i] -= other.m_data[i];
        return *this;
    }
    constexpr vec_t& operator*=(const vec_t& other)
    {
        for (size_t i = 0; i < N; ++i)
            m_data[i] *= other.m_data[i];
        return *this;
    }
    constexpr vec_t& operator/=(const vec_t& other)
    {
        for (size_t i = 0; i < N; ++i)
            m_data[i] /= other.m_data[i];
        return *this;
    }
    constexpr vec_t& operator%=(const vec_t& other)
    {
        for (size_t i = 0; i < N; ++i)
            m_data[i] = rem(m_data[i], other.m_data[i]);
        return *this;
    }
    constexpr vec_t& operator+=(T s)
    {
        for (size_t i = 0; i < N; ++i)
            m_data[i] += s;
        return *this;
    }
    constexpr vec_t& operator-=(T s)
    {
        for (size_t i = 0; i < N; ++i)
            m_data[i] -= s;
        return *this;
    }
    constexpr vec_t& operator*=(T s)
    {
        for (size_t i = 0; i < N; ++i)
            m_data[i] *= s;
        return *this;
    }
    constexpr vec_t& operator/=(T s)
    {
        for (size_t i = 0; i < N; ++i)
            m_data[i] /= s;
        return *this;
    }
    constexpr vec_t& operator%=(T s)
    {
        for (size_t i = 0; i < N; ++i)
            m_data[i] = rem(m_data[i], s);
        return *this;
    }
};
template <arithmetic T> using vec2_t = vec_t<T, 2>;
template <arithmetic T> using vec3_t = vec_t<T, 3>;
template <arithmetic T> using vec4_t = vec_t<T, 4>;
}
namespace kawaii::mth
{
template <arithmetic T, size_t N>
using vec = ::kawaii_internal::mth::vec_t<T, N>;
template <arithmetic T> using vec2 = vec<T, 2>;
template <arithmetic T> using vec3 = vec<T, 3>;
template <arithmetic T> using vec4 = vec<T, 4>;
}
