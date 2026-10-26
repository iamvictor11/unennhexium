// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <array>
#include <cstdint>
#include <string_view>
#include <source_location>

namespace kawaii_internal::hash
{
// MARK: prime
inline constexpr auto primes = std::to_array<uint64_t>({
    1ull,
    5ull,
    17ull,
    29ull,
    37ull,
    53ull,
    67ull,
    79ull,
    97ull,
    131ull,
    193ull,
    257ull,
    389ull,
    521ull,
    769ull,
    1031ull,
    1543ull,
    2053ull,
    3079ull,
    6151ull,
    12289ull,
    24593ull,
    49157ull,
    98317ull,
    196613ull,
    393241ull,
    786433ull,
    1572869ull,
    3145739ull,
    6291469ull,
    12582917ull,
    25165843ull,
    50331653ull,
    100663319ull,
    201326611ull,
    402653189ull,
    805306457ull,
    1610612741ull,
    3221225473ull,
    4294967291ull,
    6442450939ull,
    12884901893ull,
    25769803751ull,
    51539607551ull,
    103079215111ull,
    206158430209ull,
    412316860441ull,
    824633720831ull,
    1649267441651ull,
    3298534883309ull,
    6597069766657ull,
});
template <std::size_t N>
inline constexpr uint64_t mod_impl(uint64_t h) { return h % primes[N]; }
template <std::size_t... Is>
inline constexpr auto make_mod(std::index_sequence<Is...>) { return std::to_array<uint64_t (*)(uint64_t)>({ &mod_impl<Is>... }); }
inline constexpr auto mod = make_mod(std::make_index_sequence<std::size(primes)>{});
// MARK: fnv1a
inline constexpr uint64_t fnv1a(std::string_view s)
{
    uint64_t h = 1469598103934665603ull;
    for (unsigned char c : s)
    {
        h ^= c;
        h *= 1099511628211ull;
    }
    return h;
}
// MARK: types
template<typename T>
consteval std::uint64_t type_impl(std::source_location loc = std::source_location::current()) { return fnv1a(loc.function_name()); }
template <typename T>
inline constexpr uint64_t type = type_impl<T>();
}
namespace kawaii::hash
{
using ::kawaii_internal::hash::primes;
using ::kawaii_internal::hash::mod;
using ::kawaii_internal::hash::fnv1a;
using ::kawaii_internal::hash::type;
}
