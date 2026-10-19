// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/mth/kawaii_mth_vec.hxx"

namespace kawaii_internal::mth
{
// MARK: order_t
enum class order_t : uint8_t { col_major = 0, row_major };
inline constexpr auto order_col_major = order_t::col_major;
inline constexpr auto order_row_major = order_t::row_major;
// MARK: mat_t
template <arithmetic T, size_t R, size_t C, order_t Order>
struct mat_t final
{
    static_assert(R > 1 && R <= 4, "mat::R must in (1, 4]");
    static_assert(C > 1 && C <= 4, "mat::C must in (1, 4]");
private:
    std::array<T, R * C> m_data;
public:
    constexpr mat_t() { m_data.fill(T{0}); }
    explicit constexpr mat_t(T scalar)
    {
        m_data.fill(T{0});
        const size_t n = (R < C) ? R : C;
        for (size_t i = 0; i < n; ++i)
            at(i, i) = scalar;
    }
    template <typename... Args>
    requires (sizeof...(Args) <= R * C) && (arithmetic<Args> && ...)
    constexpr mat_t(Args... args) : m_data{static_cast<T>(args)...}
    {
        if constexpr (sizeof...(Args) < R * C)
            for (size_t i = sizeof...(Args); i < R * C; ++i)
                m_data[i] = T{0};
    }
    explicit constexpr mat_t(const std::array<T, R * C>& arr) : m_data(arr) {}
    template <arithmetic U, size_t R2, size_t C2>
    explicit constexpr mat_t(const mat_t<U, R2, C2, Order>& other)
    {
        m_data.fill(T{0});
        const size_t rowc = (R2 < R) ? R2 : R;
        const size_t colc = (C2 < C) ? C2 : C;
        for (size_t r = 0; r < rowc; ++r)
            for (size_t c = 0; c < colc; ++c)
                at(r, c) = static_cast<T>(other.at(r, c));
    }
public:
    constexpr auto operator[](size_t i) -> T& { return m_data[i]; }
    constexpr auto operator[](size_t i) const -> const T& { return m_data[i]; }
    constexpr auto operator()(size_t r, size_t c) -> T& { return m_data[idx(r, c)]; }
    constexpr auto operator()(size_t r, size_t c) const -> const T& { return m_data[idx(r, c)]; }
public:
    constexpr auto at(size_t i) -> T& { return m_data[i]; }
    constexpr auto at(size_t i) const -> const T& { return m_data[i]; }
    constexpr auto at(size_t r, size_t c) -> T& { return m_data[idx(r, c)]; }
    constexpr auto at(size_t r, size_t c) const -> const T& { return m_data[idx(r, c)]; }
public:
    constexpr auto idx(size_t r, size_t c) const -> size_t
    {
        if constexpr (Order == order_row_major) return r * C + c;
        else return c * R + r;
    }
public:
    struct row_ref_t final
    {
        mat_t& m;
        size_t row;
        template <arithmetic U, size_t M>
        constexpr auto operator=(const vec_t<U, M>& other) -> row_ref_t&
        {
            static_assert(M == C, "row size mismatch");
            for (size_t c = 0; c < C; ++c)
                m(row, c) = static_cast<T>(other[c]);
            return *this;
        }
        constexpr auto operator=(T scalar) -> row_ref_t&
        {
            for (size_t c = 0; c < C; ++c)
                m(row, c) = scalar;
            return *this;
        }
        constexpr operator vec_t<T, C>() const { return get(); }
        constexpr auto get() const -> vec_t<T, C>
        {
            vec_t<T, C> res;
            for (size_t c = 0; c < C; ++c)
                res[c] = m(row, c);
            return res;
        }
    };
    constexpr auto row(size_t r) -> row_ref_t { return {*this, r}; }
    struct const_row_ref_t final
    {
        const mat_t& m;
        size_t row;
        constexpr operator vec_t<T, C>() const { return get(); }
        constexpr auto get() const -> vec_t<T, C>
        {
            vec_t<T, C> res;
            for (size_t c = 0; c < C; ++c)
                res[c] = m(row, c);
            return res;
        }
    };
    constexpr auto row(size_t r) const -> const_row_ref_t { return {*this, r}; }
public:
    struct col_ref_t final
    {
        mat_t& m;
        size_t col;
        template <arithmetic U, size_t M>
        constexpr auto operator=(const vec_t<U, M>& other) -> col_ref_t&
        {
            static_assert(M == R, "col size mismatch");
            for (size_t r = 0; r < R; ++r)
                m(r, col) = static_cast<T>(other[r]);
            return *this;
        }
        constexpr auto operator=(T scalar) -> col_ref_t&
        {
            for (size_t r = 0; r < R; ++r)
                m(r, col) = scalar;
            return *this;
        }
        constexpr operator vec_t<T, R>() const { return get(); }
        constexpr auto get() const -> vec_t<T, R>
        {
            vec_t<T, R> res;
            for (size_t r = 0; r < R; ++r)
                res[r] = m(r, col);
            return res;
        }
    };
    constexpr auto col(size_t c) -> col_ref_t { return {*this, c}; }
    struct const_col_ref_t final
    {
        const mat_t& m;
        size_t col;
        constexpr operator vec_t<T, R>() const { return get(); }
        constexpr auto get() const -> vec_t<T, R>
        {
            vec_t<T, R> res;
            for (size_t r = 0; r < R; ++r)
                res[r] = m(r, col);
            return res;
        }
    };
    constexpr auto col(size_t c) const -> const_col_ref_t { return {*this, c}; }
public:
    struct diag_ref_t final
    {
        static_assert(R == C, "diag_ref only works for square mat");
        mat_t& m;
        template <arithmetic U, size_t M>
        constexpr auto operator=(const vec_t<U, M>& other) -> diag_ref_t&
        {
            static_assert(M == R, "diag size mismatch");
            for (size_t i = 0; i < R; ++i)
                m(i, i) = static_cast<T>(other[i]);
            return *this;
        }
        constexpr auto operator=(T scalar) -> diag_ref_t&
        {
            for (size_t i = 0; i < R; ++i)
                m(i, i) = scalar;
            return *this;
        }
        constexpr operator vec_t<T, R>() const { return get(); }
        constexpr auto get() const -> vec_t<T, R>
        {
            vec_t<T, R> res;
            for (size_t i = 0; i < R; ++i)
                res[i] = m(i, i);
            return res;
        }
    };
    constexpr auto diag() -> diag_ref_t { static_assert(R == C, "diag() only works for square mat"); return {*this}; }
    struct const_diag_ref_t final
    {
        static_assert(R == C, "const_diag_ref only works for square mat");
        const mat_t& m;
        constexpr operator vec_t<T, R>() const { return get(); }
        constexpr auto get() const -> vec_t<T, R>
        {
            vec_t<T, R> res;
            for (size_t i = 0; i < R; ++i)
                res[i] = m(i, i);
            return res;
        }
    };    
    constexpr auto diag() const -> const_diag_ref_t { static_assert(R == C, "diag() only works for square mat"); return {*this}; }
public:
    struct anti_diag_ref_t final
    {
        static_assert(R == C, "anti_diag_ref only works for square mat");
        mat_t& m;
        template <arithmetic U, size_t M>
        constexpr auto operator=(const vec_t<U, M>& other) -> anti_diag_ref_t&
        {
            static_assert(M == R, "anti_diag size mismatch");
            for (size_t i = 0; i < R; ++i)
                m(i, R - 1 - i) = static_cast<T>(other[i]);
            return *this;
        }
        constexpr auto operator=(T scalar) -> anti_diag_ref_t&
        {
            for (size_t i = 0; i < R; ++i)
                m(i, R - 1 - i) = scalar;
            return *this;
        }
        constexpr operator vec_t<T, R>() const { return get(); }
        constexpr auto get() const -> vec_t<T, R>
        {
            vec_t<T, R> res;
            for (size_t i = 0; i < R; ++i)
                res[i] = m(i, R - 1 - i);
            return res;
        }
    };
    constexpr auto anti_diag() -> anti_diag_ref_t { static_assert(R == C, "anti_diag() only works for square mat"); return {*this}; }
    struct const_anti_diag_ref_t final
    {
        static_assert(R == C, "const_anti_diag_ref only works for square mat");
        const mat_t& m;
        constexpr operator vec_t<T, R>() const { return get(); }
        constexpr auto get() const -> vec_t<T, R>
        {
            vec_t<T, R> res;
            for (size_t i = 0; i < R; ++i)
                res[i] = m(i, R - 1 - i);
            return res;
        }
    };
    constexpr auto anti_diag() const -> const_anti_diag_ref_t { static_assert(R == C, "anti_diag() only works for square mat"); return {*this}; }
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
    constexpr friend bool operator==(const mat_t& a, const mat_t& b)
    {
        for (size_t i = 0; i < R * C; ++i)
            if (a.m_data[i] != b.m_data[i])
                return false;
        return true;
    }
    constexpr friend bool operator!=(const mat_t& a, const mat_t& b) { return !(a == b); }
public:
    constexpr friend mat_t operator+(const mat_t& a, const mat_t& b)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = a.m_data[i] + b.m_data[i];
        return r;
    }
    constexpr friend mat_t operator-(const mat_t& a, const mat_t& b)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = a.m_data[i] - b.m_data[i];
        return r;
    }
    constexpr friend mat_t operator*(const mat_t& a, const mat_t& b)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = a.m_data[i] * b.m_data[i];
        return r;
    }
    constexpr friend mat_t operator/(const mat_t& a, const mat_t& b)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = a.m_data[i] / b.m_data[i];
        return r;
    }
    constexpr friend mat_t operator%(const mat_t& a, const mat_t& b)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = rem(a.m_data[i], b.m_data[i]);
        return r;
    }
    constexpr friend mat_t operator+(const mat_t& a, T s)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = a.m_data[i] + s;
        return r;
    }
    constexpr friend mat_t operator+(T s, const mat_t& a) { return a + s; }
    constexpr friend mat_t operator-(const mat_t& a, T s)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = a.m_data[i] - s;
        return r;
    }
    constexpr friend mat_t operator-(T s, const mat_t& a)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = s - a.m_data[i];
        return r;
    }
    constexpr friend mat_t operator*(const mat_t& a, T s)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = a.m_data[i] * s;
        return r;
    }
    constexpr friend mat_t operator*(T s, const mat_t& a) { return a * s; }
    constexpr friend mat_t operator/(const mat_t& a, T s)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = a.m_data[i] / s;
        return r;
    }
    constexpr friend mat_t operator/(T s, const mat_t& a)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = s / a.m_data[i];
        return r;
    }
    constexpr friend mat_t operator%(const mat_t& a, T s)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = rem(a.m_data[i], s);
        return r;
    }
    constexpr friend mat_t operator%(T s, const mat_t& a)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = rem(s, a.m_data[i]);
        return r;
    }
    constexpr friend mat_t operator-(const mat_t& a)
    {
        mat_t r;
        for (size_t i = 0; i < R * C; ++i)
            r.m_data[i] = -a.m_data[i];
        return r;
    }
    constexpr friend mat_t operator+(const mat_t& a) { return a; }
    constexpr mat_t& operator+=(const mat_t& other)
    {
        for (size_t i = 0; i < R * C; ++i)
            m_data[i] += other.m_data[i];
        return *this;
    }
    constexpr mat_t& operator-=(const mat_t& other)
    {
        for (size_t i = 0; i < R * C; ++i)
            m_data[i] -= other.m_data[i];
        return *this;
    }
    constexpr mat_t& operator*=(const mat_t& other)
    {
        for (size_t i = 0; i < R * C; ++i)
            m_data[i] *= other.m_data[i];
        return *this;
    }
    constexpr mat_t& operator/=(const mat_t& other)
    {
        for (size_t i = 0; i < R * C; ++i)
            m_data[i] /= other.m_data[i];
        return *this;
    }
    constexpr mat_t& operator%=(const mat_t& other)
    {
        for (size_t i = 0; i < R * C; ++i)
            m_data[i] = rem(m_data[i], other.m_data[i]);
        return *this;
    }
    constexpr mat_t& operator+=(T s)
    {
        for (size_t i = 0; i < R * C; ++i)
            m_data[i] += s;
        return *this;
    }
    constexpr mat_t& operator-=(T s)
    {
        for (size_t i = 0; i < R * C; ++i)
            m_data[i] -= s;
        return *this;
    }
    constexpr mat_t& operator*=(T s)
    {
        for (size_t i = 0; i < R * C; ++i)
            m_data[i] *= s;
        return *this;
    }
    constexpr mat_t& operator/=(T s)
    {
        for (size_t i = 0; i < R * C; ++i)
            m_data[i] /= s;
        return *this;
    }
    constexpr mat_t& operator%=(T s)
    {
        for (size_t i = 0; i < R * C; ++i)
            m_data[i] = rem(m_data[i], s);
        return *this;
    }
};
template <arithmetic T, order_t Order> using mat2_t = mat_t<T, 2, 2, Order>;
template <arithmetic T, order_t Order> using mat3_t = mat_t<T, 3, 3, Order>;
template <arithmetic T, order_t Order> using mat4_t = mat_t<T, 4, 4, Order>;
template <arithmetic T, order_t Order> using mat2x3_t = mat_t<T, 2, 3, Order>;
template <arithmetic T, order_t Order> using mat2x4_t = mat_t<T, 2, 4, Order>;
template <arithmetic T, order_t Order> using mat3x2_t = mat_t<T, 3, 2, Order>;
template <arithmetic T, order_t Order> using mat3x4_t = mat_t<T, 3, 4, Order>;
template <arithmetic T, order_t Order> using mat4x2_t = mat_t<T, 4, 2, Order>;
template <arithmetic T, order_t Order> using mat4x3_t = mat_t<T, 4, 3, Order>;
// MARK: handedness
enum class handedness_t : uint8_t { left = 0, right };
inline constexpr auto handedness_left = handedness_t::left;
inline constexpr auto handedness_right = handedness_t::right;
}
namespace kawaii::mth
{
using order = ::kawaii_internal::mth::order_t;
using ::kawaii_internal::mth::order_col_major;
using ::kawaii_internal::mth::order_row_major;
template <arithmetic T, size_t R, size_t C, order Order>
using mat = ::kawaii_internal::mth::mat_t<T, R, C, Order>;
template <arithmetic T, order Order> using mat2 = mat<T, 2, 2, Order>;
template <arithmetic T, order Order> using mat3 = mat<T, 3, 3, Order>;
template <arithmetic T, order Order> using mat4 = mat<T, 4, 4, Order>;
template <arithmetic T, order Order> using mat2x3 = mat<T, 2, 3, Order>;
template <arithmetic T, order Order> using mat2x4 = mat<T, 2, 4, Order>;
template <arithmetic T, order Order> using mat3x2 = mat<T, 3, 2, Order>;
template <arithmetic T, order Order> using mat3x4 = mat<T, 3, 4, Order>;
template <arithmetic T, order Order> using mat4x2 = mat<T, 4, 2, Order>;
template <arithmetic T, order Order> using mat4x3 = mat<T, 4, 3, Order>;
using handedness = ::kawaii_internal::mth::handedness_t;
using ::kawaii_internal::mth::handedness_left;
using ::kawaii_internal::mth::handedness_right;
}
