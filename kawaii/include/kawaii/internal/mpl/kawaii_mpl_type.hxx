// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

namespace kawaii_internal::mpl
{
// MARK: remove_cvref
template <typename T>
struct remove_cvref final { using type = std::remove_cv_t<std::remove_reference_t<T> >; };
template <typename T>
using remove_cvref_t = remove_cvref<T>::type;

// MARK: is_c_compatible
template <typename T>
struct is_c_compatible final : std::bool_constant<std::is_default_constructible_v<T> && std::is_trivially_destructible_v<T> > {};
template <typename T>
inline constexpr bool is_c_compatible_v = is_c_compatible<T>::value;

// MARK: is_initializer_list
template <typename T>
struct is_initializer_list final : std::false_type {};
template <typename U>
struct is_initializer_list<std::initializer_list<U> > final : std::true_type {};
template <typename T>
inline constexpr bool is_initializer_list_v = is_initializer_list<std::remove_cv_t<T> >::value;

// MARK: is_one_of
template <typename T, typename... Ts>
struct is_one_of final : std::bool_constant<(std::is_same_v<T, Ts> || ...)> {};
template <typename T, typename... Ts>
inline constexpr bool is_one_of_v = is_one_of<T, Ts...>::value;

// MARK: has_duplicates
template <typename... Ts>
struct has_duplicates final : std::false_type {};
template <typename T, typename... Rest>
struct has_duplicates<T, Rest...> final : std::bool_constant<(std::is_same_v<T, Rest> || ...) || has_duplicates<Rest...>::value> {};
template <>
struct has_duplicates<> final : std::false_type {};
template <typename... Ts>
inline constexpr bool has_duplicates_v = has_duplicates<Ts...>::value;
}

namespace kawaii::mpl
{
using ::kawaii_internal::mpl::remove_cvref;
using ::kawaii_internal::mpl::remove_cvref_t;
using ::kawaii_internal::mpl::is_c_compatible;
using ::kawaii_internal::mpl::is_c_compatible_v;
using ::kawaii_internal::mpl::is_initializer_list;
using ::kawaii_internal::mpl::is_initializer_list_v;
using ::kawaii_internal::mpl::is_one_of;
using ::kawaii_internal::mpl::is_one_of_v;
using ::kawaii_internal::mpl::has_duplicates;
using ::kawaii_internal::mpl::has_duplicates_v;
}
