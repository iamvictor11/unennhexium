// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/mth/kawaii_mth_vec.hxx"

namespace kawaii_internal::mth
{
// MARK: colour_t
template <arithmetic T>
struct colour_t final
{
private:
    vec4_t<T> m_data;
public:
    constexpr colour_t() : m_data(T{0}, T{0}, T{0}, T{1}) {}
    constexpr colour_t(T r, T g, T b, T a) : m_data(r, g, b, a) {}
    explicit constexpr colour_t(const vec4_t<T>& v) : m_data(v) {}
    explicit constexpr colour_t(const vec3_t<T>& v) : m_data(v[0], v[1], v[2], T{1}) {}
    template <arithmetic U>
    explicit constexpr colour_t(const colour_t<U>& other) :
        m_data(static_cast<T>(other[0]), static_cast<T>(other[1]), static_cast<T>(other[2]), static_cast<T>(other[3])) {}
public:
    constexpr auto operator[](size_t i) -> T& { return m_data[i]; }
    constexpr auto operator[](size_t i) const -> const T& { return m_data[i]; }
    constexpr auto at(size_t i) -> T& { return m_data.at(i); }
    constexpr auto at(size_t i) const -> const T& { return m_data.at(i); }
public:
    constexpr auto data() -> T* { return m_data.data(); }
    constexpr auto data() const -> const T* { return m_data.data(); }
public:
    constexpr auto r() -> T& { return m_data[0]; }
    constexpr auto r() const -> const T& { return m_data[0]; }
    constexpr auto g() -> T& { return m_data[1]; }
    constexpr auto g() const -> const T& { return m_data[1]; }
    constexpr auto b() -> T& { return m_data[2]; }
    constexpr auto b() const -> const T& { return m_data[2]; }
    constexpr auto a() -> T& { return m_data[3]; }
    constexpr auto a() const -> const T& { return m_data[3]; }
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
    constexpr auto rgb() -> typename vec4_t<T>::template swizzle_ref_t<0, 1, 2> { return m_data.template swizzle<0, 1, 2>(); }
    constexpr auto rgb() const -> typename vec4_t<T>::template const_swizzle_ref_t<0, 1, 2> { return m_data.template swizzle<0, 1, 2>(); }
    constexpr auto rgba() -> typename vec4_t<T>::template swizzle_ref_t<0, 1, 2, 3> { return m_data.template swizzle<0, 1, 2, 3>(); }
    constexpr auto rgba() const -> typename vec4_t<T>::template const_swizzle_ref_t<0, 1, 2, 3> { return m_data.template swizzle<0, 1, 2, 3>(); }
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
    static constexpr auto transparent() -> colour_t { return {T{0}, T{0}, T{0}, T{0}}; }
    static constexpr auto black() -> colour_t { return {T{0}, T{0}, T{0}, T{1}}; }
    static constexpr auto white() -> colour_t { return {T{1}, T{1}, T{1}, T{1}}; }
public:
    constexpr friend bool operator==(const colour_t& a, const colour_t& b) { return a.m_data == b.m_data; }
    constexpr friend bool operator!=(const colour_t& a, const colour_t& b) { return !(a == b); }
public:
    constexpr friend colour_t operator+(const colour_t& a, const colour_t& b)
    {
        return colour_t{a.r() + b.r(), a.g() + b.g(), a.b() + b.b(), a.a() + b.a()};
    }
    constexpr friend colour_t operator-(const colour_t& a, const colour_t& b)
    {
        return colour_t{a.r() - b.r(), a.g() - b.g(), a.b() - b.b(), a.a() - b.a()};
    }
    constexpr friend colour_t operator*(const colour_t& a, const colour_t& b)
    {
        return colour_t{a.r() * b.r(), a.g() * b.g(), a.b() * b.b(), a.a() * b.a()};
    }
    constexpr friend colour_t operator/(const colour_t& a, const colour_t& b)
    {
        return colour_t{a.r() / b.r(), a.g() / b.g(), a.b() / b.b(), a.a() / b.a()};
    }
    constexpr friend colour_t operator%(const colour_t& a, const colour_t& b)
    {
        return colour_t{a.m_data % b.m_data};
    }
    constexpr friend colour_t operator+(const colour_t& a, T s)
    {
        return colour_t{a.r() + s, a.g() + s, a.b() + s, a.a() + s};
    }
    constexpr friend colour_t operator+(T s, const colour_t& a) { return a + s; }
    constexpr friend colour_t operator-(const colour_t& a, T s)
    {
        return colour_t{a.r() - s, a.g() - s, a.b() - s, a.a() - s};
    }
    constexpr friend colour_t operator-(T s, const colour_t& a)
    {
        return colour_t{s - a.r(), s - a.g(), s - a.b(), s - a.a()};
    }
    constexpr friend colour_t operator*(const colour_t& a, T s)
    {
        return colour_t{a.r() * s, a.g() * s, a.b() * s, a.a() * s};
    }
    constexpr friend colour_t operator*(T s, const colour_t& a) { return a * s; }
    constexpr friend colour_t operator/(const colour_t& a, T s)
    {
        return colour_t{a.r() / s, a.g() / s, a.b() / s, a.a() / s};
    }
    constexpr friend colour_t operator/(T s, const colour_t& a)
    {
        return colour_t{s / a.r(), s / a.g(), s / a.b(), s / a.a()};
    }
    constexpr friend colour_t operator%(const colour_t& a, T s)
    {
        return colour_t{a.m_data % s};
    }
    constexpr friend colour_t operator%(T s, const colour_t& a)
    {
        return colour_t{s % a.m_data};
    }
    constexpr friend colour_t operator-(const colour_t& a)
    {
        return colour_t{-a.r(), -a.g(), -a.b(), -a.a()};
    }
    constexpr friend colour_t operator+(const colour_t& a) { return a; }
    constexpr colour_t& operator+=(const colour_t& other)
    {
        r() += other.r(); g() += other.g(); b() += other.b(); a() += other.a();
        return *this;
    }
    constexpr colour_t& operator-=(const colour_t& other)
    {
        r() -= other.r(); g() -= other.g(); b() -= other.b(); a() -= other.a();
        return *this;
    }
    constexpr colour_t& operator*=(const colour_t& other)
    {
        r() *= other.r(); g() *= other.g(); b() *= other.b(); a() *= other.a();
        return *this;
    }
    constexpr colour_t& operator/=(const colour_t& other)
    {
        r() /= other.r(); g() /= other.g(); b() /= other.b(); a() /= other.a();
        return *this;
    }
    constexpr colour_t& operator%=(const colour_t& other)
    {
        m_data %= other.m_data;
        return *this;
    }
    constexpr colour_t& operator+=(T s)
    {
        r() += s; g() += s; b() += s; a() += s;
        return *this;
    }
    constexpr colour_t& operator-=(T s)
    {
        r() -= s; g() -= s; b() -= s; a() -= s;
        return *this;
    }
    constexpr colour_t& operator*=(T s)
    {
        r() *= s; g() *= s; b() *= s; a() *= s;
        return *this;
    }
    constexpr colour_t& operator/=(T s)
    {
        r() /= s; g() /= s; b() /= s; a() /= s;
        return *this;
    }
    constexpr colour_t& operator%=(T s)
    {
        m_data %= s;
        return *this;
    }
};

// MARK: color_t
template <arithmetic T>
struct color_t final
{
private:
    vec3_t<T> m_data;
public:
    constexpr color_t() : m_data(T{0}, T{0}, T{0}) {}
    constexpr color_t(T r, T g, T b) : m_data(r, g, b) {}
    explicit constexpr color_t(const vec3_t<T>& v) : m_data(v) {}
    explicit constexpr color_t(const vec4_t<T>& v) : m_data(v[0], v[1], v[2]) {}
    template <arithmetic U>
    explicit constexpr color_t(const color_t<U>& other) :
        m_data(static_cast<T>(other[0]), static_cast<T>(other[1]), static_cast<T>(other[2])) {}
public:
    constexpr auto operator[](size_t i) -> T& { return m_data[i]; }
    constexpr auto operator[](size_t i) const -> const T& { return m_data[i]; }
    constexpr auto at(size_t i) -> T& { return m_data.at(i); }
    constexpr auto at(size_t i) const -> const T& { return m_data.at(i); }
public:
    constexpr auto data() -> T* { return m_data.data(); }
    constexpr auto data() const -> const T* { return m_data.data(); }
public:
    constexpr auto r() -> T& { return m_data[0]; }
    constexpr auto r() const -> const T& { return m_data[0]; }
    constexpr auto g() -> T& { return m_data[1]; }
    constexpr auto g() const -> const T& { return m_data[1]; }
    constexpr auto b() -> T& { return m_data[2]; }
    constexpr auto b() const -> const T& { return m_data[2]; }
public:
    template <size_t... Idxs>
    constexpr auto swizzle() -> typename vec3_t<T>::template swizzle_ref_t<Idxs...>
    {
        return m_data.template swizzle<Idxs...>();
    }
    template <size_t... Idxs>
    constexpr auto swizzle() const -> typename vec3_t<T>::template const_swizzle_ref_t<Idxs...>
    {
        return m_data.template swizzle<Idxs...>();
    }
public:
    constexpr auto rgb() -> typename vec3_t<T>::template swizzle_ref_t<0, 1, 2> { return m_data.template swizzle<0, 1, 2>(); }
    constexpr auto rgb() const -> typename vec3_t<T>::template const_swizzle_ref_t<0, 1, 2> { return m_data.template swizzle<0, 1, 2>(); }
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
    static constexpr auto black() -> color_t { return {T{0}, T{0}, T{0}}; }
    static constexpr auto white() -> color_t { return {T{1}, T{1}, T{1}}; }
public:
    constexpr friend bool operator==(const color_t& a, const color_t& b)
    {
        return a.m_data == b.m_data;
    }
    constexpr friend bool operator!=(const color_t& a, const color_t& b) { return !(a == b); }
public:
    constexpr friend color_t operator+(const color_t& a, const color_t& b)
    {
        return color_t{a.r() + b.r(), a.g() + b.g(), a.b() + b.b()};
    }
    constexpr friend color_t operator-(const color_t& a, const color_t& b)
    {
        return color_t{a.r() - b.r(), a.g() - b.g(), a.b() - b.b()};
    }
    constexpr friend color_t operator*(const color_t& a, const color_t& b)
    {
        return color_t{a.r() * b.r(), a.g() * b.g(), a.b() * b.b()};
    }
    constexpr friend color_t operator/(const color_t& a, const color_t& b)
    {
        return color_t{a.r() / b.r(), a.g() / b.g(), a.b() / b.b()};
    }
    constexpr friend color_t operator%(const color_t& a, const color_t& b)
    {
        return color_t{a.m_data % b.m_data};
    }
    constexpr friend color_t operator+(const color_t& a, T s)
    {
        return color_t{a.r() + s, a.g() + s, a.b() + s};
    }
    constexpr friend color_t operator+(T s, const color_t& a) { return a + s; }
    constexpr friend color_t operator-(const color_t& a, T s)
    {
        return color_t{a.r() - s, a.g() - s, a.b() - s};
    }
    constexpr friend color_t operator-(T s, const color_t& a)
    {
        return color_t{s - a.r(), s - a.g(), s - a.b()};
    }
    constexpr friend color_t operator*(const color_t& a, T s)
    {
        return color_t{a.r() * s, a.g() * s, a.b() * s};
    }
    constexpr friend color_t operator*(T s, const color_t& a) { return a * s; }
    constexpr friend color_t operator/(const color_t& a, T s)
    {
        return color_t{a.r() / s, a.g() / s, a.b() / s};
    }
    constexpr friend color_t operator/(T s, const color_t& a)
    {
        return color_t{s / a.r(), s / a.g(), s / a.b()};
    }
    constexpr friend color_t operator%(const color_t& a, T s)
    {
        return color_t{a.m_data % s};
    }
    constexpr friend color_t operator%(T s, const color_t& a)
    {
        return color_t{s % a.m_data};
    }
    constexpr friend color_t operator-(const color_t& a)
    {
        return color_t{-a.r(), -a.g(), -a.b()};
    }
    constexpr friend color_t operator+(const color_t& a) { return a; }
    constexpr color_t& operator+=(const color_t& other)
    {
        r() += other.r(); g() += other.g(); b() += other.b();
        return *this;
    }
    constexpr color_t& operator-=(const color_t& other)
    {
        r() -= other.r(); g() -= other.g(); b() -= other.b();
        return *this;
    }
    constexpr color_t& operator*=(const color_t& other)
    {
        r() *= other.r(); g() *= other.g(); b() *= other.b();
        return *this;
    }
    constexpr color_t& operator/=(const color_t& other)
    {
        r() /= other.r(); g() /= other.g(); b() /= other.b();
        return *this;
    }
    constexpr color_t& operator%=(const color_t& other)
    {
        m_data %= other.m_data;
        return *this;
    }
    constexpr color_t& operator+=(T s)
    {
        r() += s; g() += s; b() += s;
        return *this;
    }
    constexpr color_t& operator-=(T s)
    {
        r() -= s; g() -= s; b() -= s;
        return *this;
    }
    constexpr color_t& operator*=(T s)
    {
        r() *= s; g() *= s; b() *= s;
        return *this;
    }
    constexpr color_t& operator/=(T s)
    {
        r() /= s; g() /= s; b() /= s;
        return *this;
    }
    constexpr color_t& operator%=(T s)
    {
        m_data %= s;
        return *this;
    }
};
}
namespace kawaii::mth
{
template <arithmetic T>
using colour = ::kawaii_internal::mth::colour_t<T>;
template <arithmetic T>
using color = ::kawaii_internal::mth::color_t<T>;
}
