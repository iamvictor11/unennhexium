// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_ETC_KAWAII_ETC_BFLAG_HXX
#define KAWAII_ETC_KAWAII_ETC_BFLAG_HXX
#include <cstdint>
#include <concepts>
#include <bitset>

namespace kawaii_internal::bflag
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
}
namespace kawaii::bflag
{
using ::kawaii_internal::bflag::count;
using ::kawaii_internal::bflag::intersection;
using ::kawaii_internal::bflag::unionization;
using ::kawaii_internal::bflag::difference;
using ::kawaii_internal::bflag::complement;
using ::kawaii_internal::bflag::contains;
}

#endif
