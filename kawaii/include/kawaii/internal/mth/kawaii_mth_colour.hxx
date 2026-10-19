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
}
// MARK: mk
inline constexpr color_t<double> mkhsv(double h, double s, double v) noexcept
{
    using namespace colour_detail;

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
inline constexpr color_t<double> mkhsl(double h, double s, double l) noexcept
{
    using namespace colour_detail;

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
inline constexpr color_t<double> mkhsi(double h, double s, double i) noexcept
{
    using namespace colour_detail;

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
inline constexpr color_t<double> mkcmyk(double c, double m, double y, double k) noexcept
{
    using namespace colour_detail;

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
inline constexpr color_t<double> mkrgb8(uint8_t r, uint8_t g, uint8_t b) noexcept
{
    return color_t<double>{
        static_cast<double>(r) / 255.0,
        static_cast<double>(g) / 255.0,
        static_cast<double>(b) / 255.0
    };
}
// MARK: to
struct hsv_t final { double h, s, v; };
struct hsl_t final { double h, s, l; };
struct hsi_t final { double h, s, i; };
struct cmyk_t final { double c, m, y, k; };
struct rgb8_t final { uint8_t r, g, b; };
inline constexpr hsv_t tohsv(color_t<double> color) noexcept
{
    using namespace colour_detail;

    const double r = clamp01(color.r());
    const double g = clamp01(color.g());
    const double b = clamp01(color.b());

    const double maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const double minv = r < g ? (r < b ? r : b) : (g < b ? g : b);
    const double delta = maxv - minv;

    const double h = hue_from_rgb(r, g, b, maxv, delta);
    const double s = maxv == 0.0 ? 0.0 : delta / maxv;
    const double v = maxv;

    return hsv_t{h, s, v};
}

inline constexpr hsl_t tohsl(color_t<double> color) noexcept
{
    using namespace colour_detail;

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

    return hsl_t{h, s, l};
}

inline constexpr hsi_t tohsi(color_t<double> color) noexcept
{
    using namespace colour_detail;

    const double r = clamp01(color.r());
    const double g = clamp01(color.g());
    const double b = clamp01(color.b());

    const double maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const double minv = r < g ? (r < b ? r : b) : (g < b ? g : b);
    const double delta = maxv - minv;

    const double h = hue_from_rgb(r, g, b, maxv, delta);
    const double i = (r + g + b) / 3.0;
    const double s = i == 0.0 ? 0.0 : 1.0 - minv / i;

    return hsi_t{h, s, i};
}

inline constexpr cmyk_t tocmyk(color_t<double> color) noexcept
{
    using namespace colour_detail;

    const double r = clamp01(color.r());
    const double g = clamp01(color.g());
    const double b = clamp01(color.b());

    const double maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    const double k = 1.0 - maxv;

    if (k >= 1.0)
        return cmyk_t{0.0, 0.0, 0.0, 1.0};

    const double inv = 1.0 - k;
    return cmyk_t{
        (1.0 - r - k) / inv,
        (1.0 - g - k) / inv,
        (1.0 - b - k) / inv,
        k
    };
}

inline constexpr rgb8_t torgb8(color_t<double> color) noexcept
{
    using namespace colour_detail;

    const double r = clamp01(color.r());
    const double g = clamp01(color.g());
    const double b = clamp01(color.b());

    return rgb8_t{
        static_cast<uint8_t>(r * 255.0 + 0.5),
        static_cast<uint8_t>(g * 255.0 + 0.5),
        static_cast<uint8_t>(b * 255.0 + 0.5)
    };
}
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
