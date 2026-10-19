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
        using F = math_detail::calc_t<T>;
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
inline constexpr double clamp01(double x) noexcept
{
    return std::clamp(x, 0.0, 1.0);
}

inline constexpr double absd(double x) noexcept
{
    if (std::is_constant_evaluated())
        return x < 0.0 ? -x : x;
    return std::abs(x);
}

inline constexpr double normalize_hue(double h) noexcept
{
    if (std::is_constant_evaluated())
    {
        h -= 360.0 * static_cast<long long>(h / 360.0);
        if (h < 0.0) h += 360.0;
        return h;
    }
    h = std::fmod(h, 360.0);
    if (h < 0.0) h += 360.0;
    return h;
}

inline constexpr double hue_from_rgb(double r, double g, double b, double maxv, double delta) noexcept
{
    if (delta == 0.0) return 0.0;

    double h = 0.0;
    if (maxv == r)
    {
        h = 60.0 * ((g - b) / delta);
        if (h < 0.0) h += 360.0;
    }
    else if (maxv == g)
    {
        h = 60.0 * ((b - r) / delta) + 120.0;
    }
    else
    {
        h = 60.0 * ((r - g) / delta) + 240.0;
    }
    return normalize_hue(h);
}

inline constexpr double cos_deg(double d) noexcept
{
    constexpr double kPiOver180 = 0.017453292519943295769236907684886;
    if (std::is_constant_evaluated())
    {
        const double x = d * kPiOver180;
        const double x2 = x * x;
        return 1.0 + x2 * (
            -0.5 + x2 * (
                1.0 / 24.0 + x2 * (
                    -1.0 / 720.0 + x2 * (
                        1.0 / 40320.0 + x2 * (
                            -1.0 / 3628800.0 + x2 * (
                                1.0 / 479001600.0 + x2 * (
                                    -1.0 / 87178291200.0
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
        return std::cos(d * kPiOver180);
    }
}

inline constexpr color_t<double> hsv_to_rgb(double h, double s, double v) noexcept
{
    h = normalize_hue(h);
    s = clamp01(s);
    v = clamp01(v);

    const double c = v * s;
    const double hp = h / 60.0;
    const int sector = static_cast<int>(hp);
    const double f = hp - static_cast<double>(sector);
    const double x = c * ((sector % 2 == 0) ? f : 1.0 - f);
    const double m = v - c;

    double r = 0.0, g = 0.0, b = 0.0;
    switch (sector)
    {
    case 0: r = c; g = x; b = 0.0; break;
    case 1: r = x; g = c; b = 0.0; break;
    case 2: r = 0.0; g = c; b = x; break;
    case 3: r = 0.0; g = x; b = c; break;
    case 4: r = x; g = 0.0; b = c; break;
    default: r = c; g = 0.0; b = x; break;
    }

    return color_t<double>{r + m, g + m, b + m};
}

inline constexpr color_t<double> hsl_to_rgb(double h, double s, double l) noexcept
{
    h = normalize_hue(h);
    s = clamp01(s);
    l = clamp01(l);

    const double c = (1.0 - absd(2.0 * l - 1.0)) * s;
    const double hp = h / 60.0;
    const int sector = static_cast<int>(hp);
    const double f = hp - static_cast<double>(sector);
    const double x = c * ((sector % 2 == 0) ? f : 1.0 - f);
    const double m = l - c * 0.5;

    double r = 0.0, g = 0.0, b = 0.0;
    switch (sector)
    {
    case 0: r = c; g = x; b = 0.0; break;
    case 1: r = x; g = c; b = 0.0; break;
    case 2: r = 0.0; g = c; b = x; break;
    case 3: r = 0.0; g = x; b = c; break;
    case 4: r = x; g = 0.0; b = c; break;
    default: r = c; g = 0.0; b = x; break;
    }

    return color_t<double>{r + m, g + m, b + m};
}

inline constexpr color_t<double> hsi_to_rgb(double h, double s, double i) noexcept
{
    h = normalize_hue(h);
    s = clamp01(s);
    i = clamp01(i);

    double r = 0.0, g = 0.0, b = 0.0;

    if (h < 120.0)
    {
        b = i * (1.0 - s);
        r = i * (1.0 + s * cos_deg(h) / cos_deg(60.0 - h));
        g = 3.0 * i - (r + b);
    }
    else if (h < 240.0)
    {
        const double hh = h - 120.0;
        r = i * (1.0 - s);
        g = i * (1.0 + s * cos_deg(hh) / cos_deg(60.0 - hh));
        b = 3.0 * i - (r + g);
    }
    else
    {
        const double hh = h - 240.0;
        g = i * (1.0 - s);
        b = i * (1.0 + s * cos_deg(hh) / cos_deg(60.0 - hh));
        r = 3.0 * i - (g + b);
    }

    return color_t<double>{
        clamp01(r),
        clamp01(g),
        clamp01(b)
    };
}

inline constexpr color_t<double> cmyk_to_rgb(double c, double m, double y, double k) noexcept
{
    c = clamp01(c);
    m = clamp01(m);
    y = clamp01(y);
    k = clamp01(k);

    return color_t<double>{
        (1.0 - c) * (1.0 - k),
        (1.0 - m) * (1.0 - k),
        (1.0 - y) * (1.0 - k)
    };
}

inline constexpr color_t<double> rgb8_to_rgb(uint8_t r, uint8_t g, uint8_t b) noexcept
{
    return color_t<double>{
        static_cast<double>(r) / 255.0,
        static_cast<double>(g) / 255.0,
        static_cast<double>(b) / 255.0
    };
}

inline constexpr hsv_t<double> rgb_to_hsv(color_t<double> color) noexcept
{
    const double r = clamp01(color.r());
    const double g = clamp01(color.g());
    const double b = clamp01(color.b());

    const double maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const double minv = r < g ? (r < b ? r : b) : (g < b ? g : b);
    const double delta = maxv - minv;

    const double h = hue_from_rgb(r, g, b, maxv, delta);
    const double s = maxv == 0.0 ? 0.0 : delta / maxv;
    const double v = maxv;

    return hsv_t<double>{h, s, v};
}

inline constexpr hsl_t<double> rgb_to_hsl(color_t<double> color) noexcept
{
    const double r = clamp01(color.r());
    const double g = clamp01(color.g());
    const double b = clamp01(color.b());

    const double maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const double minv = r < g ? (r < b ? r : b) : (g < b ? g : b);
    const double delta = maxv - minv;

    const double h = hue_from_rgb(r, g, b, maxv, delta);
    const double l = (maxv + minv) * 0.5;
    const double denom = 1.0 - absd(2.0 * l - 1.0);
    const double s = delta == 0.0 ? 0.0 : delta / denom;

    return hsl_t<double>{h, s, l};
}

inline constexpr hsi_t<double> rgb_to_hsi(color_t<double> color) noexcept
{
    const double r = clamp01(color.r());
    const double g = clamp01(color.g());
    const double b = clamp01(color.b());

    const double maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const double minv = r < g ? (r < b ? r : b) : (g < b ? g : b);
    const double delta = maxv - minv;

    const double h = hue_from_rgb(r, g, b, maxv, delta);
    const double i = (r + g + b) / 3.0;
    const double s = i == 0.0 ? 0.0 : 1.0 - minv / i;

    return hsi_t<double>{h, s, i};
}

inline constexpr cmyk_t<double> rgb_to_cmyk(color_t<double> color) noexcept
{
    const double r = clamp01(color.r());
    const double g = clamp01(color.g());
    const double b = clamp01(color.b());

    const double maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const double k = 1.0 - maxv;

    if (k >= 1.0)
        return cmyk_t<double>{0.0, 0.0, 0.0, 1.0};

    const double inv = 1.0 - k;
    return cmyk_t<double>{
        (1.0 - r - k) / inv,
        (1.0 - g - k) / inv,
        (1.0 - b - k) / inv,
        k
    };
}

inline constexpr uint8_t unorm8(double x) noexcept
{
    return static_cast<uint8_t>(clamp01(x) * 255.0 + 0.5);
}

inline constexpr double unorm8_inv(uint8_t x) noexcept
{
    return static_cast<double>(x) / 255.0;
}

inline constexpr rgb8_t rgb_to_rgb8(color_t<double> color) noexcept
{
    return rgb8_t{unorm8(color.r()), unorm8(color.g()), unorm8(color.b())};
}

inline constexpr rgba8_t rgb_to_rgba8(color_t<double> color, double a) noexcept
{
    return rgba8_t{unorm8(color.r()), unorm8(color.g()), unorm8(color.b()), unorm8(a)};
}

inline constexpr double luminance_rgb(double r, double g, double b) noexcept
{
    return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

inline constexpr double linear_from_srgb(double x) noexcept
{
    if (x <= 0.04045) return x / 12.92;
    return std::pow((x + 0.055) / 1.055, 2.4);
}

inline constexpr double srgb_from_linear(double x) noexcept
{
    if (x <= 0.0031308) return x * 12.92;
    return 1.055 * std::pow(x, 1.0 / 2.4) - 0.055;
}

inline constexpr double linear_from_srgb_approx(double x) noexcept
{
    return std::pow(x, 2.2);
}

inline constexpr double srgb_from_linear_approx(double x) noexcept
{
    return std::pow(x, 1.0 / 2.2);
}

inline constexpr double cube_root(double x) noexcept
{
    return std::cbrt(x);
}

inline constexpr double lab_forward(double t) noexcept
{
    if (t > 0.008856451679035631) return cube_root(t);
    return (903.2962962962963 * t + 16.0) / 116.0;
}

inline constexpr double lab_inverse(double t) noexcept
{
    const double t3 = t * t * t;
    if (t3 > 0.008856451679035631) return t3;
    return (116.0 * t - 16.0) / 903.2962962962963;
}

inline constexpr xyz_t<double> linear_rgb_to_xyz(double r, double g, double b) noexcept
{
    return xyz_t<double>{
        0.4124564 * r + 0.3575761 * g + 0.1804375 * b,
        0.2126729 * r + 0.7151522 * g + 0.0721750 * b,
        0.0193339 * r + 0.1191920 * g + 0.9503041 * b
    };
}

inline constexpr color_t<double> linear_rgb_from_xyz(const xyz_t<double>& v) noexcept
{
    return color_t<double>{
         3.2404542 * v.x - 1.5371385 * v.y - 0.4985314 * v.z,
        -0.9692660 * v.x + 1.8760108 * v.y + 0.0415560 * v.z,
         0.0556434 * v.x - 0.2040259 * v.y + 1.0572252 * v.z
    };
}

inline constexpr lab_t<double> xyz_to_lab(const xyz_t<double>& v) noexcept
{
    constexpr double white_x = 0.95047;
    constexpr double white_y = 1.0;
    constexpr double white_z = 1.08883;

    const double fx = lab_forward(v.x / white_x);
    const double fy = lab_forward(v.y / white_y);
    const double fz = lab_forward(v.z / white_z);

    return lab_t<double>{
        116.0 * fy - 16.0,
        500.0 * (fx - fy),
        200.0 * (fy - fz)
    };
}

inline constexpr xyz_t<double> lab_to_xyz(const lab_t<double>& v) noexcept
{
    constexpr double white_x = 0.95047;
    constexpr double white_y = 1.0;
    constexpr double white_z = 1.08883;

    const double fy = (v.l + 16.0) / 116.0;
    const double fx = fy + v.a / 500.0;
    const double fz = fy - v.b / 200.0;

    return xyz_t<double>{
        lab_inverse(fx) * white_x,
        lab_inverse(fy) * white_y,
        lab_inverse(fz) * white_z
    };
}

template <arithmetic T, typename Fn>
constexpr auto map1(const colour_t<T>& c, Fn f) noexcept
{
    using E = math_detail::calc_t<T>;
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
    using E = math_detail::calc_t<T>;
    return color_t<T>{
        math_detail::make_num<T>(f(static_cast<E>(c[0]))),
        math_detail::make_num<T>(f(static_cast<E>(c[1]))),
        math_detail::make_num<T>(f(static_cast<E>(c[2])))
    };
}

template <arithmetic T, typename Fn>
constexpr auto map_rgb(const colour_t<T>& c, Fn f) noexcept
{
    using E = math_detail::calc_t<T>;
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
    using R = math_detail::common_t<T, U>;
    using E = math_detail::calc_t<R>;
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
    using R = math_detail::common_t<T, U>;
    using E = math_detail::calc_t<R>;
    return color_t<R>{
        math_detail::make_num<R>(f(static_cast<E>(a[0]), static_cast<E>(b[0]))),
        math_detail::make_num<R>(f(static_cast<E>(a[1]), static_cast<E>(b[1]))),
        math_detail::make_num<R>(f(static_cast<E>(a[2]), static_cast<E>(b[2])))
    };
}

template <arithmetic T, arithmetic S, typename Fn>
constexpr auto map2s(const colour_t<T>& a, S s, Fn f) noexcept
{
    using R = math_detail::common_t<T, S>;
    using E = math_detail::calc_t<R>;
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
    using R = math_detail::common_t<T, S>;
    using E = math_detail::calc_t<R>;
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
    using R = math_detail::common_t<T, U, V>;
    using E = math_detail::calc_t<R>;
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
    using R = math_detail::common_t<T, U, V>;
    using E = math_detail::calc_t<R>;
    const E s = static_cast<E>(t);
    return color_t<R>{
        math_detail::make_num<R>(f(static_cast<E>(a[0]), static_cast<E>(b[0]), s)),
        math_detail::make_num<R>(f(static_cast<E>(a[1]), static_cast<E>(b[1]), s)),
        math_detail::make_num<R>(f(static_cast<E>(a[2]), static_cast<E>(b[2]), s))
    };
}
}

// MARK: from
template <arithmetic T>
constexpr auto from_hsv(T h, T s, T v) noexcept
{
    const color_t<double> c = colour_detail::hsv_to_rgb(static_cast<double>(h), static_cast<double>(s), static_cast<double>(v));
    return color_t<T>{
        math_detail::make_num<T>(c.r()),
        math_detail::make_num<T>(c.g()),
        math_detail::make_num<T>(c.b())
    };
}
template <arithmetic T>
constexpr auto from_hsl(T h, T s, T l) noexcept
{
    const color_t<double> c = colour_detail::hsl_to_rgb(static_cast<double>(h), static_cast<double>(s), static_cast<double>(l));
    return color_t<T>{
        math_detail::make_num<T>(c.r()),
        math_detail::make_num<T>(c.g()),
        math_detail::make_num<T>(c.b())
    };
}
template <arithmetic T>
constexpr auto from_hsi(T h, T s, T i) noexcept
{
    const color_t<double> c = colour_detail::hsi_to_rgb(static_cast<double>(h), static_cast<double>(s), static_cast<double>(i));
    return color_t<T>{
        math_detail::make_num<T>(c.r()),
        math_detail::make_num<T>(c.g()),
        math_detail::make_num<T>(c.b())
    };
}
template <arithmetic T>
constexpr auto from_cmyk(T c, T m, T y, T k) noexcept
{
    const color_t<double> v = colour_detail::cmyk_to_rgb(static_cast<double>(c), static_cast<double>(m), static_cast<double>(y), static_cast<double>(k));
    return color_t<T>{
        math_detail::make_num<T>(v.r()),
        math_detail::make_num<T>(v.g()),
        math_detail::make_num<T>(v.b())
    };
}
template <arithmetic T>
constexpr auto from_rgb8(uint8_t r, uint8_t g, uint8_t b) noexcept
{
    const color_t<double> v = colour_detail::rgb8_to_rgb(r, g, b);
    return color_t<T>{
        math_detail::make_num<T>(v.r()),
        math_detail::make_num<T>(v.g()),
        math_detail::make_num<T>(v.b())
    };
}
template <arithmetic T>
constexpr auto from_rgba8(const rgba8_t& v) noexcept
{
    return colour_t<T>{
        math_detail::make_num<T>(colour_detail::unorm8_inv(v.r)),
        math_detail::make_num<T>(colour_detail::unorm8_inv(v.g)),
        math_detail::make_num<T>(colour_detail::unorm8_inv(v.b)),
        math_detail::make_num<T>(colour_detail::unorm8_inv(v.a))
    };
}

// MARK: to
template <arithmetic T>
constexpr auto to_hsv(const color_t<T>& c) noexcept
{
    const hsv_t<double> v = colour_detail::rgb_to_hsv(color_t<double>{ static_cast<double>(c.r()), static_cast<double>(c.g()), static_cast<double>(c.b()) });
    return hsv_t<T>{
        math_detail::make_num<T>(v.h),
        math_detail::make_num<T>(v.s),
        math_detail::make_num<T>(v.v)
    };
}
template <arithmetic T>
constexpr auto to_hsl(const color_t<T>& c) noexcept
{
    const hsl_t<double> v = colour_detail::rgb_to_hsl(color_t<double>{ static_cast<double>(c.r()), static_cast<double>(c.g()), static_cast<double>(c.b()) });
    return hsl_t<T>{
        math_detail::make_num<T>(v.h),
        math_detail::make_num<T>(v.s),
        math_detail::make_num<T>(v.l)
    };
}
template <arithmetic T>
constexpr auto to_hsi(const color_t<T>& c) noexcept
{
    const hsi_t<double> v = colour_detail::rgb_to_hsi(color_t<double>{ static_cast<double>(c.r()), static_cast<double>(c.g()), static_cast<double>(c.b()) });
    return hsi_t<T>{
        math_detail::make_num<T>(v.h),
        math_detail::make_num<T>(v.s),
        math_detail::make_num<T>(v.i)
    };
}
template <arithmetic T>
constexpr auto to_cmyk(const color_t<T>& c) noexcept
{
    const cmyk_t<double> v = colour_detail::rgb_to_cmyk(color_t<double>{ static_cast<double>(c.r()), static_cast<double>(c.g()), static_cast<double>(c.b()) });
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
    return colour_detail::rgb_to_rgb8(color_t<double>{ static_cast<double>(c.r()), static_cast<double>(c.g()), static_cast<double>(c.b()) });
}
template <arithmetic T>
constexpr auto to_rgba8(const colour_t<T>& c) noexcept
{
    return colour_detail::rgb_to_rgba8(
        color_t<double>{ static_cast<double>(c.r()), static_cast<double>(c.g()), static_cast<double>(c.b()) },
        static_cast<double>(c.a())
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
template <arithmetic T>
constexpr auto invert(const colour_t<T>& c, T amount) noexcept
{
    using F = math_detail::calc_t<T>;
    const F a = static_cast<F>(amount);
    return colour_detail::map_rgb(c, [a](auto x) { return x + (decltype(x){1} - decltype(x){2} * x) * a; });
}
template <arithmetic T>
constexpr auto invert(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x) { return decltype(x){1} - x; });
}
template <arithmetic T>
constexpr auto invert(const color_t<T>& c, T amount) noexcept
{
    using F = math_detail::calc_t<T>;
    const F a = static_cast<F>(amount);
    return colour_detail::map1(c, [a](auto x) { return x + (decltype(x){1} - decltype(x){2} * x) * a; });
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
    return math_detail::make_num<T>(colour_detail::luminance_rgb(
        static_cast<double>(c.r()), static_cast<double>(c.g()), static_cast<double>(c.b())
    ));
}
template <arithmetic T>
constexpr T relative_luminance(const color_t<T>& c) noexcept
{
    return math_detail::make_num<T>(colour_detail::luminance_rgb(
        colour_detail::linear_from_srgb(static_cast<double>(c.r())),
        colour_detail::linear_from_srgb(static_cast<double>(c.g())),
        colour_detail::linear_from_srgb(static_cast<double>(c.b()))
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
    using F = math_detail::calc_t<T>;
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
    using F = math_detail::calc_t<T>;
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
template <arithmetic T>
constexpr auto blend(const colour_t<T>& src, const colour_t<T>& dst, blend_mode_t mode) noexcept
{
    using F = math_detail::calc_t<T>;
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
    return colour_t<T>{
        math_detail::make_num<T>(mix(static_cast<F>(src.r()), static_cast<F>(dst.r()))),
        math_detail::make_num<T>(mix(static_cast<F>(src.g()), static_cast<F>(dst.g()))),
        math_detail::make_num<T>(mix(static_cast<F>(src.b()), static_cast<F>(dst.b()))),
        math_detail::make_num<T>(sa + da * (F{1} - sa))
    };
}

// MARK: composite
template <arithmetic T>
constexpr auto composite(const colour_t<T>& src, const colour_t<T>& dst, blend_mode_t mode) noexcept
{
    using F = math_detail::calc_t<T>;
    const colour_t<T> mixed = blend(src, dst, mode);
    const F sa = static_cast<F>(src.a());
    const F da = static_cast<F>(dst.a());
    const F ao = sa + da * (F{1} - sa);
    const F inv = ao == F{0} ? F{0} : F{1} / ao;
    const F ksrc = sa * (F{1} - da);
    const F kmix = sa * da;
    const F kdst = da * (F{1} - sa);
    return colour_t<T>{
        math_detail::make_num<T>((ksrc * static_cast<F>(src.r()) + kmix * static_cast<F>(mixed.r()) + kdst * static_cast<F>(dst.r())) * inv),
        math_detail::make_num<T>((ksrc * static_cast<F>(src.g()) + kmix * static_cast<F>(mixed.g()) + kdst * static_cast<F>(dst.g())) * inv),
        math_detail::make_num<T>((ksrc * static_cast<F>(src.b()) + kmix * static_cast<F>(mixed.b()) + kdst * static_cast<F>(dst.b())) * inv),
        math_detail::make_num<T>(ao)
    };
}
template <arithmetic T>
constexpr auto composite(const colour_t<T>& src, const colour_t<T>& dst) noexcept
{
    return composite(src, dst, blend_mode_normal);
}

// MARK: contrast_ratio
template <arithmetic T>
constexpr T contrast_ratio(const color_t<T>& a, const color_t<T>& b) noexcept
{
    using F = math_detail::calc_t<T>;
    F light = static_cast<F>(relative_luminance(a));
    F dark = static_cast<F>(relative_luminance(b));
    if (light < dark)
    {
        const F t = light;
        light = dark;
        dark = t;
    }
    const F offset = static_cast<F>(0.05);
    return math_detail::make_num<T>((light + offset) / (dark + offset));
}

// MARK: gamma
template <arithmetic T>
constexpr auto to_linear(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x)
    {
        return colour_detail::linear_from_srgb(static_cast<double>(x));
    });
}
template <arithmetic T>
constexpr auto to_linear(const colour_t<T>& c) noexcept
{
    return colour_detail::map_rgb(c, [](auto x)
    {
        return colour_detail::linear_from_srgb(static_cast<double>(x));
    });
}
template <arithmetic T>
constexpr auto to_srgb(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x)
    {
        return colour_detail::srgb_from_linear(static_cast<double>(x));
    });
}
template <arithmetic T>
constexpr auto to_srgb(const colour_t<T>& c) noexcept
{
    return colour_detail::map_rgb(c, [](auto x)
    {
        return colour_detail::srgb_from_linear(static_cast<double>(x));
    });
}
template <arithmetic T>
constexpr auto to_linear_approx(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x)
    {
        return colour_detail::linear_from_srgb_approx(static_cast<double>(x));
    });
}
template <arithmetic T>
constexpr auto to_linear_approx(const colour_t<T>& c) noexcept
{
    return colour_detail::map_rgb(c, [](auto x)
    {
        return colour_detail::linear_from_srgb_approx(static_cast<double>(x));
    });
}
template <arithmetic T>
constexpr auto to_srgb_approx(const color_t<T>& c) noexcept
{
    return colour_detail::map1(c, [](auto x)
    {
        return colour_detail::srgb_from_linear_approx(static_cast<double>(x));
    });
}
template <arithmetic T>
constexpr auto to_srgb_approx(const colour_t<T>& c) noexcept
{
    return colour_detail::map_rgb(c, [](auto x)
    {
        return colour_detail::srgb_from_linear_approx(static_cast<double>(x));
    });
}

// MARK: adjust
template <arithmetic T>
constexpr auto brighten(const color_t<T>& c, T amount) noexcept
{
    using F = math_detail::calc_t<T>;
    const F a = static_cast<F>(amount);
    return colour_detail::map1(c, [a](auto x) { return x + a; });
}
template <arithmetic T>
constexpr auto brighten(const colour_t<T>& c, T amount) noexcept
{
    using F = math_detail::calc_t<T>;
    const F a = static_cast<F>(amount);
    return colour_detail::map_rgb(c, [a](auto x) { return x + a; });
}
template <arithmetic T>
constexpr auto darken(const color_t<T>& c, T amount) noexcept
{
    using F = math_detail::calc_t<T>;
    const F a = static_cast<F>(amount);
    return colour_detail::map1(c, [a](auto x) { return x - a; });
}
template <arithmetic T>
constexpr auto darken(const colour_t<T>& c, T amount) noexcept
{
    using F = math_detail::calc_t<T>;
    const F a = static_cast<F>(amount);
    return colour_detail::map_rgb(c, [a](auto x) { return x - a; });
}
template <arithmetic T>
constexpr auto adjust_saturation(const color_t<T>& c, T factor) noexcept
{
    using F = math_detail::calc_t<T>;
    const F l = static_cast<F>(luminance(c));
    const F f = static_cast<F>(factor);
    return colour_detail::map1(c, [l, f](auto x) { return l + (x - l) * f; });
}
template <arithmetic T>
constexpr auto adjust_saturation(const colour_t<T>& c, T factor) noexcept
{
    using F = math_detail::calc_t<T>;
    const F l = static_cast<F>(luminance(color_t<T>{c.r(), c.g(), c.b()}));
    const F f = static_cast<F>(factor);
    return colour_detail::map_rgb(c, [l, f](auto x) { return l + (x - l) * f; });
}
template <arithmetic T>
constexpr auto adjust_contrast(const color_t<T>& c, T amount) noexcept
{
    using F = math_detail::calc_t<T>;
    const F a = static_cast<F>(amount);
    const F half = static_cast<F>(0.5);
    return colour_detail::map1(c, [a, half](auto x) { return (x - half) * a + half; });
}
template <arithmetic T>
constexpr auto adjust_contrast(const colour_t<T>& c, T amount) noexcept
{
    using F = math_detail::calc_t<T>;
    const F a = static_cast<F>(amount);
    const F half = static_cast<F>(0.5);
    return colour_detail::map_rgb(c, [a, half](auto x) { return (x - half) * a + half; });
}
template <arithmetic T>
constexpr auto adjust_exposure(const color_t<T>& c, T stops) noexcept
{
    using F = math_detail::calc_t<T>;
    const F g = ::kawaii_internal::mth::exp2(static_cast<F>(stops));
    return colour_detail::map1(c, [g](auto x) { return x * g; });
}
template <arithmetic T>
constexpr auto adjust_exposure(const colour_t<T>& c, T stops) noexcept
{
    using F = math_detail::calc_t<T>;
    const F g = ::kawaii_internal::mth::exp2(static_cast<F>(stops));
    return colour_detail::map_rgb(c, [g](auto x) { return x * g; });
}

// MARK: xyz / lab
template <arithmetic T>
constexpr auto to_xyz(const color_t<T>& c) noexcept
{
    const xyz_t<double> v = colour_detail::linear_rgb_to_xyz(
        colour_detail::linear_from_srgb(static_cast<double>(c.r())),
        colour_detail::linear_from_srgb(static_cast<double>(c.g())),
        colour_detail::linear_from_srgb(static_cast<double>(c.b())));
    return xyz_t<T>{
        math_detail::make_num<T>(v.x),
        math_detail::make_num<T>(v.y),
        math_detail::make_num<T>(v.z)
    };
}
template <arithmetic T>
constexpr auto from_xyz(const xyz_t<T>& v) noexcept
{
    const color_t<double> lin = colour_detail::linear_rgb_from_xyz(xyz_t<double>{
        static_cast<double>(v.x), static_cast<double>(v.y), static_cast<double>(v.z) });
    return color_t<T>{
        math_detail::make_num<T>(colour_detail::srgb_from_linear(lin.r())),
        math_detail::make_num<T>(colour_detail::srgb_from_linear(lin.g())),
        math_detail::make_num<T>(colour_detail::srgb_from_linear(lin.b()))
    };
}
template <arithmetic T>
constexpr auto to_lab(const color_t<T>& c) noexcept
{
    const xyz_t<T> v = to_xyz(c);
    const lab_t<double> lab = colour_detail::xyz_to_lab(xyz_t<double>{
        static_cast<double>(v.x), static_cast<double>(v.y), static_cast<double>(v.z) });
    return lab_t<T>{
        math_detail::make_num<T>(lab.l),
        math_detail::make_num<T>(lab.a),
        math_detail::make_num<T>(lab.b)
    };
}
template <arithmetic T>
constexpr auto from_lab(const lab_t<T>& v) noexcept
{
    const xyz_t<double> xyz = colour_detail::lab_to_xyz(lab_t<double>{
        static_cast<double>(v.l), static_cast<double>(v.a), static_cast<double>(v.b) });
    return from_xyz<T>(xyz_t<T>{
        math_detail::make_num<T>(xyz.x),
        math_detail::make_num<T>(xyz.y),
        math_detail::make_num<T>(xyz.z)
    });
}

// MARK: difference
template <arithmetic T>
constexpr T difference(const color_t<T>& a, const color_t<T>& b) noexcept
{
    using F = math_detail::calc_t<T>;
    const F dr = static_cast<F>(a.r()) - static_cast<F>(b.r());
    const F dg = static_cast<F>(a.g()) - static_cast<F>(b.g());
    const F db = static_cast<F>(a.b()) - static_cast<F>(b.b());
    return math_detail::make_num<T>(::kawaii_internal::mth::sqrt(dr * dr + dg * dg + db * db));
}
template <arithmetic T>
constexpr T difference_cie76(const color_t<T>& a, const color_t<T>& b) noexcept
{
    using F = math_detail::calc_t<T>;
    const lab_t<T> la = to_lab(a);
    const lab_t<T> lb = to_lab(b);
    const F dl = static_cast<F>(la.l) - static_cast<F>(lb.l);
    const F da = static_cast<F>(la.a) - static_cast<F>(lb.a);
    const F db = static_cast<F>(la.b) - static_cast<F>(lb.b);
    return math_detail::make_num<T>(::kawaii_internal::mth::sqrt(dl * dl + da * da + db * db));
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
