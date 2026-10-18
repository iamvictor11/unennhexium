// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

namespace kawaii_internal::mpl
{
// MARK: is
template <typename T>
struct is_c_compatible final : std::bool_constant<std::is_default_constructible_v<T> && std::is_trivially_destructible_v<T> > {};
template <typename T>
inline constexpr bool is_c_compatible_v = is_c_compatible<T>::value;

template <typename T>
struct is_initializer_list final : std::false_type {};
template <typename U>
struct is_initializer_list<std::initializer_list<U> > final : std::true_type {};
template <typename T>
inline constexpr bool is_initializer_list_v = is_initializer_list<std::remove_cv_t<T> >::value;

// MARK: has
template <typename... Ts>
struct has_duplicates final : std::false_type {};
template <typename T, typename... Rest>
struct has_duplicates<T, Rest...> final : std::bool_constant<(std::is_same_v<T, Rest> || ...) || has_duplicates<Rest...>::value> {};
template <>
struct has_duplicates<> final : std::false_type {};
template <typename... Ts>
constexpr bool has_duplicates_v = has_duplicates<Ts...>::value;

// MARK: type_list
template <typename... Ts>
struct type_list final
{
public:
    using tuple_type = std::tuple<Ts...>;
    using variant_type = std::variant<Ts...>;
public:
    static constexpr size_t size = sizeof...(Ts);
public:
    template <typename... Us> using append  = type_list<Ts..., Us...>;
    template <typename... Us> using prepend = type_list<Us..., Ts...>;
    template <size_t N> using at = std::tuple_element_t<N, tuple_type>;
};

// MARK: concat
template <typename A, typename B>
struct concat;
template <typename... As, typename... Bs>
struct concat<type_list<As...>, type_list<Bs...> > final
{
    using type = type_list<As..., Bs...>;
};
template <typename A, typename B>
using concat_t = typename concat<A, B>::type;

// MARK: dedup
template <typename T>
struct dedup;
template <typename... Ts>
struct dedup<type_list<Ts...> > final
{
private:
    template <typename Acc, typename... Rest>
    struct impl;
    template <typename... As>
    struct impl<type_list<As...> > { using type = type_list<As...>; };
    template <typename... As, typename T2, typename... Rest>
    struct impl<type_list<As...>, T2, Rest...>
    {
        using next = std::conditional_t<
            (std::is_same_v<T2, As> || ...),
            type_list<As...>,
            type_list<As..., T2>
        >;
        using type = typename impl<next, Rest...>::type;
    };
public:
    using type = typename impl<type_list<>, Ts...>::type;
};
template <typename T>
using dedup_t = typename dedup<T>::type;
}

namespace kawaii::mpl
{
using ::kawaii_internal::mpl::has_duplicates_v;
using ::kawaii_internal::mpl::is_c_compatible_v;
using ::kawaii_internal::mpl::is_initializer_list_v;
using ::kawaii_internal::mpl::type_list;
using ::kawaii_internal::mpl::concat;
using ::kawaii_internal::mpl::concat_t;
using ::kawaii_internal::mpl::dedup;
using ::kawaii_internal::mpl::dedup_t;
}
