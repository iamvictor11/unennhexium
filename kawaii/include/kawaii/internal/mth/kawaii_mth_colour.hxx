// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/mth/kawaii_mth_vec.hxx"
#include <cstddef>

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
    explicit constexpr operator vec4_t<T>() const noexcept { return m_data; }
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
    template <arithmetic U>
    explicit constexpr color_t(const color_t<U>& other) :
        m_data(static_cast<T>(other[0]), static_cast<T>(other[1]), static_cast<T>(other[2])) {}
public:
    explicit constexpr operator vec3_t<T>() const noexcept { return m_data; }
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
private:
    static constexpr auto from_packed(std::uint32_t rgb) -> color_t
    {
        using F = math_detail::promote_t<T>;
        constexpr F scale = F{255};
        return color_t{
            math_detail::make_num<T>(static_cast<F>((rgb >> 16) & 0xFFu) / scale),
            math_detail::make_num<T>(static_cast<F>((rgb >> 8) & 0xFFu) / scale),
            math_detail::make_num<T>(static_cast<F>(rgb & 0xFFu) / scale)
        };
    }
public:
    static constexpr auto alice_blue() -> color_t { return from_packed(0xF0F8FFu); }
    static constexpr auto antique_white() -> color_t { return from_packed(0xFAEBD7u); }
    static constexpr auto aqua() -> color_t { return from_packed(0x00FFFFu); }
    static constexpr auto aquamarine() -> color_t { return from_packed(0x7FFFD4u); }
    static constexpr auto azure() -> color_t { return from_packed(0xF0FFFFu); }
    static constexpr auto beige() -> color_t { return from_packed(0xF5F5DCu); }
    static constexpr auto bisque() -> color_t { return from_packed(0xFFE4C4u); }
    static constexpr auto black() -> color_t { return from_packed(0x000000u); }
    static constexpr auto blanched_almond() -> color_t { return from_packed(0xFFEBCDu); }
    static constexpr auto blue() -> color_t { return from_packed(0x0000FFu); }
    static constexpr auto blue_violet() -> color_t { return from_packed(0x8A2BE2u); }
    static constexpr auto brown() -> color_t { return from_packed(0xA52A2Au); }
    static constexpr auto burly_wood() -> color_t { return from_packed(0xDEB887u); }
    static constexpr auto cadet_blue() -> color_t { return from_packed(0x5F9EA0u); }
    static constexpr auto chartreuse() -> color_t { return from_packed(0x7FFF00u); }
    static constexpr auto chocolate() -> color_t { return from_packed(0xD2691Eu); }
    static constexpr auto coral() -> color_t { return from_packed(0xFF7F50u); }
    static constexpr auto corn_silk() -> color_t { return from_packed(0xFFF8DCu); }
    static constexpr auto cornflower_blue() -> color_t { return from_packed(0x6495EDu); }
    static constexpr auto crimson() -> color_t { return from_packed(0xDC143Cu); }
    static constexpr auto cyan() -> color_t { return from_packed(0x00FFFFu); }
    static constexpr auto dark_blue() -> color_t { return from_packed(0x00008Bu); }
    static constexpr auto dark_cyan() -> color_t { return from_packed(0x008B8Bu); }
    static constexpr auto dark_goldenrod() -> color_t { return from_packed(0xB8860Bu); }
    static constexpr auto dark_gray() -> color_t { return from_packed(0xA9A9A9u); }
    static constexpr auto dark_green() -> color_t { return from_packed(0x006400u); }
    static constexpr auto dark_grey() -> color_t { return from_packed(0xA9A9A9u); }
    static constexpr auto dark_khaki() -> color_t { return from_packed(0xBDB76Bu); }
    static constexpr auto dark_magenta() -> color_t { return from_packed(0x8B008Bu); }
    static constexpr auto dark_olive_green() -> color_t { return from_packed(0x556B2Fu); }
    static constexpr auto dark_orange() -> color_t { return from_packed(0xFF8C00u); }
    static constexpr auto dark_orchid() -> color_t { return from_packed(0x9932CCu); }
    static constexpr auto dark_red() -> color_t { return from_packed(0x8B0000u); }
    static constexpr auto dark_salmon() -> color_t { return from_packed(0xE9967Au); }
    static constexpr auto dark_sea_green() -> color_t { return from_packed(0x8FBC8Fu); }
    static constexpr auto dark_slate_blue() -> color_t { return from_packed(0x483D8Bu); }
    static constexpr auto dark_slate_gray() -> color_t { return from_packed(0x2F4F4Fu); }
    static constexpr auto dark_slate_grey() -> color_t { return from_packed(0x2F4F4Fu); }
    static constexpr auto dark_turquoise() -> color_t { return from_packed(0x00CED1u); }
    static constexpr auto dark_violet() -> color_t { return from_packed(0x9400D3u); }
    static constexpr auto deep_pink() -> color_t { return from_packed(0xFF1493u); }
    static constexpr auto deep_sky_blue() -> color_t { return from_packed(0x00BFFFu); }
    static constexpr auto dim_gray() -> color_t { return from_packed(0x696969u); }
    static constexpr auto dim_grey() -> color_t { return from_packed(0x696969u); }
    static constexpr auto dodger_blue() -> color_t { return from_packed(0x1E90FFu); }
    static constexpr auto fire_brick() -> color_t { return from_packed(0xB22222u); }
    static constexpr auto floral_white() -> color_t { return from_packed(0xFFFAF0u); }
    static constexpr auto forest_green() -> color_t { return from_packed(0x228B22u); }
    static constexpr auto fuchsia() -> color_t { return from_packed(0xFF00FFu); }
    static constexpr auto gainsboro() -> color_t { return from_packed(0xDCDCDCu); }
    static constexpr auto ghost_white() -> color_t { return from_packed(0xF8F8FFu); }
    static constexpr auto gold() -> color_t { return from_packed(0xFFD700u); }
    static constexpr auto goldenrod() -> color_t { return from_packed(0xDAA520u); }
    static constexpr auto gray() -> color_t { return from_packed(0x808080u); }
    static constexpr auto green() -> color_t { return from_packed(0x008000u); }
    static constexpr auto green_yellow() -> color_t { return from_packed(0xADFF2Fu); }
    static constexpr auto grey() -> color_t { return from_packed(0x808080u); }
    static constexpr auto honeydew() -> color_t { return from_packed(0xF0FFF0u); }
    static constexpr auto hot_pink() -> color_t { return from_packed(0xFF69B4u); }
    static constexpr auto indian_red() -> color_t { return from_packed(0xCD5C5Cu); }
    static constexpr auto indigo() -> color_t { return from_packed(0x4B0082u); }
    static constexpr auto ivory() -> color_t { return from_packed(0xFFFFF0u); }
    static constexpr auto khaki() -> color_t { return from_packed(0xF0E68Cu); }
    static constexpr auto lavender() -> color_t { return from_packed(0xE6E6FAu); }
    static constexpr auto lavender_blush() -> color_t { return from_packed(0xFFF0F5u); }
    static constexpr auto lawn_green() -> color_t { return from_packed(0x7CFC00u); }
    static constexpr auto lemon_chiffon() -> color_t { return from_packed(0xFFFACDu); }
    static constexpr auto light_blue() -> color_t { return from_packed(0xADD8E6u); }
    static constexpr auto light_coral() -> color_t { return from_packed(0xF08080u); }
    static constexpr auto light_cyan() -> color_t { return from_packed(0xE0FFFFu); }
    static constexpr auto light_goldenrod_yellow() -> color_t { return from_packed(0xFAFAD2u); }
    static constexpr auto light_gray() -> color_t { return from_packed(0xD3D3D3u); }
    static constexpr auto light_green() -> color_t { return from_packed(0x90EE90u); }
    static constexpr auto light_grey() -> color_t { return from_packed(0xD3D3D3u); }
    static constexpr auto light_pink() -> color_t { return from_packed(0xFFB6C1u); }
    static constexpr auto light_salmon() -> color_t { return from_packed(0xFFA07Au); }
    static constexpr auto light_sea_green() -> color_t { return from_packed(0x20B2AAu); }
    static constexpr auto light_sky_blue() -> color_t { return from_packed(0x87CEFAu); }
    static constexpr auto light_slate_gray() -> color_t { return from_packed(0x778899u); }
    static constexpr auto light_slate_grey() -> color_t { return from_packed(0x778899u); }
    static constexpr auto light_steel_blue() -> color_t { return from_packed(0xB0C4DEu); }
    static constexpr auto light_yellow() -> color_t { return from_packed(0xFFFFE0u); }
    static constexpr auto lime() -> color_t { return from_packed(0x00FF00u); }
    static constexpr auto lime_green() -> color_t { return from_packed(0x32CD32u); }
    static constexpr auto linen() -> color_t { return from_packed(0xFAF0E6u); }
    static constexpr auto magenta() -> color_t { return from_packed(0xFF00FFu); }
    static constexpr auto maroon() -> color_t { return from_packed(0x800000u); }
    static constexpr auto medium_aquamarine() -> color_t { return from_packed(0x66CDAAu); }
    static constexpr auto medium_blue() -> color_t { return from_packed(0x0000CDu); }
    static constexpr auto medium_orchid() -> color_t { return from_packed(0xBA55D3u); }
    static constexpr auto medium_purple() -> color_t { return from_packed(0x9370DBu); }
    static constexpr auto medium_sea_green() -> color_t { return from_packed(0x3CB371u); }
    static constexpr auto medium_slate_blue() -> color_t { return from_packed(0x7B68EEu); }
    static constexpr auto medium_spring_green() -> color_t { return from_packed(0x00FA9Au); }
    static constexpr auto medium_turquoise() -> color_t { return from_packed(0x48D1CCu); }
    static constexpr auto medium_violet_red() -> color_t { return from_packed(0xC71585u); }
    static constexpr auto midnight_blue() -> color_t { return from_packed(0x191970u); }
    static constexpr auto mint_cream() -> color_t { return from_packed(0xF5FFFAu); }
    static constexpr auto misty_rose() -> color_t { return from_packed(0xFFE4E1u); }
    static constexpr auto moccasin() -> color_t { return from_packed(0xFFE4B5u); }
    static constexpr auto navajo_white() -> color_t { return from_packed(0xFFDEADu); }
    static constexpr auto navy() -> color_t { return from_packed(0x000080u); }
    static constexpr auto old_lace() -> color_t { return from_packed(0xFDF5E6u); }
    static constexpr auto olive() -> color_t { return from_packed(0x808000u); }
    static constexpr auto olive_drab() -> color_t { return from_packed(0x6B8E23u); }
    static constexpr auto orange() -> color_t { return from_packed(0xFFA500u); }
    static constexpr auto orange_red() -> color_t { return from_packed(0xFF4500u); }
    static constexpr auto orchid() -> color_t { return from_packed(0xDA70D6u); }
    static constexpr auto pale_goldenrod() -> color_t { return from_packed(0xEEE8AAu); }
    static constexpr auto pale_green() -> color_t { return from_packed(0x98FB98u); }
    static constexpr auto pale_turquoise() -> color_t { return from_packed(0xAFEEEEu); }
    static constexpr auto pale_violet_red() -> color_t { return from_packed(0xDB7093u); }
    static constexpr auto papaya_whip() -> color_t { return from_packed(0xFFEFD5u); }
    static constexpr auto peach_puff() -> color_t { return from_packed(0xFFDAB9u); }
    static constexpr auto peru() -> color_t { return from_packed(0xCD853Fu); }
    static constexpr auto pink() -> color_t { return from_packed(0xFFC0CBu); }
    static constexpr auto plum() -> color_t { return from_packed(0xDDA0DDu); }
    static constexpr auto powder_blue() -> color_t { return from_packed(0xB0E0E6u); }
    static constexpr auto purple() -> color_t { return from_packed(0x800080u); }
    static constexpr auto rebecca_purple() -> color_t { return from_packed(0x663399u); }
    static constexpr auto red() -> color_t { return from_packed(0xFF0000u); }
    static constexpr auto rosy_brown() -> color_t { return from_packed(0xBC8F8Fu); }
    static constexpr auto royal_blue() -> color_t { return from_packed(0x4169E1u); }
    static constexpr auto saddle_brown() -> color_t { return from_packed(0x8B4513u); }
    static constexpr auto salmon() -> color_t { return from_packed(0xFA8072u); }
    static constexpr auto sandy_brown() -> color_t { return from_packed(0xF4A460u); }
    static constexpr auto sea_green() -> color_t { return from_packed(0x2E8B57u); }
    static constexpr auto seashell() -> color_t { return from_packed(0xFFF5EEu); }
    static constexpr auto sienna() -> color_t { return from_packed(0xA0522Du); }
    static constexpr auto silver() -> color_t { return from_packed(0xC0C0C0u); }
    static constexpr auto sky_blue() -> color_t { return from_packed(0x87CEEBu); }
    static constexpr auto slate_blue() -> color_t { return from_packed(0x6A5ACDu); }
    static constexpr auto slate_gray() -> color_t { return from_packed(0x708090u); }
    static constexpr auto slate_grey() -> color_t { return from_packed(0x708090u); }
    static constexpr auto snow() -> color_t { return from_packed(0xFFFAFAu); }
    static constexpr auto spring_green() -> color_t { return from_packed(0x00FF7Fu); }
    static constexpr auto steel_blue() -> color_t { return from_packed(0x4682B4u); }
    static constexpr auto tan() -> color_t { return from_packed(0xD2B48Cu); }
    static constexpr auto teal() -> color_t { return from_packed(0x008080u); }
    static constexpr auto thistle() -> color_t { return from_packed(0xD8BFD8u); }
    static constexpr auto tomato() -> color_t { return from_packed(0xFF6347u); }
    static constexpr auto turquoise() -> color_t { return from_packed(0x40E0D0u); }
    static constexpr auto violet() -> color_t { return from_packed(0xEE82EEu); }
    static constexpr auto wheat() -> color_t { return from_packed(0xF5DEB3u); }
    static constexpr auto white() -> color_t { return from_packed(0xFFFFFFu); }
    static constexpr auto white_smoke() -> color_t { return from_packed(0xF5F5F5u); }
    static constexpr auto yellow() -> color_t { return from_packed(0xFFFF00u); }
    static constexpr auto yellow_green() -> color_t { return from_packed(0x9ACD32u); }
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

// MARK: colour models
template <arithmetic T>
struct hsv_t final { T h, s, v; };
template <arithmetic T>
struct hsl_t final { T h, s, l; };
template <arithmetic T>
struct hsi_t final { T h, s, i; };
template <arithmetic T>
struct cmyk_t final { T c, m, y, k; };
template <arithmetic T>
struct xyz_t final { T x, y, z; };
template <arithmetic T>
struct lab_t final { T l, a, b; };
struct rgb8_t final { uint8_t r, g, b; };
struct rgba8_t final { uint8_t r, g, b, a; };

// MARK: detail
namespace colour_detail
{
template <typename F>
constexpr F clamp01(F x) noexcept
{
    return std::clamp(x, F{0}, F{1});
}

template <typename F>
constexpr F absd(F x) noexcept
{
    if (std::is_constant_evaluated())
        return x < F{0} ? -x : x;
    return std::abs(x);
}

template <typename F>
constexpr F normalize_hue(F h) noexcept
{
    if (std::is_constant_evaluated())
    {
        h -= F{360} * static_cast<long long>(h / F{360});
        if (h < F{0}) h += F{360};
        return h;
    }
    h = std::fmod(h, F{360});
    if (h < F{0}) h += F{360};
    return h;
}

template <typename F>
constexpr F hue_from_rgb(F r, F g, F b, F maxv, F delta) noexcept
{
    if (delta == F{0}) return F{0};

    F h = F{0};
    if (maxv == r)
    {
        h = F{60} * ((g - b) / delta);
        if (h < F{0}) h += F{360};
    }
    else if (maxv == g)
    {
        h = F{60} * ((b - r) / delta) + F{120};
    }
    else
    {
        h = F{60} * ((r - g) / delta) + F{240};
    }
    return normalize_hue(h);
}

template <typename F>
constexpr F cos_deg(F d) noexcept
{
    const F x = d * static_cast<F>(0.017453292519943295769236907684886);
    if (std::is_constant_evaluated())
    {
        const F x2 = x * x;
        return F{1} + x2 * (
            static_cast<F>(-1.0 / 2.0) + x2 * (
                static_cast<F>(1.0 / 24.0) + x2 * (
                    static_cast<F>(-1.0 / 720.0) + x2 * (
                        static_cast<F>(1.0 / 40320.0) + x2 * (
                            static_cast<F>(-1.0 / 3628800.0) + x2 * (
                                static_cast<F>(1.0 / 479001600.0) + x2 * (
                                    static_cast<F>(-1.0 / 87178291200.0)
                                )
                            )
                        )
                    )
                )
            )
        );
    }
    else
    {
        return std::cos(x);
    }
}

template <typename F>
constexpr color_t<F> hsv_to_rgb(F h, F s, F v) noexcept
{
    h = normalize_hue(h);
    s = clamp01(s);
    v = clamp01(v);

    const F c = v * s;
    const F hp = h / F{60};
    const int sector = static_cast<int>(hp);
    const F f = hp - static_cast<F>(sector);
    const F x = c * ((sector % 2 == 0) ? f : F{1} - f);
    const F m = v - c;

    F r = F{0}, g = F{0}, b = F{0};
    switch (sector)
    {
    case 0: r = c; g = x; b = F{0}; break;
    case 1: r = x; g = c; b = F{0}; break;
    case 2: r = F{0}; g = c; b = x; break;
    case 3: r = F{0}; g = x; b = c; break;
    case 4: r = x; g = F{0}; b = c; break;
    default: r = c; g = F{0}; b = x; break;
    }

    return color_t<F>{r + m, g + m, b + m};
}

template <typename F>
constexpr color_t<F> hsl_to_rgb(F h, F s, F l) noexcept
{
    h = normalize_hue(h);
    s = clamp01(s);
    l = clamp01(l);

    const F c = (F{1} - absd(F{2} * l - F{1})) * s;
    const F hp = h / F{60};
    const int sector = static_cast<int>(hp);
    const F f = hp - static_cast<F>(sector);
    const F x = c * ((sector % 2 == 0) ? f : F{1} - f);
    const F m = l - c * F{0.5};

    F r = F{0}, g = F{0}, b = F{0};
    switch (sector)
    {
    case 0: r = c; g = x; b = F{0}; break;
    case 1: r = x; g = c; b = F{0}; break;
    case 2: r = F{0}; g = c; b = x; break;
    case 3: r = F{0}; g = x; b = c; break;
    case 4: r = x; g = F{0}; b = c; break;
    default: r = c; g = F{0}; b = x; break;
    }

    return color_t<F>{r + m, g + m, b + m};
}

template <typename F>
constexpr color_t<F> hsi_to_rgb(F h, F s, F i) noexcept
{
    h = normalize_hue(h);
    s = clamp01(s);
    i = clamp01(i);

    F r = F{0}, g = F{0}, b = F{0};

    if (h < F{120})
    {
        b = i * (F{1} - s);
        r = i * (F{1} + s * cos_deg(h) / cos_deg(F{60} - h));
        g = F{3} * i - (r + b);
    }
    else if (h < F{240})
    {
        const F hh = h - F{120};
        r = i * (F{1} - s);
        g = i * (F{1} + s * cos_deg(hh) / cos_deg(F{60} - hh));
        b = F{3} * i - (r + g);
    }
    else
    {
        const F hh = h - F{240};
        g = i * (F{1} - s);
        b = i * (F{1} + s * cos_deg(hh) / cos_deg(F{60} - hh));
        r = F{3} * i - (g + b);
    }

    return color_t<F>{
        clamp01(r),
        clamp01(g),
        clamp01(b)
    };
}

template <typename F>
constexpr color_t<F> cmyk_to_rgb(F c, F m, F y, F k) noexcept
{
    c = clamp01(c);
    m = clamp01(m);
    y = clamp01(y);
    k = clamp01(k);

    return color_t<F>{
        (F{1} - c) * (F{1} - k),
        (F{1} - m) * (F{1} - k),
        (F{1} - y) * (F{1} - k)
    };
}

template <typename F>
constexpr color_t<F> rgb8_to_rgb(uint8_t r, uint8_t g, uint8_t b) noexcept
{
    return color_t<F>{
        static_cast<F>(r) / F{255},
        static_cast<F>(g) / F{255},
        static_cast<F>(b) / F{255}
    };
}

template <typename F>
constexpr hsv_t<F> rgb_to_hsv(color_t<F> color) noexcept
{
    const F r = clamp01(color.r());
    const F g = clamp01(color.g());
    const F b = clamp01(color.b());

    const F maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const F minv = r < g ? (r < b ? r : b) : (g < b ? g : b);
    const F delta = maxv - minv;

    const F h = hue_from_rgb(r, g, b, maxv, delta);
    const F s = maxv == F{0} ? F{0} : delta / maxv;
    const F v = maxv;

    return hsv_t<F>{h, s, v};
}

template <typename F>
constexpr hsl_t<F> rgb_to_hsl(color_t<F> color) noexcept
{
    const F r = clamp01(color.r());
    const F g = clamp01(color.g());
    const F b = clamp01(color.b());

    const F maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const F minv = r < g ? (r < b ? r : b) : (g < b ? g : b);
    const F delta = maxv - minv;

    const F h = hue_from_rgb(r, g, b, maxv, delta);
    const F l = (maxv + minv) * F{0.5};
    const F denom = F{1} - absd(F{2} * l - F{1});
    const F s = delta == F{0} ? F{0} : delta / denom;

    return hsl_t<F>{h, s, l};
}

template <typename F>
constexpr hsi_t<F> rgb_to_hsi(color_t<F> color) noexcept
{
    const F r = clamp01(color.r());
    const F g = clamp01(color.g());
    const F b = clamp01(color.b());

    const F maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const F minv = r < g ? (r < b ? r : b) : (g < b ? g : b);
    const F delta = maxv - minv;

    const F h = hue_from_rgb(r, g, b, maxv, delta);
    const F i = (r + g + b) / F{3};
    const F s = i == F{0} ? F{0} : F{1} - minv / i;

    return hsi_t<F>{h, s, i};
}

template <typename F>
constexpr cmyk_t<F> rgb_to_cmyk(color_t<F> color) noexcept
{
    const F r = clamp01(color.r());
    const F g = clamp01(color.g());
    const F b = clamp01(color.b());

    const F maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const F k = F{1} - maxv;

    if (k >= F{1})
        return cmyk_t<F>{F{0}, F{0}, F{0}, F{1}};

    const F inv = F{1} - k;
    return cmyk_t<F>{
        (F{1} - r - k) / inv,
        (F{1} - g - k) / inv,
        (F{1} - b - k) / inv,
        k
    };
}

template <typename F>
constexpr uint8_t unorm8(F x) noexcept
{
    return static_cast<uint8_t>(clamp01(x) * F{255} + F{0.5});
}

template <typename F>
constexpr F unorm8_inv(uint8_t x) noexcept
{
    return static_cast<F>(x) / F{255};
}

template <typename F>
constexpr rgb8_t rgb_to_rgb8(color_t<F> color) noexcept
{
    return rgb8_t{unorm8(color.r()), unorm8(color.g()), unorm8(color.b())};
}

template <typename F>
constexpr rgba8_t rgb_to_rgba8(color_t<F> color, F a) noexcept
{
    return rgba8_t{unorm8(color.r()), unorm8(color.g()), unorm8(color.b()), unorm8(a)};
}

template <typename F>
constexpr F luminance_rgb(F r, F g, F b) noexcept
{
    return static_cast<F>(0.2126) * r + static_cast<F>(0.7152) * g + static_cast<F>(0.0722) * b;
}

template <typename F>
constexpr F linear_from_srgb(F x) noexcept
{
    if (x <= static_cast<F>(0.04045)) return x / static_cast<F>(12.92);
    return std::pow((x + static_cast<F>(0.055)) / static_cast<F>(1.055), static_cast<F>(2.4));
}

template <typename F>
constexpr F srgb_from_linear(F x) noexcept
{
    if (x <= static_cast<F>(0.0031308)) return x * static_cast<F>(12.92);
    return static_cast<F>(1.055) * std::pow(x, static_cast<F>(1.0 / 2.4)) - static_cast<F>(0.055);
}

template <typename F>
constexpr F linear_from_srgb_approx(F x) noexcept
{
    return std::pow(x, static_cast<F>(2.2));
}

template <typename F>
constexpr F srgb_from_linear_approx(F x) noexcept
{
    return std::pow(x, static_cast<F>(1.0 / 2.2));
}

template <typename F>
constexpr F cube_root(F x) noexcept
{
    return std::cbrt(x);
}

template <typename F>
constexpr F lab_forward(F t) noexcept
{
    if (t > static_cast<F>(0.008856451679035631)) return cube_root(t);
    return (static_cast<F>(903.2962962962963) * t + static_cast<F>(16)) / static_cast<F>(116);
}

template <typename F>
constexpr F lab_inverse(F t) noexcept
{
    const F t3 = t * t * t;
    if (t3 > static_cast<F>(0.008856451679035631)) return t3;
    return (static_cast<F>(116) * t - static_cast<F>(16)) / static_cast<F>(903.2962962962963);
}

template <typename F>
constexpr xyz_t<F> linear_rgb_to_xyz(F r, F g, F b) noexcept
{
    return xyz_t<F>{
        static_cast<F>(0.4124564) * r + static_cast<F>(0.3575761) * g + static_cast<F>(0.1804375) * b,
        static_cast<F>(0.2126729) * r + static_cast<F>(0.7151522) * g + static_cast<F>(0.0721750) * b,
        static_cast<F>(0.0193339) * r + static_cast<F>(0.1191920) * g + static_cast<F>(0.9503041) * b
    };
}

template <typename F>
constexpr color_t<F> linear_rgb_from_xyz(const xyz_t<F>& v) noexcept
{
    return color_t<F>{
         static_cast<F>(3.2404542) * v.x - static_cast<F>(1.5371385) * v.y - static_cast<F>(0.4985314) * v.z,
        -static_cast<F>(0.9692660) * v.x + static_cast<F>(1.8760108) * v.y + static_cast<F>(0.0415560) * v.z,
         static_cast<F>(0.0556434) * v.x - static_cast<F>(0.2040259) * v.y + static_cast<F>(1.0572252) * v.z
    };
}

template <typename F>
constexpr lab_t<F> xyz_to_lab(const xyz_t<F>& v) noexcept
{
    constexpr F white_x = static_cast<F>(0.95047);
    constexpr F white_y = static_cast<F>(1.0);
    constexpr F white_z = static_cast<F>(1.08883);

    const F fx = lab_forward(v.x / white_x);
    const F fy = lab_forward(v.y / white_y);
    const F fz = lab_forward(v.z / white_z);

    return lab_t<F>{
        F{116} * fy - F{16},
        F{500} * (fx - fy),
        F{200} * (fy - fz)
    };
}

template <typename F>
constexpr xyz_t<F> lab_to_xyz(const lab_t<F>& v) noexcept
{
    constexpr F white_x = static_cast<F>(0.95047);
    constexpr F white_y = static_cast<F>(1.0);
    constexpr F white_z = static_cast<F>(1.08883);

    const F fy = (v.l + F{16}) / F{116};
    const F fx = fy + v.a / F{500};
    const F fz = fy - v.b / F{200};

    return xyz_t<F>{
        lab_inverse(fx) * white_x,
        lab_inverse(fy) * white_y,
        lab_inverse(fz) * white_z
    };
}

template <arithmetic T, typename Fn>
constexpr auto map1(const colour_t<T>& c, Fn f) noexcept
{
    using E = math_detail::promote_t<T>;
    return colour_t<T>{
        math_detail::make_num<T>(f(static_cast<E>(c[0]))),
        math_detail::make_num<T>(f(static_cast<E>(c[1]))),
        math_detail::make_num<T>(f(static_cast<E>(c[2]))),
        math_detail::make_num<T>(f(static_cast<E>(c[3])))
    };
}

template <arithmetic T, typename Fn>
constexpr auto map1(const color_t<T>& c, Fn f) noexcept
{
    using E = math_detail::promote_t<T>;
    return color_t<T>{
        math_detail::make_num<T>(f(static_cast<E>(c[0]))),
        math_detail::make_num<T>(f(static_cast<E>(c[1]))),
        math_detail::make_num<T>(f(static_cast<E>(c[2])))
    };
}

template <arithmetic T, typename Fn>
constexpr auto map_rgb(const colour_t<T>& c, Fn f) noexcept
{
    using E = math_detail::promote_t<T>;
    return colour_t<T>{
        math_detail::make_num<T>(f(static_cast<E>(c[0]))),
        math_detail::make_num<T>(f(static_cast<E>(c[1]))),
        math_detail::make_num<T>(f(static_cast<E>(c[2]))),
        c[3]
    };
}

template <arithmetic T, arithmetic U, typename Fn>
constexpr auto map2(const colour_t<T>& a, const colour_t<U>& b, Fn f) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using E = math_detail::promote_t<R>;
    return colour_t<R>{
        math_detail::make_num<R>(f(static_cast<E>(a[0]), static_cast<E>(b[0]))),
        math_detail::make_num<R>(f(static_cast<E>(a[1]), static_cast<E>(b[1]))),
        math_detail::make_num<R>(f(static_cast<E>(a[2]), static_cast<E>(b[2]))),
        math_detail::make_num<R>(f(static_cast<E>(a[3]), static_cast<E>(b[3])))
    };
}

template <arithmetic T, arithmetic U, typename Fn>
constexpr auto map2(const color_t<T>& a, const color_t<U>& b, Fn f) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using E = math_detail::promote_t<R>;
    return color_t<R>{
        math_detail::make_num<R>(f(static_cast<E>(a[0]), static_cast<E>(b[0]))),
        math_detail::make_num<R>(f(static_cast<E>(a[1]), static_cast<E>(b[1]))),
        math_detail::make_num<R>(f(static_cast<E>(a[2]), static_cast<E>(b[2])))
    };
}

template <arithmetic T, arithmetic S, typename Fn>
constexpr auto map2s(const colour_t<T>& a, S s, Fn f) noexcept
{
    using R = math_detail::unify_t<T, S>;
    using E = math_detail::promote_t<R>;
    const E v = static_cast<E>(s);
    return colour_t<R>{
        math_detail::make_num<R>(f(static_cast<E>(a[0]), v)),
        math_detail::make_num<R>(f(static_cast<E>(a[1]), v)),
        math_detail::make_num<R>(f(static_cast<E>(a[2]), v)),
        math_detail::make_num<R>(f(static_cast<E>(a[3]), v))
    };
}

template <arithmetic T, arithmetic S, typename Fn>
constexpr auto map2s(const color_t<T>& a, S s, Fn f) noexcept
{
    using R = math_detail::unify_t<T, S>;
    using E = math_detail::promote_t<R>;
    const E v = static_cast<E>(s);
    return color_t<R>{
        math_detail::make_num<R>(f(static_cast<E>(a[0]), v)),
        math_detail::make_num<R>(f(static_cast<E>(a[1]), v)),
        math_detail::make_num<R>(f(static_cast<E>(a[2]), v))
    };
}

template <arithmetic T, arithmetic U, arithmetic V, typename Fn>
constexpr auto map3s(const colour_t<T>& a, const colour_t<U>& b, V t, Fn f) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using E = math_detail::promote_t<R>;
    const E s = static_cast<E>(t);
    return colour_t<R>{
        math_detail::make_num<R>(f(static_cast<E>(a[0]), static_cast<E>(b[0]), s)),
        math_detail::make_num<R>(f(static_cast<E>(a[1]), static_cast<E>(b[1]), s)),
        math_detail::make_num<R>(f(static_cast<E>(a[2]), static_cast<E>(b[2]), s)),
        math_detail::make_num<R>(f(static_cast<E>(a[3]), static_cast<E>(b[3]), s))
    };
}

template <arithmetic T, arithmetic U, arithmetic V, typename Fn>
constexpr auto map3s(const color_t<T>& a, const color_t<U>& b, V t, Fn f) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using E = math_detail::promote_t<R>;
    const E s = static_cast<E>(t);
    return color_t<R>{
        math_detail::make_num<R>(f(static_cast<E>(a[0]), static_cast<E>(b[0]), s)),
        math_detail::make_num<R>(f(static_cast<E>(a[1]), static_cast<E>(b[1]), s)),
        math_detail::make_num<R>(f(static_cast<E>(a[2]), static_cast<E>(b[2]), s))
    };
}
}

// MARK: from
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto from_hsv(T h, U s, V v) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using F = math_detail::promote_t<R>;
    const color_t<F> c = colour_detail::hsv_to_rgb<F>(static_cast<F>(h), static_cast<F>(s), static_cast<F>(v));
    return color_t<R>{
        math_detail::make_num<R>(c.r()),
        math_detail::make_num<R>(c.g()),
        math_detail::make_num<R>(c.b())
    };
}
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto from_hsl(T h, U s, V l) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using F = math_detail::promote_t<R>;
    const color_t<F> c = colour_detail::hsl_to_rgb<F>(static_cast<F>(h), static_cast<F>(s), static_cast<F>(l));
    return color_t<R>{
        math_detail::make_num<R>(c.r()),
        math_detail::make_num<R>(c.g()),
        math_detail::make_num<R>(c.b())
    };
}
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto from_hsi(T h, U s, V i) noexcept
{
    using R = math_detail::unify_t<T, U, V>;
    using F = math_detail::promote_t<R>;
    const color_t<F> c = colour_detail::hsi_to_rgb<F>(static_cast<F>(h), static_cast<F>(s), static_cast<F>(i));
    return color_t<R>{
        math_detail::make_num<R>(c.r()),
        math_detail::make_num<R>(c.g()),
        math_detail::make_num<R>(c.b())
    };
}
template <arithmetic T, arithmetic U, arithmetic V, arithmetic W>
constexpr auto from_cmyk(T c, U m, V y, W k) noexcept
{
    using R = math_detail::unify_t<T, U, V, W>;
    using F = math_detail::promote_t<R>;
    const color_t<F> v = colour_detail::cmyk_to_rgb<F>(
        static_cast<F>(c), static_cast<F>(m), static_cast<F>(y), static_cast<F>(k));
    return color_t<R>{
        math_detail::make_num<R>(v.r()),
        math_detail::make_num<R>(v.g()),
        math_detail::make_num<R>(v.b())
    };
}
template <arithmetic T>
constexpr auto from_rgb8(uint8_t r, uint8_t g, uint8_t b) noexcept
{
    using F = math_detail::promote_t<T>;
    const color_t<F> v = colour_detail::rgb8_to_rgb<F>(r, g, b);
    return color_t<T>{
        math_detail::make_num<T>(v.r()),
        math_detail::make_num<T>(v.g()),
        math_detail::make_num<T>(v.b())
    };
}
template <arithmetic T>
constexpr auto from_rgba8(const rgba8_t& v) noexcept
{
    using F = math_detail::promote_t<T>;
    return colour_t<T>{
        math_detail::make_num<T>(colour_detail::unorm8_inv<F>(v.r)),
        math_detail::make_num<T>(colour_detail::unorm8_inv<F>(v.g)),
        math_detail::make_num<T>(colour_detail::unorm8_inv<F>(v.b)),
        math_detail::make_num<T>(colour_detail::unorm8_inv<F>(v.a))
    };
}

// MARK: to
template <arithmetic T>
constexpr auto to_hsv(const color_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    const hsv_t<F> v = colour_detail::rgb_to_hsv<F>(
        color_t<F>{ static_cast<F>(c.r()), static_cast<F>(c.g()), static_cast<F>(c.b()) });
    return hsv_t<T>{
        math_detail::make_num<T>(v.h),
        math_detail::make_num<T>(v.s),
        math_detail::make_num<T>(v.v)
    };
}
template <arithmetic T>
constexpr auto to_hsl(const color_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    const hsl_t<F> v = colour_detail::rgb_to_hsl<F>(
        color_t<F>{ static_cast<F>(c.r()), static_cast<F>(c.g()), static_cast<F>(c.b()) });
    return hsl_t<T>{
        math_detail::make_num<T>(v.h),
        math_detail::make_num<T>(v.s),
        math_detail::make_num<T>(v.l)
    };
}
template <arithmetic T>
constexpr auto to_hsi(const color_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    const hsi_t<F> v = colour_detail::rgb_to_hsi<F>(
        color_t<F>{ static_cast<F>(c.r()), static_cast<F>(c.g()), static_cast<F>(c.b()) });
    return hsi_t<T>{
        math_detail::make_num<T>(v.h),
        math_detail::make_num<T>(v.s),
        math_detail::make_num<T>(v.i)
    };
}
template <arithmetic T>
constexpr auto to_cmyk(const color_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    const cmyk_t<F> v = colour_detail::rgb_to_cmyk<F>(
        color_t<F>{ static_cast<F>(c.r()), static_cast<F>(c.g()), static_cast<F>(c.b()) });
    return cmyk_t<T>{
        math_detail::make_num<T>(v.c),
        math_detail::make_num<T>(v.m),
        math_detail::make_num<T>(v.y),
        math_detail::make_num<T>(v.k)
    };
}
template <arithmetic T>
constexpr auto to_rgb8(const color_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    return colour_detail::rgb_to_rgb8<F>(
        color_t<F>{ static_cast<F>(c.r()), static_cast<F>(c.g()), static_cast<F>(c.b()) });
}
template <arithmetic T>
constexpr auto to_rgba8(const colour_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    return colour_detail::rgb_to_rgba8<F>(
        color_t<F>{ static_cast<F>(c.r()), static_cast<F>(c.g()), static_cast<F>(c.b()) },
        static_cast<F>(c.a())
    );
}

// MARK: pack
template <arithmetic T>
constexpr auto to_rgba32(const colour_t<T>& c) noexcept
{
    const rgba8_t v = to_rgba8(c);
    return (static_cast<uint32_t>(v.r) << 24) |
        (static_cast<uint32_t>(v.g) << 16) |
        (static_cast<uint32_t>(v.b) << 8) |
        static_cast<uint32_t>(v.a);
}
template <arithmetic T>
constexpr auto from_rgba32(uint32_t v) noexcept
{
    return from_rgba8<T>(rgba8_t{
        static_cast<uint8_t>((v >> 24) & 0xFFu),
        static_cast<uint8_t>((v >> 16) & 0xFFu),
        static_cast<uint8_t>((v >> 8) & 0xFFu),
        static_cast<uint8_t>(v & 0xFFu)
    });
}
template <arithmetic T>
constexpr auto to_rgb24(const color_t<T>& c) noexcept
{
    const rgb8_t v = to_rgb8(c);
    return (static_cast<uint32_t>(v.r) << 16) |
        (static_cast<uint32_t>(v.g) << 8) |
        static_cast<uint32_t>(v.b);
}
template <arithmetic T>
constexpr auto from_rgb24(uint32_t v) noexcept
{
    return from_rgb8<T>(
        static_cast<uint8_t>((v >> 16) & 0xFFu),
        static_cast<uint8_t>((v >> 8) & 0xFFu),
        static_cast<uint8_t>(v & 0xFFu)
    );
}

// MARK: abs / invert
template <arithmetic T>
constexpr auto abs(const colour_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x) { return ::kawaii_internal::mth::abs(x); });
}
template <arithmetic T>
constexpr auto abs(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x) { return ::kawaii_internal::mth::abs(x); });
}
template <arithmetic T>
constexpr auto invert(const colour_t<T>& c) noexcept
{
    return colour_detail::map_rgb(c, [](auto x) { return decltype(x){1} - x; });
}
template <arithmetic T, arithmetic U>
constexpr auto invert(const colour_t<T>& c, U amount) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F a = static_cast<F>(amount);
    return colour_detail::map_rgb(colour_t<R>(c), [a](auto x) { return x + (decltype(x){1} - decltype(x){2} * x) * a; });
}
template <arithmetic T>
constexpr auto invert(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x) { return decltype(x){1} - x; });
}
template <arithmetic T, arithmetic U>
constexpr auto invert(const color_t<T>& c, U amount) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F a = static_cast<F>(amount);
    return colour_detail::map1(color_t<R>(c), [a](auto x) { return x + (decltype(x){1} - decltype(x){2} * x) * a; });
}

// MARK: min / max / clamp
template <arithmetic T, arithmetic U>
constexpr auto min(const colour_t<T>& a, const colour_t<U>& b) noexcept
{
    return colour_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::min(x, y); });
}
template <arithmetic T, arithmetic U>
constexpr auto min(const colour_t<T>& a, U b) noexcept
{
    return colour_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::min(x, y); });
}
template <arithmetic T, arithmetic U>
constexpr auto min(U a, const colour_t<T>& b) noexcept
{
    return colour_detail::map2s(b, a, [](auto x, auto y) { return ::kawaii_internal::mth::min(y, x); });
}
template <arithmetic T, arithmetic U>
constexpr auto min(const color_t<T>& a, const color_t<U>& b) noexcept
{
    return colour_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::min(x, y); });
}
template <arithmetic T, arithmetic U>
constexpr auto min(const color_t<T>& a, U b) noexcept
{
    return colour_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::min(x, y); });
}
template <arithmetic T, arithmetic U>
constexpr auto min(U a, const color_t<T>& b) noexcept
{
    return colour_detail::map2s(b, a, [](auto x, auto y) { return ::kawaii_internal::mth::min(y, x); });
}
template <arithmetic T, arithmetic U>
constexpr auto max(const colour_t<T>& a, const colour_t<U>& b) noexcept
{
    return colour_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::max(x, y); });
}
template <arithmetic T, arithmetic U>
constexpr auto max(const colour_t<T>& a, U b) noexcept
{
    return colour_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::max(x, y); });
}
template <arithmetic T, arithmetic U>
constexpr auto max(U a, const colour_t<T>& b) noexcept
{
    return colour_detail::map2s(b, a, [](auto x, auto y) { return ::kawaii_internal::mth::max(y, x); });
}
template <arithmetic T, arithmetic U>
constexpr auto max(const color_t<T>& a, const color_t<U>& b) noexcept
{
    return colour_detail::map2(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::max(x, y); });
}
template <arithmetic T, arithmetic U>
constexpr auto max(const color_t<T>& a, U b) noexcept
{
    return colour_detail::map2s(a, b, [](auto x, auto y) { return ::kawaii_internal::mth::max(x, y); });
}
template <arithmetic T, arithmetic U>
constexpr auto max(U a, const color_t<T>& b) noexcept
{
    return colour_detail::map2s(b, a, [](auto x, auto y) { return ::kawaii_internal::mth::max(y, x); });
}
template <arithmetic T, arithmetic L, arithmetic H>
constexpr auto clamp(const colour_t<T>& c, L lo, H hi) noexcept
{
    assert(static_cast<L>(lo) <= static_cast<H>(hi) && "clamp: lo must be <= hi");
    return min(max(c, lo), hi);
}
template <arithmetic T, arithmetic L, arithmetic H>
constexpr auto clamp(const color_t<T>& c, L lo, H hi) noexcept
{
    assert(static_cast<L>(lo) <= static_cast<H>(hi) && "clamp: lo must be <= hi");
    return min(max(c, lo), hi);
}

// MARK: lerp / saturate
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto lerp(const colour_t<T>& a, const colour_t<U>& b, V t) noexcept
{
    return colour_detail::map3s(a, b, t, [](auto x, auto y, auto z)
    {
        return ::kawaii_internal::mth::lerp(x, y, z);
    });
}
template <arithmetic T, arithmetic U, arithmetic V>
constexpr auto lerp(const color_t<T>& a, const color_t<U>& b, V t) noexcept
{
    return colour_detail::map3s(a, b, t, [](auto x, auto y, auto z)
    {
        return ::kawaii_internal::mth::lerp(x, y, z);
    });
}
template <arithmetic T>
constexpr auto saturate(const colour_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x) { return ::kawaii_internal::mth::saturate(x); });
}
template <arithmetic T>
constexpr auto saturate(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x) { return ::kawaii_internal::mth::saturate(x); });
}

// MARK: approx_equal / is
template <arithmetic T, arithmetic U>
constexpr bool approx_equal(const colour_t<T>& a, const colour_t<U>& b) noexcept
{
    for (size_t i = 0; i < 4; ++i)
        if (!::kawaii_internal::mth::approx_equal(a[i], b[i]))
            return false;
    return true;
}
template <arithmetic T, arithmetic U, arithmetic E>
constexpr bool approx_equal(const colour_t<T>& a, const colour_t<U>& b, E eps) noexcept
{
    for (size_t i = 0; i < 4; ++i)
        if (!::kawaii_internal::mth::approx_equal(a[i], b[i], eps))
            return false;
    return true;
}
template <arithmetic T, arithmetic U>
constexpr bool approx_equal(const color_t<T>& a, const color_t<U>& b) noexcept
{
    for (size_t i = 0; i < 3; ++i)
        if (!::kawaii_internal::mth::approx_equal(a[i], b[i]))
            return false;
    return true;
}
template <arithmetic T, arithmetic U, arithmetic E>
constexpr bool approx_equal(const color_t<T>& a, const color_t<U>& b, E eps) noexcept
{
    for (size_t i = 0; i < 3; ++i)
        if (!::kawaii_internal::mth::approx_equal(a[i], b[i], eps))
            return false;
    return true;
}
template <arithmetic T>
constexpr bool any_nan(const colour_t<T>& c) noexcept
{
    for (size_t i = 0; i < 4; ++i)
        if (::kawaii_internal::mth::isnan(c[i]))
            return true;
    return false;
}
template <arithmetic T>
constexpr bool any_nan(const color_t<T>& c) noexcept
{
    for (size_t i = 0; i < 3; ++i)
        if (::kawaii_internal::mth::isnan(c[i]))
            return true;
    return false;
}
template <arithmetic T>
constexpr bool all_finite(const colour_t<T>& c) noexcept
{
    for (size_t i = 0; i < 4; ++i)
        if (!::kawaii_internal::mth::isfinite(c[i]))
            return false;
    return true;
}
template <arithmetic T>
constexpr bool all_finite(const color_t<T>& c) noexcept
{
    for (size_t i = 0; i < 3; ++i)
        if (!::kawaii_internal::mth::isfinite(c[i]))
            return false;
    return true;
}

// MARK: luminance
template <arithmetic T>
constexpr T luminance(const color_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(colour_detail::luminance_rgb<F>(
        static_cast<F>(c.r()), static_cast<F>(c.g()), static_cast<F>(c.b())
    ));
}
template <arithmetic T>
constexpr T relative_luminance(const color_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    return math_detail::make_num<T>(colour_detail::luminance_rgb<F>(
        colour_detail::linear_from_srgb<F>(static_cast<F>(c.r())),
        colour_detail::linear_from_srgb<F>(static_cast<F>(c.g())),
        colour_detail::linear_from_srgb<F>(static_cast<F>(c.b()))
    ));
}

// MARK: grayscale
template <arithmetic T>
constexpr auto grayscale(const color_t<T>& c) noexcept
{
    const T l = luminance(c);
    return color_t<T>{l, l, l};
}
template <arithmetic T>
constexpr auto grayscale(const colour_t<T>& c) noexcept
{
    const T l = luminance(color_t<T>{c.r(), c.g(), c.b()});
    return colour_t<T>{l, l, l, c.a()};
}

// MARK: premultiply / unpremultiply
template <arithmetic T>
constexpr auto premultiply(const colour_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    const F a = static_cast<F>(c.a());
    return colour_t<T>{
        math_detail::make_num<T>(static_cast<F>(c.r()) * a),
        math_detail::make_num<T>(static_cast<F>(c.g()) * a),
        math_detail::make_num<T>(static_cast<F>(c.b()) * a),
        c.a()
    };
}
template <arithmetic T>
constexpr auto unpremultiply(const colour_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    const F a = static_cast<F>(c.a());
    const F inv = a == F{0} ? F{0} : F{1} / a;
    return colour_t<T>{
        math_detail::make_num<T>(static_cast<F>(c.r()) * inv),
        math_detail::make_num<T>(static_cast<F>(c.g()) * inv),
        math_detail::make_num<T>(static_cast<F>(c.b()) * inv),
        c.a()
    };
}

// MARK: blend_mode_t
enum class blend_mode_t : uint8_t
{
    normal = 0,
    add,
    multiply,
    screen,
    overlay,
    darken,
    lighten,
    difference
};
inline constexpr blend_mode_t blend_mode_normal = blend_mode_t::normal;
inline constexpr blend_mode_t blend_mode_add = blend_mode_t::add;
inline constexpr blend_mode_t blend_mode_multiply = blend_mode_t::multiply;
inline constexpr blend_mode_t blend_mode_screen = blend_mode_t::screen;
inline constexpr blend_mode_t blend_mode_overlay = blend_mode_t::overlay;
inline constexpr blend_mode_t blend_mode_darken = blend_mode_t::darken;
inline constexpr blend_mode_t blend_mode_lighten = blend_mode_t::lighten;
inline constexpr blend_mode_t blend_mode_difference = blend_mode_t::difference;

// MARK: blend
template <arithmetic T, arithmetic U>
constexpr auto blend(const colour_t<T>& src, const colour_t<U>& dst, blend_mode_t mode) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const auto mix = [mode](F s, F d) noexcept -> F
    {
        switch (mode)
        {
        case blend_mode_t::add: return s + d;
        case blend_mode_t::multiply: return s * d;
        case blend_mode_t::screen: return F{1} - (F{1} - s) * (F{1} - d);
        case blend_mode_t::overlay:
            return d <= F{0.5} ? F{2} * s * d : F{1} - F{2} * (F{1} - s) * (F{1} - d);
        case blend_mode_t::darken: return s < d ? s : d;
        case blend_mode_t::lighten: return s > d ? s : d;
        case blend_mode_t::difference: return s > d ? s - d : d - s;
        default: return s;
        }
    };
    const F sa = static_cast<F>(src.a());
    const F da = static_cast<F>(dst.a());
    return colour_t<R>{
        math_detail::make_num<R>(mix(static_cast<F>(src.r()), static_cast<F>(dst.r()))),
        math_detail::make_num<R>(mix(static_cast<F>(src.g()), static_cast<F>(dst.g()))),
        math_detail::make_num<R>(mix(static_cast<F>(src.b()), static_cast<F>(dst.b()))),
        math_detail::make_num<R>(sa + da * (F{1} - sa))
    };
}

// MARK: composite
template <arithmetic T, arithmetic U>
constexpr auto composite(const colour_t<T>& src, const colour_t<U>& dst, blend_mode_t mode) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const colour_t<R> mixed = blend(src, dst, mode);
    const F sa = static_cast<F>(src.a());
    const F da = static_cast<F>(dst.a());
    const F ao = sa + da * (F{1} - sa);
    const F inv = ao == F{0} ? F{0} : F{1} / ao;
    const F ksrc = sa * (F{1} - da);
    const F kmix = sa * da;
    const F kdst = da * (F{1} - sa);
    return colour_t<R>{
        math_detail::make_num<R>((ksrc * static_cast<F>(src.r()) + kmix * static_cast<F>(mixed.r()) + kdst * static_cast<F>(dst.r())) * inv),
        math_detail::make_num<R>((ksrc * static_cast<F>(src.g()) + kmix * static_cast<F>(mixed.g()) + kdst * static_cast<F>(dst.g())) * inv),
        math_detail::make_num<R>((ksrc * static_cast<F>(src.b()) + kmix * static_cast<F>(mixed.b()) + kdst * static_cast<F>(dst.b())) * inv),
        math_detail::make_num<R>(ao)
    };
}
template <arithmetic T, arithmetic U>
constexpr auto composite(const colour_t<T>& src, const colour_t<U>& dst) noexcept
{
    return composite(src, dst, blend_mode_normal);
}

// MARK: contrast_ratio
template <arithmetic T, arithmetic U>
constexpr auto contrast_ratio(const color_t<T>& a, const color_t<U>& b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    F light = static_cast<F>(relative_luminance(a));
    F dark = static_cast<F>(relative_luminance(b));
    if (light < dark)
    {
        const F t = light;
        light = dark;
        dark = t;
    }
    const F offset = static_cast<F>(0.05);
    return math_detail::make_num<R>((light + offset) / (dark + offset));
}

// MARK: gamma
template <arithmetic T>
constexpr auto to_linear(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x)
    {
        return colour_detail::linear_from_srgb(x);
    });
}
template <arithmetic T>
constexpr auto to_linear(const colour_t<T>& c) noexcept
{
    return colour_detail::map_rgb(c, [](auto x)
    {
        return colour_detail::linear_from_srgb(x);
    });
}
template <arithmetic T>
constexpr auto to_srgb(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x)
    {
        return colour_detail::srgb_from_linear(x);
    });
}
template <arithmetic T>
constexpr auto to_srgb(const colour_t<T>& c) noexcept
{
    return colour_detail::map_rgb(c, [](auto x)
    {
        return colour_detail::srgb_from_linear(x);
    });
}
template <arithmetic T>
constexpr auto to_linear_approx(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x)
    {
        return colour_detail::linear_from_srgb_approx(x);
    });
}
template <arithmetic T>
constexpr auto to_linear_approx(const colour_t<T>& c) noexcept
{
    return colour_detail::map_rgb(c, [](auto x)
    {
        return colour_detail::linear_from_srgb_approx(x);
    });
}
template <arithmetic T>
constexpr auto to_srgb_approx(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x)
    {
        return colour_detail::srgb_from_linear_approx(x);
    });
}
template <arithmetic T>
constexpr auto to_srgb_approx(const colour_t<T>& c) noexcept
{
    return colour_detail::map_rgb(c, [](auto x)
    {
        return colour_detail::srgb_from_linear_approx(x);
    });
}

// MARK: adjust
template <arithmetic T, arithmetic U>
constexpr auto brighten(const color_t<T>& c, U amount) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F a = static_cast<F>(amount);
    return colour_detail::map1(color_t<R>(c), [a](auto x) { return x + a; });
}
template <arithmetic T, arithmetic U>
constexpr auto brighten(const colour_t<T>& c, U amount) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F a = static_cast<F>(amount);
    return colour_detail::map_rgb(colour_t<R>(c), [a](auto x) { return x + a; });
}
template <arithmetic T, arithmetic U>
constexpr auto darken(const color_t<T>& c, U amount) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F a = static_cast<F>(amount);
    return colour_detail::map1(color_t<R>(c), [a](auto x) { return x - a; });
}
template <arithmetic T, arithmetic U>
constexpr auto darken(const colour_t<T>& c, U amount) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F a = static_cast<F>(amount);
    return colour_detail::map_rgb(colour_t<R>(c), [a](auto x) { return x - a; });
}
template <arithmetic T, arithmetic U>
constexpr auto adjust_saturation(const color_t<T>& c, U factor) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const color_t<R> cr(c);
    const F l = static_cast<F>(luminance(cr));
    const F f = static_cast<F>(factor);
    return colour_detail::map1(cr, [l, f](auto x) { return l + (x - l) * f; });
}
template <arithmetic T, arithmetic U>
constexpr auto adjust_saturation(const colour_t<T>& c, U factor) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const colour_t<R> cr(c);
    const F l = static_cast<F>(luminance(color_t<R>{ cr.r(), cr.g(), cr.b() }));
    const F f = static_cast<F>(factor);
    return colour_detail::map_rgb(cr, [l, f](auto x) { return l + (x - l) * f; });
}
template <arithmetic T, arithmetic U>
constexpr auto adjust_contrast(const color_t<T>& c, U amount) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F a = static_cast<F>(amount);
    const F half = static_cast<F>(0.5);
    return colour_detail::map1(color_t<R>(c), [a, half](auto x) { return (x - half) * a + half; });
}
template <arithmetic T, arithmetic U>
constexpr auto adjust_contrast(const colour_t<T>& c, U amount) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F a = static_cast<F>(amount);
    const F half = static_cast<F>(0.5);
    return colour_detail::map_rgb(colour_t<R>(c), [a, half](auto x) { return (x - half) * a + half; });
}
template <arithmetic T, arithmetic U>
constexpr auto adjust_exposure(const color_t<T>& c, U stops) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F g = ::kawaii_internal::mth::exp2(static_cast<F>(stops));
    return colour_detail::map1(color_t<R>(c), [g](auto x) { return x * g; });
}
template <arithmetic T, arithmetic U>
constexpr auto adjust_exposure(const colour_t<T>& c, U stops) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F g = ::kawaii_internal::mth::exp2(static_cast<F>(stops));
    return colour_detail::map_rgb(colour_t<R>(c), [g](auto x) { return x * g; });
}

// MARK: xyz / lab
template <arithmetic T>
constexpr auto to_xyz(const color_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    const xyz_t<F> v = colour_detail::linear_rgb_to_xyz<F>(
        colour_detail::linear_from_srgb<F>(static_cast<F>(c.r())),
        colour_detail::linear_from_srgb<F>(static_cast<F>(c.g())),
        colour_detail::linear_from_srgb<F>(static_cast<F>(c.b())));
    return xyz_t<T>{
        math_detail::make_num<T>(v.x),
        math_detail::make_num<T>(v.y),
        math_detail::make_num<T>(v.z)
    };
}
template <arithmetic T>
constexpr auto from_xyz(const xyz_t<T>& v) noexcept
{
    using F = math_detail::promote_t<T>;
    const color_t<F> lin = colour_detail::linear_rgb_from_xyz<F>(xyz_t<F>{
        static_cast<F>(v.x), static_cast<F>(v.y), static_cast<F>(v.z) });
    return color_t<T>{
        math_detail::make_num<T>(colour_detail::srgb_from_linear<F>(lin.r())),
        math_detail::make_num<T>(colour_detail::srgb_from_linear<F>(lin.g())),
        math_detail::make_num<T>(colour_detail::srgb_from_linear<F>(lin.b()))
    };
}
template <arithmetic T>
constexpr auto to_lab(const color_t<T>& c) noexcept
{
    using F = math_detail::promote_t<T>;
    const xyz_t<T> v = to_xyz(c);
    const lab_t<F> lab = colour_detail::xyz_to_lab<F>(xyz_t<F>{
        static_cast<F>(v.x), static_cast<F>(v.y), static_cast<F>(v.z) });
    return lab_t<T>{
        math_detail::make_num<T>(lab.l),
        math_detail::make_num<T>(lab.a),
        math_detail::make_num<T>(lab.b)
    };
}
template <arithmetic T>
constexpr auto from_lab(const lab_t<T>& v) noexcept
{
    using F = math_detail::promote_t<T>;
    const xyz_t<F> xyz = colour_detail::lab_to_xyz<F>(lab_t<F>{
        static_cast<F>(v.l), static_cast<F>(v.a), static_cast<F>(v.b) });
    return from_xyz<T>(xyz_t<T>{
        math_detail::make_num<T>(xyz.x),
        math_detail::make_num<T>(xyz.y),
        math_detail::make_num<T>(xyz.z)
    });
}

// MARK: difference
template <arithmetic T, arithmetic U>
constexpr auto difference(const color_t<T>& a, const color_t<U>& b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const F dr = static_cast<F>(a.r()) - static_cast<F>(b.r());
    const F dg = static_cast<F>(a.g()) - static_cast<F>(b.g());
    const F db = static_cast<F>(a.b()) - static_cast<F>(b.b());
    return math_detail::make_num<R>(::kawaii_internal::mth::sqrt(dr * dr + dg * dg + db * db));
}
template <arithmetic T, arithmetic U>
constexpr auto difference_cie76(const color_t<T>& a, const color_t<U>& b) noexcept
{
    using R = math_detail::unify_t<T, U>;
    using F = math_detail::promote_t<R>;
    const lab_t<R> la = to_lab(color_t<R>(a));
    const lab_t<R> lb = to_lab(color_t<R>(b));
    const F dl = static_cast<F>(la.l) - static_cast<F>(lb.l);
    const F da = static_cast<F>(la.a) - static_cast<F>(lb.a);
    const F db = static_cast<F>(la.b) - static_cast<F>(lb.b);
    return math_detail::make_num<R>(::kawaii_internal::mth::sqrt(dl * dl + da * da + db * db));
}
}
namespace kawaii::mth
{
template <arithmetic T> using colour = ::kawaii_internal::mth::colour_t<T>;
template <arithmetic T> using color = ::kawaii_internal::mth::color_t<T>;
template <arithmetic T> using hsv = ::kawaii_internal::mth::hsv_t<T>;
template <arithmetic T> using hsl = ::kawaii_internal::mth::hsl_t<T>;
template <arithmetic T> using hsi = ::kawaii_internal::mth::hsi_t<T>;
template <arithmetic T> using cmyk = ::kawaii_internal::mth::cmyk_t<T>;
template <arithmetic T> using xyz = ::kawaii_internal::mth::xyz_t<T>;
template <arithmetic T> using lab = ::kawaii_internal::mth::lab_t<T>;
using rgb8 = ::kawaii_internal::mth::rgb8_t;
using rgba8 = ::kawaii_internal::mth::rgba8_t;
using ::kawaii_internal::mth::from_hsv;
using ::kawaii_internal::mth::from_hsl;
using ::kawaii_internal::mth::from_hsi;
using ::kawaii_internal::mth::from_cmyk;
using ::kawaii_internal::mth::from_rgb8;
using ::kawaii_internal::mth::from_rgba8;
using ::kawaii_internal::mth::from_rgba32;
using ::kawaii_internal::mth::from_rgb24;
using ::kawaii_internal::mth::to_hsv;
using ::kawaii_internal::mth::to_hsl;
using ::kawaii_internal::mth::to_hsi;
using ::kawaii_internal::mth::to_cmyk;
using ::kawaii_internal::mth::to_rgb8;
using ::kawaii_internal::mth::to_rgba8;
using ::kawaii_internal::mth::to_rgba32;
using ::kawaii_internal::mth::to_rgb24;
using ::kawaii_internal::mth::abs;
using ::kawaii_internal::mth::invert;
using ::kawaii_internal::mth::min;
using ::kawaii_internal::mth::max;
using ::kawaii_internal::mth::clamp;
using ::kawaii_internal::mth::lerp;
using ::kawaii_internal::mth::saturate;
using ::kawaii_internal::mth::approx_equal;
using ::kawaii_internal::mth::any_nan;
using ::kawaii_internal::mth::all_finite;
using ::kawaii_internal::mth::luminance;
using ::kawaii_internal::mth::relative_luminance;
using ::kawaii_internal::mth::grayscale;
using ::kawaii_internal::mth::premultiply;
using ::kawaii_internal::mth::unpremultiply;
using blend_mode = ::kawaii_internal::mth::blend_mode_t;
using ::kawaii_internal::mth::blend_mode_normal;
using ::kawaii_internal::mth::blend_mode_add;
using ::kawaii_internal::mth::blend_mode_multiply;
using ::kawaii_internal::mth::blend_mode_screen;
using ::kawaii_internal::mth::blend_mode_overlay;
using ::kawaii_internal::mth::blend_mode_darken;
using ::kawaii_internal::mth::blend_mode_lighten;
using ::kawaii_internal::mth::blend_mode_difference;
using ::kawaii_internal::mth::blend;
using ::kawaii_internal::mth::composite;
using ::kawaii_internal::mth::contrast_ratio;
using ::kawaii_internal::mth::to_linear;
using ::kawaii_internal::mth::to_linear_approx;
using ::kawaii_internal::mth::to_srgb;
using ::kawaii_internal::mth::to_srgb_approx;
using ::kawaii_internal::mth::brighten;
using ::kawaii_internal::mth::darken;
using ::kawaii_internal::mth::adjust_saturation;
using ::kawaii_internal::mth::adjust_contrast;
using ::kawaii_internal::mth::adjust_exposure;
using ::kawaii_internal::mth::to_xyz;
using ::kawaii_internal::mth::from_xyz;
using ::kawaii_internal::mth::to_lab;
using ::kawaii_internal::mth::from_lab;
using ::kawaii_internal::mth::difference;
using ::kawaii_internal::mth::difference_cie76;
}
