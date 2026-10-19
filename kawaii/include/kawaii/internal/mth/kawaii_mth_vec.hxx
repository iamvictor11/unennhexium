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
    constexpr vec_t() { m_data.fill(T{0}); }
    template <typename... Args>
    requires (sizeof...(Args) <= N) && (arithmetic<Args> && ...)
    constexpr vec_t(Args... args) : m_data{static_cast<T>(args)...}
    {
        if constexpr (sizeof...(Args) < N)
            for (size_t i = sizeof...(Args); i < N; ++i)
                m_data[i] = T{0};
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
            m_data[i] = T{0};
    }
public:
    constexpr auto data() -> T* { return m_data.data(); }
    constexpr auto data() const -> const T* { return m_data.data(); }
public:
    constexpr auto operator[](size_t i) -> T& { return m_data[i]; }
    constexpr auto operator[](size_t i) const -> const T& { return m_data[i]; }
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

// MARK: vec_traits
template <typename T>
struct vec_traits final
{
    using value_type = T;
    static constexpr size_t size = 0;
    static constexpr bool is_vec = false;
};
template <arithmetic T, size_t N>
struct vec_traits<vec_t<T, N> > final
{
    using value_type = T;
    static constexpr size_t size = N;
    static constexpr bool is_vec = true;
};

template <typename T> inline constexpr bool is_vec_v = vec_traits<std::remove_cvref_t<T> >::is_vec;
template <typename T> inline constexpr size_t vec_size_v = vec_traits<std::remove_cvref_t<T> >::size;
template <typename T> using vec_value_t = typename vec_traits<std::remove_cvref_t<T> >::value_type;

// MARK: detail
namespace vec_detail
{
template <typename V, typename F>
constexpr auto map1(const V& v, F f) noexcept
{
    using E = std::remove_cvref_t<decltype(f(v[0]))>;
    vec_t<E, vec_traits<V>::size> r;
    for (size_t i = 0; i < vec_traits<V>::size; ++i)
        r[i] = f(v[i]);
    return r;
}
template <typename A, typename B, typename F>
constexpr auto map2(const A& a, const B& b, F f) noexcept
{
    static_assert(vec_traits<A>::size == vec_traits<B>::size, "vec: size mismatch");
    using E = std::remove_cvref_t<decltype(f(a[0], b[0]))>;
    vec_t<E, vec_traits<A>::size> r;
    for (size_t i = 0; i < vec_traits<A>::size; ++i)
        r[i] = f(a[i], b[i]);
    return r;
}
template <typename A, arithmetic S, typename F>
constexpr auto map2s(const A& a, S s, F f) noexcept
{
    using E = std::remove_cvref_t<decltype(f(a[0], s))>;
    vec_t<E, vec_traits<A>::size> r;
    for (size_t i = 0; i < vec_traits<A>::size; ++i)
        r[i] = f(a[i], s);
    return r;
}
template <typename A, typename B, typename C, typename F>
constexpr auto map3(const A& a, const B& b, const C& c, F f) noexcept
{
    static_assert(vec_traits<A>::size == vec_traits<B>::size, "vec: size mismatch");
    static_assert(vec_traits<A>::size == vec_traits<C>::size, "vec: size mismatch");
    using E = std::remove_cvref_t<decltype(f(a[0], b[0], c[0]))>;
    vec_t<E, vec_traits<A>::size> r;
    for (size_t i = 0; i < vec_traits<A>::size; ++i)
        r[i] = f(a[i], b[i], c[i]);
    return r;
}
template <typename A, typename B, arithmetic S, typename F>
constexpr auto map3s(const A& a, const B& b, S s, F f) noexcept
{
    static_assert(vec_traits<A>::size == vec_traits<B>::size, "vec: size mismatch");
    using E = std::remove_cvref_t<decltype(f(a[0], b[0], s))>;
    vec_t<E, vec_traits<A>::size> r;
    for (size_t i = 0; i < vec_traits<A>::size; ++i)
        r[i] = f(a[i], b[i], s);
    return r;
}
}

// MARK: abs / sign / fract / trunc
template <arithmetic T, size_t N>
constexpr auto abs(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::abs(x); });
}
template <arithmetic T, size_t N>
constexpr auto sign(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::sign(x); });
}
template <arithmetic T, size_t N>
constexpr auto fract(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::fract(x); });
}
template <arithmetic T, size_t N>
constexpr auto frac(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::frac(x); });
}
template <arithmetic T, size_t N>
constexpr auto trunc(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::trunc(x); });
}

// MARK: floor / ceil / round
template <arithmetic T, size_t N>
constexpr auto floor(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::floor(x); });
}
template <arithmetic T, size_t N>
constexpr auto ceil(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::ceil(x); });
}
template <arithmetic T, size_t N>
constexpr auto round(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::round(x); });
}
template <arithmetic T, size_t N>
constexpr auto roundeven(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::roundeven(x); });
}

// MARK: sqrt / rsqrt
template <arithmetic T, size_t N>
constexpr auto sqrt(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::sqrt(x); });
}
template <arithmetic T, size_t N>
constexpr auto rsqrt(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::rsqrt(x); });
}
template <arithmetic T, size_t N>
constexpr auto inversesqrt(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::inversesqrt(x); });
}

// MARK: exp / exp2
template <arithmetic T, size_t N>
constexpr auto exp(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::exp(x); });
}
template <arithmetic T, size_t N>
constexpr auto exp2(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::exp2(x); });
}

// MARK: log
template <arithmetic T, size_t N>
constexpr auto ln(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::ln(x); });
}
template <arithmetic T, size_t N>
constexpr auto lg(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::lg(x); });
}
template <arithmetic T, size_t N>
constexpr auto log2(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::log2(x); });
}
template <arithmetic T, size_t N>
constexpr auto log10(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::log10(x); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto log(const vec_t<T, N>& base, const vec_t<U, N>& x) noexcept
{
    return vec_detail::map2(base, x, [](auto b, auto v) { return ::kawaii_internal::mth::log(b, v); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto log(const vec_t<T, N>& base, U x) noexcept
{
    return vec_detail::map2s(base, x, [](auto b, auto v) { return ::kawaii_internal::mth::log(b, v); });
}

// MARK: trigonometric
template <arithmetic T, size_t N>
constexpr auto sin(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::sin(x); });
}
template <arithmetic T, size_t N>
constexpr auto cos(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::cos(x); });
}
template <arithmetic T, size_t N>
constexpr auto tan(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::tan(x); });
}
template <arithmetic T, size_t N>
constexpr auto asin(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::asin(x); });
}
template <arithmetic T, size_t N>
constexpr auto acos(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::acos(x); });
}
template <arithmetic T, size_t N>
constexpr auto atan(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::atan(x); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto atan2(const vec_t<T, N>& y, const vec_t<U, N>& x) noexcept
{
    return vec_detail::map2(y, x, [](auto a, auto b) { return ::kawaii_internal::mth::atan2(a, b); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto atan2(const vec_t<T, N>& y, U x) noexcept
{
    return vec_detail::map2s(y, x, [](auto a, auto b) { return ::kawaii_internal::mth::atan2(a, b); });
}

// MARK: angle
template <arithmetic T, size_t N>
constexpr auto deg(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::deg(x); });
}
template <arithmetic T, size_t N>
constexpr auto grad(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::grad(x); });
}
template <arithmetic T, size_t N>
constexpr auto turn(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::turn(x); });
}
template <arithmetic T, size_t N>
constexpr auto todeg(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::todeg(x); });
}
template <arithmetic T, size_t N>
constexpr auto tograd(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::tograd(x); });
}
template <arithmetic T, size_t N>
constexpr auto toturn(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::toturn(x); });
}
template <arithmetic T, size_t N>
constexpr auto normalize_angle(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::normalize_angle(x); });
}
template <arithmetic T, size_t N>
constexpr auto normalize_angle_signed(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::normalize_angle_signed(x); });
}

// MARK: min / max
template <arithmetic T, size_t N, arithmetic U>
constexpr auto min(const vec_t<T, N>& a, const vec_t<U, N>& b) noexcept
{
    return vec_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::min(x, y); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto min(const vec_t<T, N>& a, U b) noexcept
{
    return vec_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::min(x, y); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto min(U a, const vec_t<T, N>& b) noexcept
{
    return vec_detail::map2s(b, a, [](auto x, auto y) { return ::kawaii_internal::mth::min(y, x); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto max(const vec_t<T, N>& a, const vec_t<U, N>& b) noexcept
{
    return vec_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::max(x, y); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto max(const vec_t<T, N>& a, U b) noexcept
{
    return vec_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::max(x, y); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto max(U a, const vec_t<T, N>& b) noexcept
{
    return vec_detail::map2s(b, a, [](auto x, auto y) { return ::kawaii_internal::mth::max(y, x); });
}

// MARK: rem / mod
template <arithmetic T, size_t N, arithmetic U>
constexpr auto rem(const vec_t<T, N>& a, const vec_t<U, N>& b) noexcept
{
    return vec_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::rem(x, y); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto rem(const vec_t<T, N>& a, U b) noexcept
{
    return vec_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::rem(x, y); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto fmod(const vec_t<T, N>& a, const vec_t<U, N>& b) noexcept { return rem(a, b); }
template <arithmetic T, size_t N, arithmetic U>
constexpr auto fmod(const vec_t<T, N>& a, U b) noexcept { return rem(a, b); }
template <arithmetic T, size_t N, arithmetic U>
constexpr auto remainder(const vec_t<T, N>& a, const vec_t<U, N>& b) noexcept
{
    return vec_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::remainder(x, y); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto remainder(const vec_t<T, N>& a, U b) noexcept
{
    return vec_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::remainder(x, y); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto mod(const vec_t<T, N>& a, const vec_t<U, N>& b) noexcept
{
    return vec_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::mod(x, y); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto mod(const vec_t<T, N>& a, U b) noexcept
{
    return vec_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::mod(x, y); });
}

// MARK: pow
template <arithmetic T, size_t N, arithmetic U>
constexpr auto pow(const vec_t<T, N>& a, const vec_t<U, N>& b) noexcept
{
    return vec_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::pow(x, y); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto pow(const vec_t<T, N>& a, U b) noexcept
{
    return vec_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::pow(x, y); });
}

// MARK: range / interp
template <arithmetic T, size_t N, arithmetic L, arithmetic H>
constexpr auto clamp(const vec_t<T, N>& x, L lo, H hi) noexcept
{
    assert(lo <= hi && "clamp: lo must be <= hi");
    return min(max(x, lo), hi);
}
template <arithmetic T, size_t N, arithmetic U, arithmetic V>
constexpr auto clamp(const vec_t<T, N>& x, const vec_t<U, N>& lo, const vec_t<V, N>& hi) noexcept
{
    return min(max(x, lo), hi);
}
template <arithmetic T, size_t N, arithmetic U, arithmetic V>
constexpr auto lerp(const vec_t<T, N>& a, const vec_t<U, N>& b, const vec_t<V, N>& t) noexcept
{
    return vec_detail::map3(a, b, t, [](auto x, auto y, auto z) { return ::kawaii_internal::mth::lerp(x, y, z); });
}
template <arithmetic T, size_t N, arithmetic U, arithmetic V>
constexpr auto lerp(const vec_t<T, N>& a, const vec_t<U, N>& b, V t) noexcept
{
    return vec_detail::map3s(a, b, t, [](auto x, auto y, auto z) { return ::kawaii_internal::mth::lerp(x, y, z); });
}
template <arithmetic T, size_t N>
constexpr auto saturate(const vec_t<T, N>& v) noexcept
{
    return vec_detail::map1(v, [](auto x) { return ::kawaii_internal::mth::saturate(x); });
}

// MARK: step / smoothstep
template <arithmetic T, size_t N, arithmetic U>
constexpr auto step(const vec_t<T, N>& edge, const vec_t<U, N>& x) noexcept
{
    return vec_detail::map2(edge, x, [](auto e, auto v) { return ::kawaii_internal::mth::step(e, v); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto step(const vec_t<T, N>& edge, U x) noexcept
{
    return vec_detail::map2s(edge, x, [](auto e, auto v) { return ::kawaii_internal::mth::step(e, v); });
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto step(U edge, const vec_t<T, N>& x) noexcept
{
    return vec_detail::map2s(x, edge, [](auto v, auto e) { return ::kawaii_internal::mth::step(e, v); });
}
template <arithmetic T, size_t N, arithmetic U, arithmetic V>
constexpr auto smoothstep(const vec_t<T, N>& e0, const vec_t<U, N>& e1, const vec_t<V, N>& x) noexcept
{
    return vec_detail::map3(e0, e1, x, [](auto a, auto b, auto c) { return ::kawaii_internal::mth::smoothstep(a, b, c); });
}
template <arithmetic T, size_t N, arithmetic U, arithmetic V>
constexpr auto smoothstep(const vec_t<T, N>& e0, const vec_t<U, N>& e1, V x) noexcept
{
    return vec_detail::map3s(e0, e1, x, [](auto a, auto b, auto c) { return ::kawaii_internal::mth::smoothstep(a, b, c); });
}

// MARK: fma
template <arithmetic T, size_t N, arithmetic U, arithmetic V>
constexpr auto fma(const vec_t<T, N>& a, const vec_t<U, N>& b, const vec_t<V, N>& c) noexcept
{
    return vec_detail::map3(a, b, c, [](auto x, auto y, auto z) { return ::kawaii_internal::mth::fma(x, y, z); });
}
template <arithmetic T, size_t N, arithmetic U, arithmetic V>
constexpr auto fma(const vec_t<T, N>& a, const vec_t<U, N>& b, V c) noexcept
{
    return vec_detail::map3s(a, b, c, [](auto x, auto y, auto z) { return ::kawaii_internal::mth::fma(x, y, z); });
}

// MARK: approx_equal / is
template <arithmetic T, size_t N, arithmetic U>
constexpr bool approx_equal(const vec_t<T, N>& a, const vec_t<U, N>& b) noexcept
{
    for (size_t i = 0; i < N; ++i)
        if (!::kawaii_internal::mth::approx_equal(a[i], b[i]))
            return false;
    return true;
}
template <arithmetic T, size_t N, arithmetic U, arithmetic E>
constexpr bool approx_equal(const vec_t<T, N>& a, const vec_t<U, N>& b, E eps) noexcept
{
    for (size_t i = 0; i < N; ++i)
        if (!::kawaii_internal::mth::approx_equal(a[i], b[i], eps))
            return false;
    return true;
}
template <arithmetic T, size_t N>
constexpr bool any_nan(const vec_t<T, N>& v) noexcept
{
    for (size_t i = 0; i < N; ++i)
        if (::kawaii_internal::mth::isnan(v[i]))
            return true;
    return false;
}
template <arithmetic T, size_t N>
constexpr bool all_nan(const vec_t<T, N>& v) noexcept
{
    for (size_t i = 0; i < N; ++i)
        if (!::kawaii_internal::mth::isnan(v[i]))
            return false;
    return true;
}
template <arithmetic T, size_t N>
constexpr bool any_inf(const vec_t<T, N>& v) noexcept
{
    for (size_t i = 0; i < N; ++i)
        if (::kawaii_internal::mth::isinf(v[i]))
            return true;
    return false;
}
template <arithmetic T, size_t N>
constexpr bool all_finite(const vec_t<T, N>& v) noexcept
{
    for (size_t i = 0; i < N; ++i)
        if (!::kawaii_internal::mth::isfinite(v[i]))
            return false;
    return true;
}

// MARK: dot
template <arithmetic T, size_t N, arithmetic U>
constexpr auto dot(const vec_t<T, N>& a, const vec_t<U, N>& b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    F acc = F{ 0 };
    for (size_t i = 0; i < N; ++i)
        acc += static_cast<F>(a[i]) * static_cast<F>(b[i]);
    return math_detail::make_num<R>(acc);
}
// MARK: norm / length / magnitude
template <arithmetic T, size_t N>
constexpr auto norm_sq(const vec_t<T, N>& v) noexcept
{
    using F = math_detail::promote_t<T>;
    F acc = F{ 0 };
    for (size_t i = 0; i < N; ++i)
        acc += static_cast<F>(v[i]) * static_cast<F>(v[i]);
    return math_detail::make_num<T>(acc);
}
template <arithmetic T, size_t N>
constexpr auto norm(const vec_t<T, N>& v) noexcept
{
    return ::kawaii_internal::mth::sqrt(norm_sq(v));
}
template <arithmetic T, size_t N>
constexpr auto length_sq(const vec_t<T, N>& v) noexcept    { return norm_sq(v); }
template <arithmetic T, size_t N>
constexpr auto length(const vec_t<T, N>& v) noexcept       { return norm(v); }
template <arithmetic T, size_t N>
constexpr auto magnitude_sq(const vec_t<T, N>& v) noexcept { return norm_sq(v); }
template <arithmetic T, size_t N>
constexpr auto magnitude(const vec_t<T, N>& v) noexcept    { return norm(v); }
// MARK: distance
template <arithmetic T, size_t N, arithmetic U>
constexpr auto distance_sq(const vec_t<T, N>& a, const vec_t<U, N>& b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    F acc = F{ 0 };
    for (size_t i = 0; i < N; ++i)
    {
        const F d = static_cast<F>(a[i]) - static_cast<F>(b[i]);
        acc += d * d;
    }
    return math_detail::make_num<R>(acc);
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto distance(const vec_t<T, N>& a, const vec_t<U, N>& b) noexcept
{
    return ::kawaii_internal::mth::sqrt(distance_sq(a, b));
}

// MARK: normalize / direction
template <arithmetic T, size_t N>
constexpr auto normalize(const vec_t<T, N>& v) noexcept
{
    using F = math_detail::promote_t<T>;
    const F len = static_cast<F>(::kawaii_internal::mth::norm(v));
    vec_t<T, N> r;
    for (size_t i = 0; i < N; ++i)
        r[i] = math_detail::make_num<T>(static_cast<F>(v[i]) / len);
    return r;
}
template <arithmetic T, size_t N>
constexpr auto direction(const vec_t<T, N>& v) noexcept
{
    return normalize(v);
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto direction(const vec_t<T, N>& from, const vec_t<U, N>& to) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    vec_t<R, N> diff;
    for (size_t i = 0; i < N; ++i)
        diff[i] = math_detail::make_num<R>(static_cast<F>(to[i]) - static_cast<F>(from[i]));
    return normalize(diff);
}
// MARK: cross / reflect
template <arithmetic T, arithmetic U>
constexpr auto cross(const vec_t<T, 3>& a, const vec_t<U, 3>& b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F a0 = static_cast<F>(a[0]);
    const F a1 = static_cast<F>(a[1]);
    const F a2 = static_cast<F>(a[2]);
    const F b0 = static_cast<F>(b[0]);
    const F b1 = static_cast<F>(b[1]);
    const F b2 = static_cast<F>(b[2]);
    vec_t<R, 3> r;
    r[0] = math_detail::make_num<R>(a1 * b2 - a2 * b1);
    r[1] = math_detail::make_num<R>(a2 * b0 - a0 * b2);
    r[2] = math_detail::make_num<R>(a0 * b1 - a1 * b0);
    return r;
}
template <arithmetic T, size_t N, arithmetic U>
constexpr auto reflect(const vec_t<T, N>& i, const vec_t<U, N>& n) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F d = static_cast<F>(dot(n, i)) * F{ 2 };
    vec_t<R, N> r;
    for (size_t k = 0; k < N; ++k)
        r[k] = math_detail::make_num<R>(static_cast<F>(i[k]) - d * static_cast<F>(n[k]));
    return r;
}

// MARK: wedge
template <arithmetic T, arithmetic U>
constexpr auto wedge(const vec_t<T, 2>& a, const vec_t<U, 2>& b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    return math_detail::make_num<R>(static_cast<F>(a[0]) * static_cast<F>(b[1]) - static_cast<F>(a[1]) * static_cast<F>(b[0]));
}

// MARK: reduce
template <arithmetic T, size_t N>
constexpr T sum(const vec_t<T, N>& v) noexcept
{
    using F = math_detail::promote_t<T>;
    F acc = F{ 0 };
    for (size_t i = 0; i < N; ++i)
        acc += static_cast<F>(v[i]);
    return math_detail::make_num<T>(acc);
}
template <arithmetic T, size_t N>
constexpr T product(const vec_t<T, N>& v) noexcept
{
    using F = math_detail::promote_t<T>;
    F acc = F{ 1 };
    for (size_t i = 0; i < N; ++i)
        acc *= static_cast<F>(v[i]);
    return math_detail::make_num<T>(acc);
}
template <arithmetic T, size_t N>
constexpr auto min_component(const vec_t<T, N>& v) noexcept
{
    T r = v[0];
    for (size_t i = 1; i < N; ++i)
        r = ::kawaii_internal::mth::min(r, v[i]);
    return r;
}
template <arithmetic T, size_t N>
constexpr auto max_component(const vec_t<T, N>& v) noexcept
{
    T r = v[0];
    for (size_t i = 1; i < N; ++i)
        r = ::kawaii_internal::mth::max(r, v[i]);
    return r;
}
}
namespace kawaii::mth
{
template <arithmetic T, size_t N>
using vec = ::kawaii_internal::mth::vec_t<T, N>;
template <arithmetic T> using vec2 = vec<T, 2>;
template <arithmetic T> using vec3 = vec<T, 3>;
template <arithmetic T> using vec4 = vec<T, 4>;
using ::kawaii_internal::mth::vec_traits;
using ::kawaii_internal::mth::is_vec_v;
using ::kawaii_internal::mth::vec_size_v;
using ::kawaii_internal::mth::vec_value_t;
using ::kawaii_internal::mth::abs;
using ::kawaii_internal::mth::sign;
using ::kawaii_internal::mth::fract;
using ::kawaii_internal::mth::frac;
using ::kawaii_internal::mth::trunc;
using ::kawaii_internal::mth::floor;
using ::kawaii_internal::mth::ceil;
using ::kawaii_internal::mth::round;
using ::kawaii_internal::mth::roundeven;
using ::kawaii_internal::mth::sqrt;
using ::kawaii_internal::mth::rsqrt;
using ::kawaii_internal::mth::inversesqrt;
using ::kawaii_internal::mth::exp;
using ::kawaii_internal::mth::exp2;
using ::kawaii_internal::mth::ln;
using ::kawaii_internal::mth::lg;
using ::kawaii_internal::mth::log2;
using ::kawaii_internal::mth::log10;
using ::kawaii_internal::mth::log;
using ::kawaii_internal::mth::sin;
using ::kawaii_internal::mth::cos;
using ::kawaii_internal::mth::tan;
using ::kawaii_internal::mth::asin;
using ::kawaii_internal::mth::acos;
using ::kawaii_internal::mth::atan;
using ::kawaii_internal::mth::atan2;
using ::kawaii_internal::mth::deg;
using ::kawaii_internal::mth::grad;
using ::kawaii_internal::mth::turn;
using ::kawaii_internal::mth::todeg;
using ::kawaii_internal::mth::tograd;
using ::kawaii_internal::mth::toturn;
using ::kawaii_internal::mth::normalize_angle;
using ::kawaii_internal::mth::normalize_angle_signed;
using ::kawaii_internal::mth::min;
using ::kawaii_internal::mth::max;
using ::kawaii_internal::mth::rem;
using ::kawaii_internal::mth::fmod;
using ::kawaii_internal::mth::remainder;
using ::kawaii_internal::mth::mod;
using ::kawaii_internal::mth::pow;
using ::kawaii_internal::mth::clamp;
using ::kawaii_internal::mth::lerp;
using ::kawaii_internal::mth::saturate;
using ::kawaii_internal::mth::step;
using ::kawaii_internal::mth::smoothstep;
using ::kawaii_internal::mth::fma;
using ::kawaii_internal::mth::approx_equal;
using ::kawaii_internal::mth::any_nan;
using ::kawaii_internal::mth::all_nan;
using ::kawaii_internal::mth::any_inf;
using ::kawaii_internal::mth::all_finite;
using ::kawaii_internal::mth::dot;
using ::kawaii_internal::mth::norm_sq;
using ::kawaii_internal::mth::norm;
using ::kawaii_internal::mth::length_sq;
using ::kawaii_internal::mth::length;
using ::kawaii_internal::mth::magnitude_sq;
using ::kawaii_internal::mth::magnitude;
using ::kawaii_internal::mth::distance_sq;
using ::kawaii_internal::mth::distance;
using ::kawaii_internal::mth::normalize;
using ::kawaii_internal::mth::direction;
using ::kawaii_internal::mth::cross;
using ::kawaii_internal::mth::reflect;
using ::kawaii_internal::mth::wedge;
using ::kawaii_internal::mth::sum;
using ::kawaii_internal::mth::product;
using ::kawaii_internal::mth::min_component;
using ::kawaii_internal::mth::max_component;
}
