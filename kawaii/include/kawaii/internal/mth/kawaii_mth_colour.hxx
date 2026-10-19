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
public:
    constexpr auto operator[](size_t i) -> T& { return m_data[i]; }
    constexpr auto operator[](size_t i) const -> const T& { return m_data[i]; }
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
public:
    constexpr auto operator[](size_t i) -> T& { return m_data[i]; }
    constexpr auto operator[](size_t i) const -> const T& { return m_data[i]; }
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
};
// MARK: mk
inline constexpr color_t mkhsv(double h, double s, double v) noexcept
{
};
inline constexpr color_t mkhsl(double h, double s, double l) noexcept
{
};
inline constexpr color_t mkhsi(double h, double s, double i) noexcept
{
};
inline constexpr color_t mkcmyk(double c, double m, double y, double k) noexcept
{
};
inline constexpr color_t mkrgb8(uint8_t r, uint8_t g, uint8_t b) noexcept
{
};
// MARK: to
struct hsv_t final { double h, s, v; };
struct hsl_t final { double h, s, l; };
struct hsi_t final { double h, s, i; };
struct cmyk_t final { double c, m, y, k; };
struct rgb8_t final { uint8_t r, g, b; };
inline constexpr hsv_t tohsv(color_t color) noexcept
{
};
inline constexpr hsl_t tohsl(color_t color) noexcept
{
};
inline constexpr hsi_t tohsi(color_t color) noexcept
{
};
inline constexpr cmyk_t tocmyk(color_t color) noexcept
{
};
inline constexpr rgb8_t torgb8(color_t color) noexcept
{
};
}
namespace kawaii::mth
{
template <arithmetic T> using colour = ::kawaii_internal::mth::colour_t<T>;
template <arithmetic T> using color = ::kawaii_internal::mth::color_t<T>;
using ::kawaii_internal::mth::mkhsv;
using ::kawaii_internal::mth::mkhsl;
using ::kawaii_internal::mth::mkhsi;
using ::kawaii_internal::mth::mkcmyk;
using ::kawaii_internal::mth::mkrgb8;
using hsv = ::kawaii_internal::mth::hsv_t;
using hsl = ::kawaii_internal::mth::hsl_t;
using hsi = ::kawaii_internal::mth::hsi_t;
using cmyk = ::kawaii_internal::mth::cmyk_t;
using rgb8 = ::kawaii_internal::mth::rgb8_t;
using ::kawaii_internal::mth::tohsv;
using ::kawaii_internal::mth::tohsl;
using ::kawaii_internal::mth::tohsi;
using ::kawaii_internal::mth::tocmyk;
using ::kawaii_internal::mth::torgb8;
}
