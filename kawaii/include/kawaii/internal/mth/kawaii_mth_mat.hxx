// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/mth/kawaii_mth_vec.hxx"
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace kawaii_internal::mth
{
// MARK: storage_order_t
enum class storage_order_t : uint8_t { col_major = 0, row_major };
inline constexpr auto storage_order_col_major = storage_order_t::col_major;
inline constexpr auto storage_order_row_major = storage_order_t::row_major;

// MARK: mat_t
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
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
        if constexpr (Order == storage_order_row_major) return r * C + c;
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
template <arithmetic T, storage_order_t Order> using mat2_t = mat_t<T, 2, 2, Order>;
template <arithmetic T, storage_order_t Order> using mat3_t = mat_t<T, 3, 3, Order>;
template <arithmetic T, storage_order_t Order> using mat4_t = mat_t<T, 4, 4, Order>;
template <arithmetic T, storage_order_t Order> using mat2x3_t = mat_t<T, 2, 3, Order>;
template <arithmetic T, storage_order_t Order> using mat2x4_t = mat_t<T, 2, 4, Order>;
template <arithmetic T, storage_order_t Order> using mat3x2_t = mat_t<T, 3, 2, Order>;
template <arithmetic T, storage_order_t Order> using mat3x4_t = mat_t<T, 3, 4, Order>;
template <arithmetic T, storage_order_t Order> using mat4x2_t = mat_t<T, 4, 2, Order>;
template <arithmetic T, storage_order_t Order> using mat4x3_t = mat_t<T, 4, 3, Order>;

// MARK: handedness
enum class handedness_t : uint8_t { left = 0, right };
inline constexpr auto handedness_left = handedness_t::left;
inline constexpr auto handedness_right = handedness_t::right;

// MARK: depth_range
enum class depth_range_t : uint8_t { minus_one_to_one = 0, zero_to_one };
inline constexpr auto depth_range_minus_one_to_one = depth_range_t::minus_one_to_one;
inline constexpr auto depth_range_zero_to_one = depth_range_t::zero_to_one;

// MARK: y_axis
enum class y_axis_t : uint8_t { up = 0, down };
inline constexpr auto y_axis_up = y_axis_t::up;
inline constexpr auto y_axis_down = y_axis_t::down;

// MARK: mat_traits
template <typename T>
struct mat_traits final
{
    using value_type = T;
    static constexpr size_t rows = 0;
    static constexpr size_t cols = 0;
    static constexpr storage_order_t storage_order = storage_order_col_major;
    static constexpr bool is_mat = false;
};
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
struct mat_traits<mat_t<T, R, C, Order> > final
{
    using value_type = T;
    static constexpr size_t rows = R;
    static constexpr size_t cols = C;
    static constexpr storage_order_t storage_order = Order;
    static constexpr bool is_mat = true;
};
template <typename T> inline constexpr bool is_mat_v = mat_traits<std::remove_cvref_t<T> >::is_mat;
template <typename T> inline constexpr size_t mat_rows_v = mat_traits<std::remove_cvref_t<T> >::rows;
template <typename T> inline constexpr size_t mat_cols_v = mat_traits<std::remove_cvref_t<T> >::cols;
template <typename T> inline constexpr storage_order_t mat_storage_order_v = mat_traits<std::remove_cvref_t<T> >::storage_order;
template <typename T> using mat_value_t = typename mat_traits<std::remove_cvref_t<T> >::value_type;

// MARK: detail
namespace mat_detail
{
template <typename M, typename F>
constexpr auto map1(const M& m, F f) noexcept
{
    using E = std::remove_cvref_t<decltype(f(m(0, 0)))>;
    mat_t<E, mat_traits<M>::rows, mat_traits<M>::cols, mat_traits<M>::storage_order> r;
    for (size_t i = 0; i < mat_traits<M>::rows; ++i)
        for (size_t j = 0; j < mat_traits<M>::cols; ++j)
            r(i, j) = f(m(i, j));
    return r;
}
template <typename A, typename B, typename F>
    requires (mat_traits<A>::storage_order == mat_traits<B>::storage_order)
constexpr auto map2(const A& a, const B& b, F f) noexcept
{
    static_assert(mat_traits<A>::rows == mat_traits<B>::rows, "mat: rows mismatch");
    static_assert(mat_traits<A>::cols == mat_traits<B>::cols, "mat: cols mismatch");
    using E = std::remove_cvref_t<decltype(f(a(0, 0), b(0, 0)))>;
    mat_t<E, mat_traits<A>::rows, mat_traits<A>::cols, mat_traits<A>::storage_order> r;
    for (size_t i = 0; i < mat_traits<A>::rows; ++i)
        for (size_t j = 0; j < mat_traits<A>::cols; ++j)
            r(i, j) = f(a(i, j), b(i, j));
    return r;
}
template <typename A, arithmetic S, typename F>
constexpr auto map2s(const A& a, S s, F f) noexcept
{
    using E = std::remove_cvref_t<decltype(f(a(0, 0), s))>;
    mat_t<E, mat_traits<A>::rows, mat_traits<A>::cols, mat_traits<A>::storage_order> r;
    for (size_t i = 0; i < mat_traits<A>::rows; ++i)
        for (size_t j = 0; j < mat_traits<A>::cols; ++j)
            r(i, j) = f(a(i, j), s);
    return r;
}
template <typename A, typename B, typename C, typename F>
    requires (mat_traits<A>::storage_order == mat_traits<B>::storage_order) && (mat_traits<A>::storage_order == mat_traits<C>::storage_order)
constexpr auto map3(const A& a, const B& b, const C& c, F f) noexcept
{
    static_assert(mat_traits<A>::rows == mat_traits<B>::rows, "mat: rows mismatch");
    static_assert(mat_traits<A>::cols == mat_traits<B>::cols, "mat: cols mismatch");
    static_assert(mat_traits<A>::rows == mat_traits<C>::rows, "mat: rows mismatch");
    static_assert(mat_traits<A>::cols == mat_traits<C>::cols, "mat: cols mismatch");
    using E = std::remove_cvref_t<decltype(f(a(0, 0), b(0, 0), c(0, 0)))>;
    mat_t<E, mat_traits<A>::rows, mat_traits<A>::cols, mat_traits<A>::storage_order> r;
    for (size_t i = 0; i < mat_traits<A>::rows; ++i)
        for (size_t j = 0; j < mat_traits<A>::cols; ++j)
            r(i, j) = f(a(i, j), b(i, j), c(i, j));
    return r;
}
template <typename A, typename B, arithmetic S, typename F>
    requires (mat_traits<A>::storage_order == mat_traits<B>::storage_order)
constexpr auto map3s(const A& a, const B& b, S s, F f) noexcept
{
    static_assert(mat_traits<A>::rows == mat_traits<B>::rows, "mat: rows mismatch");
    static_assert(mat_traits<A>::cols == mat_traits<B>::cols, "mat: cols mismatch");
    using E = std::remove_cvref_t<decltype(f(a(0, 0), b(0, 0), s))>;
    mat_t<E, mat_traits<A>::rows, mat_traits<A>::cols, mat_traits<A>::storage_order> r;
    for (size_t i = 0; i < mat_traits<A>::rows; ++i)
        for (size_t j = 0; j < mat_traits<A>::cols; ++j)
            r(i, j) = f(a(i, j), b(i, j), s);
    return r;
}
template <arithmetic T, arithmetic U, size_t R, size_t C, storage_order_t Order>
constexpr auto mat_cast(const mat_t<U, R, C, Order>& m) noexcept
{
    mat_t<T, R, C, Order> r;
    for (size_t i = 0; i < R; ++i)
        for (size_t j = 0; j < C; ++j)
            r(i, j) = math_detail::make_num<T>(m(i, j));
    return r;
}
template <typename M>
constexpr auto frobenius_sq(const M& m) noexcept
{
    using F = math_detail::promote_t<typename mat_traits<M>::value_type>;
    F acc = F{ 0 };
    for (size_t i = 0; i < mat_traits<M>::rows; ++i)
        for (size_t j = 0; j < mat_traits<M>::cols; ++j)
        {
            const F v = static_cast<F>(m(i, j));
            acc += v * v;
        }
    return acc;
}
}

// MARK: abs / sign / fract / trunc
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto abs(const mat_t<T, R, C, Order>& m) noexcept
{
    return mat_detail::map1(m, [](auto x) { return ::kawaii_internal::mth::abs(x); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto sign(const mat_t<T, R, C, Order>& m) noexcept
{
    return mat_detail::map1(m, [](auto x) { return ::kawaii_internal::mth::sign(x); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto fract(const mat_t<T, R, C, Order>& m) noexcept
{
    return mat_detail::map1(m, [](auto x) { return ::kawaii_internal::mth::fract(x); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto frac(const mat_t<T, R, C, Order>& m) noexcept
{
    return mat_detail::map1(m, [](auto x) { return ::kawaii_internal::mth::frac(x); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto trunc(const mat_t<T, R, C, Order>& m) noexcept
{
    return mat_detail::map1(m, [](auto x) { return ::kawaii_internal::mth::trunc(x); });
}

// MARK: floor / ceil / round
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto floor(const mat_t<T, R, C, Order>& m) noexcept
{
    return mat_detail::map1(m, [](auto x) { return ::kawaii_internal::mth::floor(x); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto ceil(const mat_t<T, R, C, Order>& m) noexcept
{
    return mat_detail::map1(m, [](auto x) { return ::kawaii_internal::mth::ceil(x); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto round(const mat_t<T, R, C, Order>& m) noexcept
{
    return mat_detail::map1(m, [](auto x) { return ::kawaii_internal::mth::round(x); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto roundeven(const mat_t<T, R, C, Order>& m) noexcept
{
    return mat_detail::map1(m, [](auto x) { return ::kawaii_internal::mth::roundeven(x); });
}

// MARK: min / max
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U>
constexpr auto min(const mat_t<T, R, C, Order>& a, const mat_t<U, R, C, Order>& b) noexcept
{
    return mat_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::min(x, y); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U>
constexpr auto min(const mat_t<T, R, C, Order>& a, U b) noexcept
{
    return mat_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::min(x, y); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U>
constexpr auto min(U a, const mat_t<T, R, C, Order>& b) noexcept
{
    return mat_detail::map2s(b, a, [](auto x, auto y) { return ::kawaii_internal::mth::min(y, x); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U>
constexpr auto max(const mat_t<T, R, C, Order>& a, const mat_t<U, R, C, Order>& b) noexcept
{
    return mat_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::max(x, y); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U>
constexpr auto max(const mat_t<T, R, C, Order>& a, U b) noexcept
{
    return mat_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::max(x, y); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U>
constexpr auto max(U a, const mat_t<T, R, C, Order>& b) noexcept
{
    return mat_detail::map2s(b, a, [](auto x, auto y) { return ::kawaii_internal::mth::max(y, x); });
}

// MARK: range / interp
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic L, arithmetic H>
constexpr auto clamp(const mat_t<T, R, C, Order>& m, L lo, H hi) noexcept
{
    assert(lo <= hi && "clamp: lo must be <= hi");
    return min(max(m, lo), hi);
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U, arithmetic V>
constexpr auto clamp(const mat_t<T, R, C, Order>& m, const mat_t<U, R, C, Order>& lo, const mat_t<V, R, C, Order>& hi) noexcept
{
    return min(max(m, lo), hi);
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U, arithmetic V>
constexpr auto lerp(const mat_t<T, R, C, Order>& a, const mat_t<U, R, C, Order>& b, const mat_t<V, R, C, Order>& t) noexcept
{
    return mat_detail::map3(a, b, t, [](auto x, auto y, auto z) { return ::kawaii_internal::mth::lerp(x, y, z); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U, arithmetic V>
constexpr auto lerp(const mat_t<T, R, C, Order>& a, const mat_t<U, R, C, Order>& b, V t) noexcept
{
    return mat_detail::map3s(a, b, t, [](auto x, auto y, auto z) { return ::kawaii_internal::mth::lerp(x, y, z); });
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto saturate(const mat_t<T, R, C, Order>& m) noexcept
{
    return mat_detail::map1(m, [](auto x) { return ::kawaii_internal::mth::saturate(x); });
}

// MARK: approx_equal / is
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U>
constexpr bool approx_equal(const mat_t<T, R, C, Order>& a, const mat_t<U, R, C, Order>& b) noexcept
{
    for (size_t i = 0; i < R; ++i)
        for (size_t j = 0; j < C; ++j)
            if (!::kawaii_internal::mth::approx_equal(a(i, j), b(i, j)))
                return false;
    return true;
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U, arithmetic E>
constexpr bool approx_equal(const mat_t<T, R, C, Order>& a, const mat_t<U, R, C, Order>& b, E eps) noexcept
{
    for (size_t i = 0; i < R; ++i)
        for (size_t j = 0; j < C; ++j)
            if (!::kawaii_internal::mth::approx_equal(a(i, j), b(i, j), eps))
                return false;
    return true;
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr bool any_nan(const mat_t<T, R, C, Order>& m) noexcept
{
    for (size_t i = 0; i < R * C; ++i)
        if (::kawaii_internal::mth::isnan(m.at(i)))
            return true;
    return false;
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr bool all_finite(const mat_t<T, R, C, Order>& m) noexcept
{
    for (size_t i = 0; i < R * C; ++i)
        if (!::kawaii_internal::mth::isfinite(m.at(i)))
            return false;
    return true;
}

// MARK: multiply
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U, size_t K>
constexpr auto multiply(const mat_t<T, R, C, Order>& a, const mat_t<U, C, K, Order>& b) noexcept
{
    using E = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<E>;
    mat_t<E, R, K, Order> r;
    for (size_t i = 0; i < R; ++i)
        for (size_t j = 0; j < K; ++j)
        {
            F acc = F{ 0 };
            for (size_t k = 0; k < C; ++k)
                acc += static_cast<F>(a(i, k)) * static_cast<F>(b(k, j));
            r(i, j) = math_detail::make_num<E>(acc);
        }
    return r;
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U>
constexpr auto multiply(const mat_t<T, R, C, Order>& m, const vec_t<U, C>& v) noexcept
{
    using E = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<E>;
    vec_t<E, R> r;
    for (size_t i = 0; i < R; ++i)
    {
        F acc = F{ 0 };
        for (size_t j = 0; j < C; ++j)
            acc += static_cast<F>(m(i, j)) * static_cast<F>(v[j]);
        r[i] = math_detail::make_num<E>(acc);
    }
    return r;
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order, arithmetic U>
constexpr auto multiply(const vec_t<U, R>& v, const mat_t<T, R, C, Order>& m) noexcept
{
    using E = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<E>;
    vec_t<E, C> r;
    for (size_t j = 0; j < C; ++j)
    {
        F acc = F{ 0 };
        for (size_t i = 0; i < R; ++i)
            acc += static_cast<F>(v[i]) * static_cast<F>(m(i, j));
        r[j] = math_detail::make_num<E>(acc);
    }
    return r;
}

// MARK: transpose
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto transpose(const mat_t<T, R, C, Order>& m) noexcept
{
    mat_t<T, C, R, Order> r;
    for (size_t i = 0; i < R; ++i)
        for (size_t j = 0; j < C; ++j)
            r(j, i) = m(i, j);
    return r;
}

// MARK: storage order
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto to_col_major(const mat_t<T, R, C, Order>& m) noexcept -> mat_t<T, R, C, storage_order_col_major>
{
    mat_t<T, R, C, storage_order_col_major> r;
    for (size_t i = 0; i < R; ++i)
        for (size_t j = 0; j < C; ++j)
            r(i, j) = m(i, j);
    return r;
}
template <arithmetic T, size_t R, size_t C, storage_order_t Order>
constexpr auto to_row_major(const mat_t<T, R, C, Order>& m) noexcept -> mat_t<T, R, C, storage_order_row_major>
{
    mat_t<T, R, C, storage_order_row_major> r;
    for (size_t i = 0; i < R; ++i)
        for (size_t j = 0; j < C; ++j)
            r(i, j) = m(i, j);
    return r;
}

// MARK: identity / diagonal
template <arithmetic T, size_t N, storage_order_t Order = storage_order_col_major>
constexpr auto identity() noexcept
{
    mat_t<T, N, N, Order> r;
    for (size_t i = 0; i < N; ++i)
        r(i, i) = T{ 1 };
    return r;
}
template <arithmetic T, size_t N, storage_order_t Order = storage_order_col_major>
constexpr auto diagonal(const vec_t<T, N>& v) noexcept
{
    mat_t<T, N, N, Order> r;
    for (size_t i = 0; i < N; ++i)
        r(i, i) = v[i];
    return r;
}

// MARK: determinant / trace
template <arithmetic T, size_t N, storage_order_t Order>
constexpr auto determinant(const mat_t<T, N, N, Order>& m) noexcept
{
    using F = math_detail::promote_t<T>;
    std::array<F, N * N> a{};
    for (size_t i = 0; i < N; ++i)
        for (size_t j = 0; j < N; ++j)
            a[i * N + j] = static_cast<F>(m(i, j));

    F det = F{ 1 };
    for (size_t col = 0; col < N; ++col)
    {
        size_t pivot = col;
        F best = ::kawaii_internal::mth::abs(a[col * N + col]);
        for (size_t row = col + 1; row < N; ++row)
        {
            const F v = ::kawaii_internal::mth::abs(a[row * N + col]);
            if (v > best) { best = v; pivot = row; }
        }
        if (best == F{ 0 }) return math_detail::make_num<T>(F{ 0 });
        if (pivot != col)
        {
            for (size_t k = 0; k < N; ++k)
            {
                const F t = a[col * N + k];
                a[col * N + k] = a[pivot * N + k];
                a[pivot * N + k] = t;
            }
            det = -det;
        }
        det *= a[col * N + col];
        for (size_t row = col + 1; row < N; ++row)
        {
            const F factor = a[row * N + col] / a[col * N + col];
            if (factor == F{ 0 }) continue;
            for (size_t k = col; k < N; ++k)
                a[row * N + k] -= factor * a[col * N + k];
        }
    }
    return math_detail::make_num<T>(det);
}
template <arithmetic T, size_t N, storage_order_t Order>
constexpr auto trace(const mat_t<T, N, N, Order>& m) noexcept
{
    using F = math_detail::promote_t<T>;
    F acc = F{ 0 };
    for (size_t i = 0; i < N; ++i)
        acc += static_cast<F>(m(i, i));
    return math_detail::make_num<T>(acc);
}

// MARK: inverse
template <arithmetic T, size_t N, storage_order_t Order>
constexpr auto inverse(const mat_t<T, N, N, Order>& m) noexcept
{
    using F = math_detail::promote_t<T>;
    constexpr size_t W = N * 2;
    std::array<F, N * W> a{};
    for (size_t i = 0; i < N; ++i)
    {
        for (size_t j = 0; j < N; ++j)
            a[i * W + j] = static_cast<F>(m(i, j));
        a[i * W + N + i] = F{ 1 };
    }

    for (size_t col = 0; col < N; ++col)
    {
        size_t pivot = col;
        F best = ::kawaii_internal::mth::abs(a[col * W + col]);
        for (size_t row = col + 1; row < N; ++row)
        {
            const F v = ::kawaii_internal::mth::abs(a[row * W + col]);
            if (v > best) { best = v; pivot = row; }
        }
        if (best == F{ 0 })
        {
            assert(false && "inverse: singular matrix");
            return mat_t<T, N, N, Order>{};
        }
        if (pivot != col)
        {
            for (size_t k = 0; k < W; ++k)
            {
                const F t = a[col * W + k];
                a[col * W + k] = a[pivot * W + k];
                a[pivot * W + k] = t;
            }
        }
        const F inv_pivot = F{ 1 } / a[col * W + col];
        for (size_t k = 0; k < W; ++k)
            a[col * W + k] *= inv_pivot;
        for (size_t row = 0; row < N; ++row)
        {
            if (row == col) continue;
            const F factor = a[row * W + col];
            if (factor == F{ 0 }) continue;
            for (size_t k = 0; k < W; ++k)
                a[row * W + k] -= factor * a[col * W + k];
        }
    }

    mat_t<T, N, N, Order> r;
    for (size_t i = 0; i < N; ++i)
        for (size_t j = 0; j < N; ++j)
            r(i, j) = math_detail::make_num<T>(a[i * W + N + j]);
    return r;
}

// MARK: normal_matrix
template <arithmetic T, storage_order_t Order>
constexpr auto normal_matrix(const mat_t<T, 3, 3, Order>& m) noexcept
{
    return transpose(inverse(m));
}
template <arithmetic T, storage_order_t Order>
constexpr auto normal_matrix(const mat_t<T, 4, 4, Order>& m) noexcept
{
    mat_t<T, 3, 3, Order> u;
    for (size_t r = 0; r < 3; ++r)
        for (size_t c = 0; c < 3; ++c)
            u(r, c) = m(r, c);
    return transpose(inverse(u));
}

// MARK: sqrt / exp / ln / pow
template <arithmetic T, size_t N, storage_order_t Order>
constexpr auto sqrt(const mat_t<T, N, N, Order>& m) noexcept
{
    using F = math_detail::promote_t<T>;
    const mat_t<F, N, N, Order> a = mat_detail::mat_cast<F>(m);
    mat_t<F, N, N, Order> x = identity<F, N, Order>();
    for (int i = 0; i < 24; ++i)
        x = (x + multiply(a, inverse(x))) * F{ 0.5 };
    return mat_detail::mat_cast<T>(x);
}
template <arithmetic T, size_t N, storage_order_t Order>
constexpr auto exp(const mat_t<T, N, N, Order>& m) noexcept
{
    using F = math_detail::promote_t<T>;
    const mat_t<F, N, N, Order> a = mat_detail::mat_cast<F>(m);

    F norm = ::kawaii_internal::mth::sqrt(mat_detail::frobenius_sq(a));
    F scale = F{ 1 };
    int squarings = 0;
    while (norm > F{ 0.5 })
    {
        norm *= F{ 0.5 };
        scale *= F{ 0.5 };
        ++squarings;
    }

    const mat_t<F, N, N, Order> b = a * scale;
    mat_t<F, N, N, Order> sum = identity<F, N, Order>();
    mat_t<F, N, N, Order> term = identity<F, N, Order>();
    for (int k = 1; k <= 16; ++k)
    {
        term = multiply(term, b) * (F{ 1 } / static_cast<F>(k));
        sum = sum + term;
    }
    for (int i = 0; i < squarings; ++i)
        sum = multiply(sum, sum);
    return mat_detail::mat_cast<T>(sum);
}
template <arithmetic T, size_t N, storage_order_t Order>
constexpr auto ln(const mat_t<T, N, N, Order>& m) noexcept
{
    using F = math_detail::promote_t<T>;
    mat_t<F, N, N, Order> a = mat_detail::mat_cast<F>(m);
    const mat_t<F, N, N, Order> eye = identity<F, N, Order>();

    int roots = 0;
    while (::kawaii_internal::mth::sqrt(mat_detail::frobenius_sq(a - eye)) > F{ 0.5 } && roots < 16)
    {
        a = sqrt(a);
        ++roots;
    }

    const mat_t<F, N, N, Order> x = multiply(a - eye, inverse(a + eye));
    const mat_t<F, N, N, Order> x2 = multiply(x, x);
    mat_t<F, N, N, Order> sum = x;
    mat_t<F, N, N, Order> term = x;
    for (int k = 1; k <= 8; ++k)
    {
        term = multiply(term, x2);
        sum = sum + term * (F{ 1 } / static_cast<F>(2 * k + 1));
    }
    F scale = F{ 2 };
    for (int i = 0; i < roots; ++i)
        scale *= F{ 2 };
    return mat_detail::mat_cast<T>(sum * scale);
}
template <arithmetic T, size_t N, storage_order_t Order, arithmetic U>
constexpr auto pow(const mat_t<T, N, N, Order>& m, U exponent) noexcept
{
    using F = math_detail::promote_t<T>;
    if constexpr (std::is_integral_v<U>)
    {
        const long long e = static_cast<long long>(exponent);
        const bool negative = (e < 0);
        unsigned long long n = negative
            ? static_cast<unsigned long long>(-(e + 1)) + 1ull
            : static_cast<unsigned long long>(e);

        mat_t<F, N, N, Order> base = mat_detail::mat_cast<F>(m);
        mat_t<F, N, N, Order> result = identity<F, N, Order>();
        while (n > 0ull)
        {
            if ((n & 1ull) != 0ull) result = multiply(result, base);
            n >>= 1;
            if (n > 0ull) base = multiply(base, base);
        }
        if (negative) result = inverse(result);
        return mat_detail::mat_cast<T>(result);
    }
    else
    {
        const F p = static_cast<F>(exponent);
        return mat_detail::mat_cast<T>(exp(mat_detail::mat_cast<F>(ln(m)) * p));
    }
}

// MARK: translation / scaling
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto translation(const vec_t<T, 3>& t) noexcept
{
    mat_t<T, 4, 4, Order> r;
    r(0, 0) = T{ 1 };
    r(1, 1) = T{ 1 };
    r(2, 2) = T{ 1 };
    r(3, 3) = T{ 1 };
    r(0, 3) = t[0];
    r(1, 3) = t[1];
    r(2, 3) = t[2];
    return r;
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto scaling(const vec_t<T, 3>& s) noexcept
{
    mat_t<T, 4, 4, Order> r;
    r(0, 0) = s[0];
    r(1, 1) = s[1];
    r(2, 2) = s[2];
    r(3, 3) = T{ 1 };
    return r;
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto scaling(T s) noexcept { return scaling<T, Order>(vec_t<T, 3>{ s, s, s }); }
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto translation(const vec_t<T, 2>& t) noexcept
{
    mat_t<T, 3, 3, Order> r;
    r(0, 0) = T{ 1 };
    r(1, 1) = T{ 1 };
    r(2, 2) = T{ 1 };
    r(0, 2) = t[0];
    r(1, 2) = t[1];
    return r;
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto scaling(const vec_t<T, 2>& s) noexcept
{
    mat_t<T, 3, 3, Order> r;
    r(0, 0) = s[0];
    r(1, 1) = s[1];
    r(2, 2) = T{ 1 };
    return r;
}

// MARK: rotation
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto rotation(const vec_t<T, 3>& axis, T angle) noexcept
{
    using F = math_detail::promote_t<T>;
    const F x = static_cast<F>(axis[0]);
    const F y = static_cast<F>(axis[1]);
    const F z = static_cast<F>(axis[2]);
    const F len = ::kawaii_internal::mth::sqrt(x * x + y * y + z * z);
    const F ux = x / len;
    const F uy = y / len;
    const F uz = z / len;
    const F c = ::kawaii_internal::mth::cos(static_cast<F>(angle));
    const F s = ::kawaii_internal::mth::sin(static_cast<F>(angle));
    const F ic = F{ 1 } - c;

    mat_t<T, 4, 4, Order> r;
    r(0, 0) = math_detail::make_num<T>(c + ux * ux * ic);
    r(0, 1) = math_detail::make_num<T>(ux * uy * ic - uz * s);
    r(0, 2) = math_detail::make_num<T>(ux * uz * ic + uy * s);
    r(1, 0) = math_detail::make_num<T>(uy * ux * ic + uz * s);
    r(1, 1) = math_detail::make_num<T>(c + uy * uy * ic);
    r(1, 2) = math_detail::make_num<T>(uy * uz * ic - ux * s);
    r(2, 0) = math_detail::make_num<T>(uz * ux * ic - uy * s);
    r(2, 1) = math_detail::make_num<T>(uz * uy * ic + ux * s);
    r(2, 2) = math_detail::make_num<T>(c + uz * uz * ic);
    r(3, 3) = T{ 1 };
    return r;
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto rotation(T angle) noexcept
{
    using F = math_detail::promote_t<T>;
    const F c = ::kawaii_internal::mth::cos(static_cast<F>(angle));
    const F s = ::kawaii_internal::mth::sin(static_cast<F>(angle));

    mat_t<T, 3, 3, Order> r;
    r(0, 0) = math_detail::make_num<T>(c);
    r(0, 1) = math_detail::make_num<T>(-s);
    r(1, 0) = math_detail::make_num<T>(s);
    r(1, 1) = math_detail::make_num<T>(c);
    r(2, 2) = T{ 1 };
    return r;
}

// MARK: projection
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto orthographic(
    T left, T right, T bottom, T top
) noexcept
{
    using F = math_detail::promote_t<T>;
    const F l = static_cast<F>(left);
    const F r_ = static_cast<F>(right);
    const F b = static_cast<F>(bottom);
    const F t = static_cast<F>(top);
    const F rl = r_ - l;
    const F tb = t - b;

    mat_t<T, 3, 3, Order> m;
    m(0, 0) = math_detail::make_num<T>(F{ 2 } / rl);
    m(0, 2) = math_detail::make_num<T>(-(r_ + l) / rl);
    m(1, 1) = math_detail::make_num<T>(F{ 2 } / tb);
    m(1, 2) = math_detail::make_num<T>(-(t + b) / tb);
    m(2, 2) = T{ 1 };
    return m;
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto perspective(
    T fov_y, T aspect, T near_plane, T far_plane,
    handedness_t hand = handedness_right,
    depth_range_t depth = depth_range_zero_to_one,
    y_axis_t yaxis = y_axis_up
) noexcept
{
    using F = math_detail::promote_t<T>;
    const F n = static_cast<F>(near_plane);
    const F f = static_cast<F>(far_plane);
    const F a = static_cast<F>(aspect);
    const F t = F{ 1 } / ::kawaii_internal::mth::tan(static_cast<F>(fov_y) / F{ 2 });
    const F ys = (yaxis == y_axis_up) ? F{ 1 } : F{ -1 };
    const bool rh = (hand == handedness_right);
    const bool z01 = (depth == depth_range_zero_to_one);
    const F d = f - n;

    mat_t<T, 4, 4, Order> r;
    r(0, 0) = math_detail::make_num<T>(t / a);
    r(1, 1) = math_detail::make_num<T>(t * ys);
    r(2, 2) = math_detail::make_num<T>((z01 ? (rh ? -f : f) : (rh ? -(f + n) : (f + n))) / d);
    r(2, 3) = math_detail::make_num<T>((z01 ? -f * n : F{ -2 } * f * n) / d);
    r(3, 2) = math_detail::make_num<T>(rh ? F{ -1 } : F{ 1 });
    return r;
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto orthographic(
    T left, T right, T bottom, T top, T near_plane, T far_plane,
    handedness_t hand = handedness_right,
    depth_range_t depth = depth_range_zero_to_one,
    y_axis_t yaxis = y_axis_up
) noexcept
{
    using F = math_detail::promote_t<T>;
    const F l = static_cast<F>(left);
    const F r_ = static_cast<F>(right);
    const F b = static_cast<F>(bottom);
    const F t = static_cast<F>(top);
    const F n = static_cast<F>(near_plane);
    const F f = static_cast<F>(far_plane);
    const F rl = r_ - l;
    const F tb = t - b;
    const F ys = (yaxis == y_axis_up) ? F{ 1 } : F{ -1 };
    const bool rh = (hand == handedness_right);
    const bool z01 = (depth == depth_range_zero_to_one);
    const F d = f - n;

    mat_t<T, 4, 4, Order> m;
    m(0, 0) = math_detail::make_num<T>(F{ 2 } / rl);
    m(0, 3) = math_detail::make_num<T>(-(r_ + l) / rl);
    m(1, 1) = math_detail::make_num<T>(ys * F{ 2 } / tb);
    m(1, 3) = math_detail::make_num<T>(-ys * (t + b) / tb);
    m(2, 2) = math_detail::make_num<T>((z01 ? (rh ? -F{ 1 } : F{ 1 }) : (rh ? F{ -2 } : F{ 2 })) / d);
    m(2, 3) = math_detail::make_num<T>((z01 ? -n : -(f + n)) / d);
    m(3, 3) = T{ 1 };
    return m;
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto frustum(
    T left, T right, T bottom, T top, T near_plane, T far_plane,
    handedness_t hand = handedness_right,
    depth_range_t depth = depth_range_zero_to_one,
    y_axis_t yaxis = y_axis_up
) noexcept
{
    using F = math_detail::promote_t<T>;
    const F l = static_cast<F>(left);
    const F r_ = static_cast<F>(right);
    const F b = static_cast<F>(bottom);
    const F t = static_cast<F>(top);
    const F n = static_cast<F>(near_plane);
    const F f = static_cast<F>(far_plane);
    const F rl = r_ - l;
    const F tb = t - b;
    const F ys = (yaxis == y_axis_up) ? F{ 1 } : F{ -1 };
    const bool rh = (hand == handedness_right);
    const bool z01 = (depth == depth_range_zero_to_one);
    const F d = f - n;

    mat_t<T, 4, 4, Order> m;
    m(0, 0) = math_detail::make_num<T>(F{ 2 } * n / rl);
    m(0, 2) = math_detail::make_num<T>((rh ? (r_ + l) : -(r_ + l)) / rl);
    m(1, 1) = math_detail::make_num<T>(ys * F{ 2 } * n / tb);
    m(1, 2) = math_detail::make_num<T>(ys * (rh ? (t + b) : -(t + b)) / tb);
    m(2, 2) = math_detail::make_num<T>((z01 ? (rh ? -f : f) : (rh ? -(f + n) : (f + n))) / d);
    m(2, 3) = math_detail::make_num<T>((z01 ? -f * n : F{ -2 } * f * n) / d);
    m(3, 2) = math_detail::make_num<T>(rh ? F{ -1 } : F{ 1 });
    return m;
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto perspective_infinite(
    T fov_y, T aspect, T near_plane,
    handedness_t hand = handedness_right,
    depth_range_t depth = depth_range_zero_to_one,
    y_axis_t yaxis = y_axis_up
) noexcept
{
    using F = math_detail::promote_t<T>;
    const F n = static_cast<F>(near_plane);
    const F a = static_cast<F>(aspect);
    const F t = F{ 1 } / ::kawaii_internal::mth::tan(static_cast<F>(fov_y) / F{ 2 });
    const F ys = (yaxis == y_axis_up) ? F{ 1 } : F{ -1 };
    const bool rh = (hand == handedness_right);
    const bool z01 = (depth == depth_range_zero_to_one);

    mat_t<T, 4, 4, Order> r;
    r(0, 0) = math_detail::make_num<T>(t / a);
    r(1, 1) = math_detail::make_num<T>(t * ys);
    r(2, 2) = math_detail::make_num<T>(rh ? F{ -1 } : F{ 1 });
    r(2, 3) = math_detail::make_num<T>(z01 ? -n : F{ -2 } * n);
    r(3, 2) = math_detail::make_num<T>(rh ? F{ -1 } : F{ 1 });
    return r;
}

// MARK: look_at
template <arithmetic T, storage_order_t Order>
constexpr void camera_basis(
    const mat_t<T, 4, 4, Order>& view,
    vec3_t<T>* right,
    vec3_t<T>* up,
    vec3_t<T>* back
) noexcept
{
    if (right != nullptr)
        *right = vec3_t<T> { view(0, 0), view(0, 1), view(0, 2) };
    if (up != nullptr)
        *up = vec3_t<T> { view(1, 0), view(1, 1), view(1, 2) };
    if (back != nullptr)
        *back = vec3_t<T> { view(2, 0), view(2, 1), view(2, 2) };
}
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto look_at(
    const vec_t<T, 3>& eye, const vec_t<T, 3>& center, const vec_t<T, 3>& up,
    handedness_t hand = handedness_right,
    y_axis_t yaxis = y_axis_up
) noexcept
{
    using F = math_detail::promote_t<T>;
    const vec_t<F, 3> e { static_cast<F>(eye[0]), static_cast<F>(eye[1]), static_cast<F>(eye[2]) };
    const vec_t<F, 3> c { static_cast<F>(center[0]), static_cast<F>(center[1]), static_cast<F>(center[2]) };
    const vec_t<F, 3> u { static_cast<F>(up[0]), static_cast<F>(up[1]), static_cast<F>(up[2]) };
    const bool rh = (hand == handedness_right);
    const F ys = (yaxis == y_axis_up) ? F{ 1 } : F{ -1 };

    const vec_t<F, 3> f = ::kawaii_internal::mth::normalize(c - e);
    const vec_t<F, 3> s = rh
        ? ::kawaii_internal::mth::normalize(::kawaii_internal::mth::cross(f, u))
        : ::kawaii_internal::mth::normalize(::kawaii_internal::mth::cross(u, f));
    const vec_t<F, 3> v = rh
        ? ::kawaii_internal::mth::cross(s, f)
        : ::kawaii_internal::mth::cross(f, s);
    const vec_t<F, 3> w = rh ? -f : f;

    mat_t<T, 4, 4, Order> m;
    m(0, 0) = math_detail::make_num<T>(s[0]);
    m(0, 1) = math_detail::make_num<T>(s[1]);
    m(0, 2) = math_detail::make_num<T>(s[2]);
    m(0, 3) = math_detail::make_num<T>(-::kawaii_internal::mth::dot(s, e));
    m(1, 0) = math_detail::make_num<T>(ys * v[0]);
    m(1, 1) = math_detail::make_num<T>(ys * v[1]);
    m(1, 2) = math_detail::make_num<T>(ys * v[2]);
    m(1, 3) = math_detail::make_num<T>(-ys * ::kawaii_internal::mth::dot(v, e));
    m(2, 0) = math_detail::make_num<T>(w[0]);
    m(2, 1) = math_detail::make_num<T>(w[1]);
    m(2, 2) = math_detail::make_num<T>(w[2]);
    m(2, 3) = math_detail::make_num<T>(-::kawaii_internal::mth::dot(w, e));
    m(3, 3) = T{ 1 };
    return m;
}

// MARK: viewport
template <arithmetic T>
struct viewport_t final
{
    vec2_t<T> offset { T{ 0 }, T{ 0 } };
    vec2_t<T> size { T{ 1 }, T{ 1 } };
    T near { T{ 0 } };
    T far { T{ 1 } };
};

// MARK: project / unproject
template <arithmetic T, storage_order_t Order>
constexpr auto project_ndc(
    const mat_t<T, 4, 4, Order>& view_projection, const vec3_t<T>& world
) noexcept -> vec3_t<T>
{
    using F = math_detail::promote_t<T>;
    const vec4_t<T> clip = ::kawaii_internal::mth::multiply(view_projection, vec4_t<T>{ world[0], world[1], world[2], T{ 1 } });
    const F w = static_cast<F>(clip[3]);
    const F k = (::kawaii_internal::mth::abs(w) > constant::epsilon<F>) ? F{ 1 } / w : F{ 0 };
    return vec3_t<T>{
        math_detail::make_num<T>(static_cast<F>(clip[0]) * k),
        math_detail::make_num<T>(static_cast<F>(clip[1]) * k),
        math_detail::make_num<T>(static_cast<F>(clip[2]) * k)
    };
}
template <arithmetic T, storage_order_t Order>
constexpr auto unproject_ndc(
    const mat_t<T, 4, 4, Order>& inverse_view_projection, const vec3_t<T>& ndc
) noexcept -> vec3_t<T>
{
    using F = math_detail::promote_t<T>;
    const vec4_t<T> clip = ::kawaii_internal::mth::multiply(inverse_view_projection, vec4_t<T>{ ndc[0], ndc[1], ndc[2], T{ 1 } });
    const F w = static_cast<F>(clip[3]);
    const F k = (::kawaii_internal::mth::abs(w) > constant::epsilon<F>) ? F{ 1 } / w : F{ 0 };
    return vec3_t<T>{
        math_detail::make_num<T>(static_cast<F>(clip[0]) * k),
        math_detail::make_num<T>(static_cast<F>(clip[1]) * k),
        math_detail::make_num<T>(static_cast<F>(clip[2]) * k)
    };
}
template <arithmetic T>
constexpr auto to_window(
    const vec3_t<T>& ndc, const viewport_t<T>& vp, depth_range_t range
) noexcept -> vec3_t<T>
{
    using F = math_detail::promote_t<T>;
    const F x = static_cast<F>(vp.offset[0]) +
        (static_cast<F>(ndc[0]) * F{ 0.5 } + F{ 0.5 }) * static_cast<F>(vp.size[0]);
    const F y = static_cast<F>(vp.offset[1]) +
        (static_cast<F>(ndc[1]) * F{ 0.5 } + F{ 0.5 }) * static_cast<F>(vp.size[1]);
    const F z01 = (range == depth_range_zero_to_one)
        ? static_cast<F>(ndc[2])
        : static_cast<F>(ndc[2]) * F{ 0.5 } + F{ 0.5 };
    const F z = static_cast<F>(vp.near) + z01 * (static_cast<F>(vp.far) - static_cast<F>(vp.near));
    return vec3_t<T>{
        math_detail::make_num<T>(x),
        math_detail::make_num<T>(y),
        math_detail::make_num<T>(z)
    };
}
template <arithmetic T>
constexpr auto to_window(const vec3_t<T>& ndc, const viewport_t<T>& vp) noexcept -> vec3_t<T>
{
    return ::kawaii_internal::mth::to_window(ndc, vp, depth_range_zero_to_one);
}
template <arithmetic T>
constexpr auto from_window(const vec3_t<T>& window, const viewport_t<T>& vp, depth_range_t range) noexcept -> vec3_t<T>
{
    using F = math_detail::promote_t<T>;
    const F sw = static_cast<F>(vp.size[0]);
    const F sh = static_cast<F>(vp.size[1]);
    const F sd = static_cast<F>(vp.far) - static_cast<F>(vp.near);
    const F x = (sw != F{ 0 })
        ? (static_cast<F>(window[0]) - static_cast<F>(vp.offset[0])) / sw * F{ 2 } - F{ 1 }
        : F{ 0 };
    const F y = (sh != F{ 0 })
        ? (static_cast<F>(window[1]) - static_cast<F>(vp.offset[1])) / sh * F{ 2 } - F{ 1 }
        : F{ 0 };
    const F z01 = (sd != F{ 0 })
        ? (static_cast<F>(window[2]) - static_cast<F>(vp.near)) / sd
        : F{ 0 };
    const F z = (range == depth_range_zero_to_one) ? z01 : z01 * F{ 2 } - F{ 1 };
    return vec3_t<T>{
        math_detail::make_num<T>(x),
        math_detail::make_num<T>(y),
        math_detail::make_num<T>(z)
    };
}
template <arithmetic T>
constexpr auto from_window(const vec3_t<T>& window, const viewport_t<T>& vp) noexcept -> vec3_t<T>
{
    return ::kawaii_internal::mth::from_window(window, vp, depth_range_zero_to_one);
}
template <arithmetic T, storage_order_t Order>
constexpr auto project(
    const mat_t<T, 4, 4, Order>& view_projection, const vec3_t<T>& world,
    const viewport_t<T>& vp, depth_range_t range
) noexcept -> vec3_t<T>
{
    return ::kawaii_internal::mth::to_window(::kawaii_internal::mth::project_ndc(view_projection, world), vp, range);
}
template <arithmetic T, storage_order_t Order>
constexpr auto project(
    const mat_t<T, 4, 4, Order>& view_projection, const vec3_t<T>& world,
    const viewport_t<T>& vp
) noexcept -> vec3_t<T>
{
    return ::kawaii_internal::mth::to_window(::kawaii_internal::mth::project_ndc(view_projection, world), vp);
}
template <arithmetic T, storage_order_t Order>
constexpr auto unproject(
    const mat_t<T, 4, 4, Order>& inverse_view_projection, const vec3_t<T>& window,
    const viewport_t<T>& vp, depth_range_t range
) noexcept -> vec3_t<T>
{
    return ::kawaii_internal::mth::unproject_ndc(inverse_view_projection, ::kawaii_internal::mth::from_window(window, vp, range));
}
template <arithmetic T, storage_order_t Order>
constexpr auto unproject(
    const mat_t<T, 4, 4, Order>& inverse_view_projection, const vec3_t<T>& window,
    const viewport_t<T>& vp
) noexcept -> vec3_t<T>
{
    return ::kawaii_internal::mth::unproject_ndc(inverse_view_projection, ::kawaii_internal::mth::from_window(window, vp));
}

// MARK: ray
template <arithmetic T>
struct ray_t final
{
    vec3_t<T> origin;
    vec3_t<T> direction;
};
template <arithmetic T, storage_order_t Order>
constexpr auto unproject_ray(
    const mat_t<T, 4, 4, Order>& inverse_view_projection, const vec3_t<T>& window,
    const viewport_t<T>& vp, depth_range_t range
) noexcept -> ray_t<T>
{
    using F = math_detail::promote_t<T>;
    const vec3_t<T> ndc = ::kawaii_internal::mth::from_window(window, vp, range);
    const T near_ndc = (range == depth_range_zero_to_one) ? T{ 0 } : T{ -1 };
    const vec3_t<T> near_point = ::kawaii_internal::mth::unproject_ndc(
        inverse_view_projection, vec3_t<T>{ ndc[0], ndc[1], near_ndc });
    const vec3_t<T> far_point = ::kawaii_internal::mth::unproject_ndc(
        inverse_view_projection, vec3_t<T>{ ndc[0], ndc[1], T{ 1 } });
    const vec3_t<T> delta = far_point - near_point;
    const F len = static_cast<F>(::kawaii_internal::mth::norm(delta));
    const F k = (len > F{ 0 }) ? F{ 1 } / len : F{ 0 };
    return ray_t<T>{
        near_point,
        vec3_t<T>{
            math_detail::make_num<T>(static_cast<F>(delta[0]) * k),
            math_detail::make_num<T>(static_cast<F>(delta[1]) * k),
            math_detail::make_num<T>(static_cast<F>(delta[2]) * k)
        }
    };
}
template <arithmetic T, storage_order_t Order>
constexpr auto unproject_ray(
    const mat_t<T, 4, 4, Order>& inverse_view_projection, const vec3_t<T>& window,
    const viewport_t<T>& vp
) noexcept -> ray_t<T>
{
    return ::kawaii_internal::mth::unproject_ray(
        inverse_view_projection, window, vp, depth_range_zero_to_one);
}

// MARK: reflection
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto reflection(const vec_t<T, 3>& normal, T distance) noexcept
{
    using F = math_detail::promote_t<T>;
    const F nx = static_cast<F>(normal[0]);
    const F ny = static_cast<F>(normal[1]);
    const F nz = static_cast<F>(normal[2]);
    const F d = static_cast<F>(distance);
    const F n2 = nx * nx + ny * ny + nz * nz;
    const F k = F{ 2 } / n2;

    mat_t<T, 4, 4, Order> r;
    r(0, 0) = math_detail::make_num<T>(F{ 1 } - k * nx * nx);
    r(0, 1) = math_detail::make_num<T>(-k * nx * ny);
    r(0, 2) = math_detail::make_num<T>(-k * nx * nz);
    r(0, 3) = math_detail::make_num<T>(k * d * nx);
    r(1, 0) = math_detail::make_num<T>(-k * ny * nx);
    r(1, 1) = math_detail::make_num<T>(F{ 1 } - k * ny * ny);
    r(1, 2) = math_detail::make_num<T>(-k * ny * nz);
    r(1, 3) = math_detail::make_num<T>(k * d * ny);
    r(2, 0) = math_detail::make_num<T>(-k * nz * nx);
    r(2, 1) = math_detail::make_num<T>(-k * nz * ny);
    r(2, 2) = math_detail::make_num<T>(F{ 1 } - k * nz * nz);
    r(2, 3) = math_detail::make_num<T>(k * d * nz);
    r(3, 3) = T{ 1 };
    return r;
}

// MARK: skew
template <arithmetic T, storage_order_t Order = storage_order_col_major>
constexpr auto skew(const vec_t<T, 3>& k) noexcept
{
    mat_t<T, 4, 4, Order> r;
    r(0, 0) = T{ 1 };
    r(1, 1) = T{ 1 };
    r(2, 2) = T{ 1 };
    r(3, 3) = T{ 1 };
    r(1, 0) = k[2];
    r(2, 0) = k[1];
    r(2, 1) = k[0];
    return r;
}

}
namespace kawaii::mth
{
using storage_order = ::kawaii_internal::mth::storage_order_t;
using ::kawaii_internal::mth::storage_order_col_major;
using ::kawaii_internal::mth::storage_order_row_major;
template <arithmetic T, size_t R, size_t C, storage_order Order>
using mat = ::kawaii_internal::mth::mat_t<T, R, C, Order>;
template <arithmetic T, storage_order Order> using mat2 = mat<T, 2, 2, Order>;
template <arithmetic T, storage_order Order> using mat3 = mat<T, 3, 3, Order>;
template <arithmetic T, storage_order Order> using mat4 = mat<T, 4, 4, Order>;
template <arithmetic T, storage_order Order> using mat2x3 = mat<T, 2, 3, Order>;
template <arithmetic T, storage_order Order> using mat2x4 = mat<T, 2, 4, Order>;
template <arithmetic T, storage_order Order> using mat3x2 = mat<T, 3, 2, Order>;
template <arithmetic T, storage_order Order> using mat3x4 = mat<T, 3, 4, Order>;
template <arithmetic T, storage_order Order> using mat4x2 = mat<T, 4, 2, Order>;
template <arithmetic T, storage_order Order> using mat4x3 = mat<T, 4, 3, Order>;
using handedness = ::kawaii_internal::mth::handedness_t;
using ::kawaii_internal::mth::handedness_left;
using ::kawaii_internal::mth::handedness_right;
using depth_range = ::kawaii_internal::mth::depth_range_t;
using ::kawaii_internal::mth::depth_range_minus_one_to_one;
using ::kawaii_internal::mth::depth_range_zero_to_one;
using y_axis = ::kawaii_internal::mth::y_axis_t;
using ::kawaii_internal::mth::y_axis_up;
using ::kawaii_internal::mth::y_axis_down;
using ::kawaii_internal::mth::mat_traits;
using ::kawaii_internal::mth::is_mat_v;
using ::kawaii_internal::mth::mat_rows_v;
using ::kawaii_internal::mth::mat_cols_v;
using ::kawaii_internal::mth::mat_storage_order_v;
using ::kawaii_internal::mth::mat_value_t;
using ::kawaii_internal::mth::abs;
using ::kawaii_internal::mth::sign;
using ::kawaii_internal::mth::fract;
using ::kawaii_internal::mth::frac;
using ::kawaii_internal::mth::trunc;
using ::kawaii_internal::mth::floor;
using ::kawaii_internal::mth::ceil;
using ::kawaii_internal::mth::round;
using ::kawaii_internal::mth::roundeven;
using ::kawaii_internal::mth::min;
using ::kawaii_internal::mth::max;
using ::kawaii_internal::mth::clamp;
using ::kawaii_internal::mth::lerp;
using ::kawaii_internal::mth::saturate;
using ::kawaii_internal::mth::approx_equal;
using ::kawaii_internal::mth::any_nan;
using ::kawaii_internal::mth::all_finite;
using ::kawaii_internal::mth::multiply;
using ::kawaii_internal::mth::transpose;
using ::kawaii_internal::mth::to_col_major;
using ::kawaii_internal::mth::to_row_major;
using ::kawaii_internal::mth::identity;
using ::kawaii_internal::mth::diagonal;
using ::kawaii_internal::mth::determinant;
using ::kawaii_internal::mth::trace;
using ::kawaii_internal::mth::inverse;
using ::kawaii_internal::mth::normal_matrix;
using ::kawaii_internal::mth::translation;
using ::kawaii_internal::mth::scaling;
using ::kawaii_internal::mth::rotation;
using ::kawaii_internal::mth::perspective;
using ::kawaii_internal::mth::orthographic;
using ::kawaii_internal::mth::frustum;
using ::kawaii_internal::mth::look_at;
using ::kawaii_internal::mth::camera_basis;
template <arithmetic T> using viewport = ::kawaii_internal::mth::viewport_t<T>;
template <arithmetic T> using ray = ::kawaii_internal::mth::ray_t<T>;
using ::kawaii_internal::mth::project_ndc;
using ::kawaii_internal::mth::unproject_ndc;
using ::kawaii_internal::mth::to_window;
using ::kawaii_internal::mth::from_window;
using ::kawaii_internal::mth::project;
using ::kawaii_internal::mth::unproject;
using ::kawaii_internal::mth::unproject_ray;
using ::kawaii_internal::mth::sqrt;
using ::kawaii_internal::mth::exp;
using ::kawaii_internal::mth::ln;
using ::kawaii_internal::mth::pow;
using ::kawaii_internal::mth::skew;
using ::kawaii_internal::mth::perspective_infinite;
using ::kawaii_internal::mth::reflection;
}
