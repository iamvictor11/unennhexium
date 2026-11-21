// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_MPL_KAWAII_MPL_VARIANT_HXX
#define KAWAII_MPL_KAWAII_MPL_VARIANT_HXX
#include <cstdint>
#include <variant>
#include <type_traits>

namespace kawaii_internal::mpl
{
// MARK: variant_index
template <typename T, typename... Ts>
consteval size_t variant_index_impl()
{
    constexpr bool matches[] = { std::is_same_v<T, Ts>..., false };
    for (size_t i = 0; i < sizeof...(Ts); ++i)
        if (matches[i]) return i;
    return static_cast<size_t>(-1);
}
template <typename T, typename Variant>
struct variant_index;
template <typename T, typename... Ts>
struct variant_index<T, std::variant<Ts...> > : std::integral_constant<size_t, variant_index_impl<T, Ts...>()> {};
template <typename Variant, typename T>
inline constexpr size_t variant_index_v = variant_index<T, Variant>::value;
}

namespace kawaii::mpl
{
using ::kawaii_internal::mpl::variant_index;
using ::kawaii_internal::mpl::variant_index_v;
}

#endif
