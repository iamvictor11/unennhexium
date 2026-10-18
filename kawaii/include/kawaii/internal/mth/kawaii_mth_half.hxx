// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/mth/kawaii_mth_math.hxx"
#include <cstdint>
#include <bit>
#include <cmath>
#include <functional>
#include <limits>
#include <type_traits>

namespace kawaii_internal::mth
{
// MARK: detail
namespace half_detail
{
constexpr uint16_t half_round(uint64_t raw, int mantissaBits, int exponentBits, int32_t bias) noexcept
{
    const int totalBits = mantissaBits + exponentBits + 1;
    const uint16_t sign = static_cast<uint16_t>(((raw >> (totalBits - 1)) & 1u) << 15);
    const uint32_t exponentMax = (uint32_t(1) << exponentBits) - 1;
    const uint32_t exponent = static_cast<uint32_t>((raw >> mantissaBits) & exponentMax);
    const uint64_t mantissa = raw & ((uint64_t(1) << mantissaBits) - 1);

    if (exponent == exponentMax)
    {
        if (mantissa == 0)
            return static_cast<uint16_t>(sign | 0x7C00u);
        const uint64_t moved = mantissaBits >= 10
            ? (mantissa >> (mantissaBits - 10)) & 0x3FFu
            : (mantissa << (10 - mantissaBits)) & 0x3FFu;
        return static_cast<uint16_t>(sign | 0x7C00u | moved | 0x0200u);
    }

    const int32_t halfExponent = static_cast<int32_t>(exponent) - bias + 15;
    if (halfExponent >= 0x1F)
        return static_cast<uint16_t>(sign | 0x7C00u);

    if (halfExponent <= 0)
    {
        if (halfExponent < -10)
            return sign;

        const uint64_t hidden = mantissa | (uint64_t(1) << mantissaBits);
        const int shift = mantissaBits - 9 - halfExponent;
        if (shift <= 0 || shift > 63)
            return sign;

        uint64_t result = hidden >> shift;
        const uint64_t remainder = hidden & ((uint64_t(1) << shift) - 1);
        const uint64_t halfway = uint64_t(1) << (shift - 1);
        if (remainder > halfway || (remainder == halfway && (result & 1u) != 0))
            ++result;
        return static_cast<uint16_t>(sign | result);
    }

    const int shift = mantissaBits - 10;
    uint64_t result = mantissa >> shift;
    const uint64_t remainder = mantissa & ((uint64_t(1) << shift) - 1);
    const uint64_t halfway = uint64_t(1) << (shift - 1);

    int32_t resultExponent = halfExponent;
    if (remainder > halfway || (remainder == halfway && (result & 1u) != 0))
    {
        ++result;
        if (result == 0x400u)
        {
            result = 0;
            if (++resultExponent >= 0x1F)
                return static_cast<uint16_t>(sign | 0x7C00u);
        }
    }
    return static_cast<uint16_t>(sign | (static_cast<uint32_t>(resultExponent) << 10) | result);
}
}

inline constexpr uint16_t half_from_float(float value) noexcept
{
    return half_detail::half_round(std::bit_cast<uint32_t>(value), 23, 8, 127);
}
inline constexpr uint16_t half_from_double(double value) noexcept
{
    return half_detail::half_round(std::bit_cast<uint64_t>(value), 52, 11, 1023);
}

inline constexpr float half_to_float(uint16_t bits) noexcept
{
    const uint32_t sign = static_cast<uint32_t>(bits & 0x8000u) << 16;
    const uint32_t exponent = (bits >> 10) & 0x1Fu;
    const uint32_t mantissa = bits & 0x3FFu;
    uint32_t out = 0;

    if (exponent == 0)
    {
        if (mantissa == 0)
        {
            out = sign;
        }
        else
        {
            uint32_t m = mantissa;
            int32_t shift = 0;
            while ((m & 0x400u) == 0) { m <<= 1; ++shift; }
            m &= 0x3FFu;
            const uint32_t e = static_cast<uint32_t>(127 - 14 - shift);
            out = sign | (e << 23) | (m << 13);
        }
    }
    else if (exponent == 0x1Fu)
    {
        out = sign | 0x7F800000u | (mantissa << 13);
        if (mantissa != 0)
            out |= 0x00400000u;
    }
    else
    {
        out = sign | ((exponent - 15u + 127u) << 23) | (mantissa << 13);
    }
    return std::bit_cast<float>(out);
}

// MARK: half_t
struct half_t final
{
public:
    uint16_t bits = 0;
public:
    constexpr half_t() = default;
    explicit constexpr half_t(double value) noexcept : bits { half_from_double(value) } {}
    explicit constexpr half_t(float value) noexcept : bits { half_from_float(value) } {}
    explicit constexpr half_t(int value) noexcept : bits { half_from_float(static_cast<float>(value)) } {}
public:
    static constexpr half_t from_bits(uint16_t raw) noexcept
    {
        half_t v {};
        v.bits = raw;
        return v;
    }
public:
    constexpr uint16_t raw() const noexcept { return bits; }
public:
    constexpr operator float() const noexcept { return half_to_float(bits); }
    constexpr float tofloat() const noexcept { return half_to_float(bits); }
    constexpr double todouble() const noexcept { return static_cast<double>(half_to_float(bits)); }
public:
    constexpr half_t& operator=(double value) noexcept { bits = half_from_double(value); return *this; }
    constexpr half_t& operator=(float value) noexcept { bits = half_from_float(value); return *this; }
    constexpr half_t& operator=(int value) noexcept { bits = half_from_float(static_cast<float>(value)); return *this; }
public:
    constexpr half_t operator-() const noexcept { return from_bits(static_cast<uint16_t>(bits ^ 0x8000u)); }
    constexpr half_t operator+() const noexcept { return *this; }
    constexpr half_t& operator+=(half_t other) noexcept { return *this = half_t { tofloat() + other.tofloat() }; }
    constexpr half_t& operator-=(half_t other) noexcept { return *this = half_t { tofloat() - other.tofloat() }; }
    constexpr half_t& operator*=(half_t other) noexcept { return *this = half_t { tofloat() * other.tofloat() }; }
    constexpr half_t& operator/=(half_t other) noexcept { return *this = half_t { tofloat() / other.tofloat() }; }
    friend constexpr half_t operator+(half_t a, half_t b) noexcept { return half_t { a.tofloat() + b.tofloat() }; }
    friend constexpr half_t operator-(half_t a, half_t b) noexcept { return half_t { a.tofloat() - b.tofloat() }; }
    friend constexpr half_t operator*(half_t a, half_t b) noexcept { return half_t { a.tofloat() * b.tofloat() }; }
    friend constexpr half_t operator/(half_t a, half_t b) noexcept { return half_t { a.tofloat() / b.tofloat() }; }
public:
    friend constexpr bool operator==(half_t a, half_t b) noexcept
    {
        const bool an = (a.bits & 0x7C00u) == 0x7C00u && (a.bits & 0x03FFu) != 0;
        const bool bn = (b.bits & 0x7C00u) == 0x7C00u && (b.bits & 0x03FFu) != 0;
        if (an || bn) return false;
        return a.tofloat() == b.tofloat();
    }
    friend constexpr bool operator!=(half_t a, half_t b) noexcept { return !(a == b); }
    friend constexpr bool operator<(half_t a, half_t b) noexcept { return a.tofloat() < b.tofloat(); }
    friend constexpr bool operator>(half_t a, half_t b) noexcept { return a.tofloat() > b.tofloat(); }
    friend constexpr bool operator<=(half_t a, half_t b) noexcept { return a.tofloat() <= b.tofloat(); }
    friend constexpr bool operator>=(half_t a, half_t b) noexcept { return a.tofloat() >= b.tofloat(); }
};

inline constexpr bool isnan(half_t x) noexcept
{
    return (x.bits & 0x7C00u) == 0x7C00u && (x.bits & 0x03FFu) != 0;
}
inline constexpr bool isinf(half_t x) noexcept { return (x.bits & 0x7FFFu) == 0x7C00u; }
inline constexpr bool isfinite(half_t x) noexcept { return (x.bits & 0x7C00u) != 0x7C00u; }
inline constexpr bool signbit(half_t x) noexcept { return (x.bits & 0x8000u) != 0; }
inline constexpr half_t copysign(half_t mag, half_t sgn) noexcept
{
    return half_t::from_bits(static_cast<uint16_t>((mag.bits & 0x7FFFu) | (sgn.bits & 0x8000u)));
}
inline constexpr half_t fabs(half_t x) noexcept { return half_t::from_bits(static_cast<uint16_t>(x.bits & 0x7FFFu)); }

template <> inline constexpr bool is_half_v<half_t> = true;
}

namespace std
{
template <>
struct hash<kawaii_internal::mth::half_t>
{
    size_t operator()(kawaii_internal::mth::half_t v) const noexcept
    {
        const uint16_t b = (v.bits == 0x8000u) ? 0x0000u : v.bits;
        return hash<uint16_t>{}(b);
    }
};

template <>
class numeric_limits<kawaii_internal::mth::half_t>
{
public:
    static constexpr bool is_specialized = true;
    static constexpr kawaii_internal::mth::half_t min() noexcept { return kawaii_internal::mth::half_t::from_bits(0x0400); }
    static constexpr kawaii_internal::mth::half_t max() noexcept { return kawaii_internal::mth::half_t::from_bits(0x7BFF); }
    static constexpr kawaii_internal::mth::half_t lowest() noexcept { return kawaii_internal::mth::half_t::from_bits(0xFBFF); }
    static constexpr kawaii_internal::mth::half_t epsilon() noexcept { return kawaii_internal::mth::half_t::from_bits(0x1400); }
    static constexpr kawaii_internal::mth::half_t round_error() noexcept { return kawaii_internal::mth::half_t::from_bits(0x3800); }
    static constexpr kawaii_internal::mth::half_t infinity() noexcept { return kawaii_internal::mth::half_t::from_bits(0x7C00); }
    static constexpr kawaii_internal::mth::half_t quiet_NaN() noexcept { return kawaii_internal::mth::half_t::from_bits(0x7E00); }
    static constexpr kawaii_internal::mth::half_t signaling_NaN() noexcept { return kawaii_internal::mth::half_t::from_bits(0x7C01); }
    static constexpr kawaii_internal::mth::half_t denorm_min() noexcept { return kawaii_internal::mth::half_t::from_bits(0x0001); }
public:
    static constexpr int digits = 11;
    static constexpr int digits10 = 3;
    static constexpr int max_digits10 = 5;
    static constexpr bool is_signed = true;
    static constexpr bool is_integer = false;
    static constexpr bool is_exact = false;
    static constexpr int radix = 2;
    static constexpr int min_exponent = -13;
    static constexpr int min_exponent10 = -4;
    static constexpr int max_exponent = 16;
    static constexpr int max_exponent10 = 4;
    static constexpr bool has_infinity = true;
    static constexpr bool has_quiet_NaN = true;
    static constexpr bool has_signaling_NaN = true;
    static constexpr float_denorm_style has_denorm = denorm_present;
    static constexpr bool has_denorm_loss = false;
    static constexpr bool is_iec559 = true;
    static constexpr bool is_bounded = true;
    static constexpr bool is_modulo = false;
    static constexpr bool traps = false;
    static constexpr bool tinyness_before = false;
    static constexpr float_round_style round_style = round_to_nearest;
};
}

namespace kawaii::mth
{
using half = ::kawaii_internal::mth::half_t;
using ::kawaii_internal::mth::half_t;
using ::kawaii_internal::mth::half_from_float;
using ::kawaii_internal::mth::half_from_double;
using ::kawaii_internal::mth::half_to_float;
using ::kawaii_internal::mth::isnan;
using ::kawaii_internal::mth::isinf;
using ::kawaii_internal::mth::isfinite;
using ::kawaii_internal::mth::signbit;
using ::kawaii_internal::mth::copysign;
using ::kawaii_internal::mth::fabs;
}
