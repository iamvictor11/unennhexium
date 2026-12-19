// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_BFLAG_HXX
#define UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_BFLAG_HXX
#include "../unennhexium_etc_bitenum.hxx"
#include <cstdint>
#include <concepts>
#include <bitset>

namespace unennhexium_internal_bflag
{
template <std::unsigned_integral UnsignedInteger>
inline constexpr size_t count(UnsignedInteger flags) noexcept
{
    size_t count = 0;
    while (flags != 0)
    {
        flags = static_cast<UnsignedInteger>(flags & (flags - 1));
        ++count;
    }
    return count;
}
template <size_t N> inline constexpr std::bitset<N> intersection(const std::bitset<N>& a, const std::bitset<N>& b) noexcept { return a & b; }
template <size_t N> inline constexpr std::bitset<N> unionization(const std::bitset<N>& a, const std::bitset<N>& b) noexcept { return a | b; }
template <size_t N> inline constexpr std::bitset<N> difference(const std::bitset<N>& a, const std::bitset<N>& b) noexcept { return a & ~b; }
template <size_t N> inline constexpr std::bitset<N> complement(const std::bitset<N>& v) noexcept { return ~v; }
template <size_t N> inline constexpr bool contains(const std::bitset<N>& super, const std::bitset<N>& sub) noexcept { return (super & sub) == sub; }
template <auto MAX_ENUM> inline constexpr size_t count(const ::unennhexium::bitenum<MAX_ENUM>& flags) noexcept { return flags.count(); }
template <auto MAX_ENUM> inline constexpr ::unennhexium::bitenum<MAX_ENUM> intersection(const ::unennhexium::bitenum<MAX_ENUM>& a, const ::unennhexium::bitenum<MAX_ENUM>& b) noexcept { return a & b; }
template <auto MAX_ENUM> inline constexpr ::unennhexium::bitenum<MAX_ENUM> unionization(const ::unennhexium::bitenum<MAX_ENUM>& a, const ::unennhexium::bitenum<MAX_ENUM>& b) noexcept { return a | b; }
template <auto MAX_ENUM> inline constexpr ::unennhexium::bitenum<MAX_ENUM> difference(const ::unennhexium::bitenum<MAX_ENUM>& a, const ::unennhexium::bitenum<MAX_ENUM>& b) noexcept { return a & ~b; }
template <auto MAX_ENUM> inline constexpr ::unennhexium::bitenum<MAX_ENUM> complement(const ::unennhexium::bitenum<MAX_ENUM>& v) noexcept { return ~v; }
template <auto MAX_ENUM> inline constexpr bool contains(const ::unennhexium::bitenum<MAX_ENUM>& super, const ::unennhexium::bitenum<MAX_ENUM>& sub) noexcept { return (super & sub) == sub; }
}
namespace unennhexium::bflag
{
using ::unennhexium_internal_bflag::count;
using ::unennhexium_internal_bflag::intersection;
using ::unennhexium_internal_bflag::unionization;
using ::unennhexium_internal_bflag::difference;
using ::unennhexium_internal_bflag::complement;
using ::unennhexium_internal_bflag::contains;
}

#endif
