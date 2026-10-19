// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/fun/kawaii_fun_type_level.hxx"

namespace kawaii_internal::mpl
{
// MARK: index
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

// MARK: dedup
template<typename... T>
struct dedup_variant_traits final
{
    using list = typename fun::type::list<T...>::dedup;
    using type = typename list::variant_type;
};
}

namespace kawaii::mpl
{
template <typename Variant, typename T>
inline constexpr size_t variant_index_v = ::kawaii_internal::mpl::variant_index<T, Variant>::value;

template<typename... T>
using dedup_variant = typename ::kawaii_internal::mpl::dedup_variant_traits<T...>::type;
}
