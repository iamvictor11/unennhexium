// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstdint>
#include <utility>
#include <type_traits>
#include <tuple>
#include <variant>
#include <initializer_list>

namespace kawaii_internal::mpl
{
// MARK: is
template <typename T> struct is_c_compatible : std::bool_constant<std::is_default_constructible_v<T> && std::is_trivially_destructible_v<T> > {};
template <typename T> inline constexpr bool is_c_compatible_v = is_c_compatible<T>::value;
template <typename T> struct is_initializer_list : std::false_type {};
template <typename U> struct is_initializer_list<std::initializer_list<U> > : std::true_type {};
template <typename T> inline constexpr bool is_initializer_list_v = is_initializer_list<std::remove_cv_t<T> >::value;
// MARK: has
template <typename... Ts> struct has_duplicates : std::false_type {};
template <typename T, typename... Rest> struct has_duplicates<T, Rest...> : std::bool_constant<(std::is_same_v<T, Rest> || ...) || has_duplicates<Rest...>::value> {};
template <> struct has_duplicates<> : std::false_type {};
template <typename... Ts> constexpr bool has_duplicates_v = has_duplicates<Ts...>::value;
// MARK: vector
template <typename... Ts>
struct type_vector final
{
    using tuple_type = std::tuple<Ts...>;
    static constexpr size_t size = sizeof...(Ts);
    template <typename... Us>
    using push_back = type_vector<Ts..., Us...>;
    template <typename... Us>
    using push_front = type_vector<Us..., Ts...>;
    template <size_t N>
    using at = std::tuple_element_t<N, tuple_type>;
};
// MARK: set
template <typename Ts>
struct contains_type {};
template <typename... Ts>
struct type_set final : contains_type<Ts>...
{
    using tuple_type = std::tuple<Ts...>;
    using variant_type = std::variant<Ts...>;
    template <typename Neo>
    struct push_back final
    {
        static type_set<Ts...> try_do(contains_type<Neo>*);
        static type_set<Ts..., Neo> try_do(...);
        using set_type = decltype(try_do(std::declval<type_set<Ts...>*>()));
    };
    template<typename Neo>
    typename push_back<Neo>::set_type operator<<(Neo);
    template <typename Neo>
    struct push_front final
    {
        static type_set<Ts...> try_do(contains_type<Neo>*);
        static type_set<Neo, Ts...> try_do(...);
        using set_type = decltype(try_do(std::declval<type_set<Ts...>*>()));
    };
    template<typename Neo>
    typename push_front<Neo>::set_type operator>>(Neo);
    template <size_t N>
    using at = std::variant_alternative_t<N, variant_type>;
};
}
namespace kawaii::mpl
{
using ::kawaii_internal::mpl::is_c_compatible_v;
using ::kawaii_internal::mpl::is_initializer_list_v;
using ::kawaii_internal::mpl::has_duplicates_v;
template <typename... Ts>
using type_vector = ::kawaii_internal::mpl::type_vector<Ts...>;
template <typename... Ts>
using type_set = ::kawaii_internal::mpl::type_set<Ts...>;
}
