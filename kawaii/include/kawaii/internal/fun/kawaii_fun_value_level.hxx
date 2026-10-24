// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstdint>
#include <array>
#include <tuple>
#include <optional>
#include <variant>
#include <utility>
#include <type_traits>
#include <functional>
#include <initializer_list>

namespace kawaii_internal::fun
{
// MARK: array_t
template <typename T, size_t N>
class array_t final
{
private:
    std::array<T, N> m_value;
};
// MARK: tuple_t
template <typename... Ts>
class tuple_t final
{
private:
    std::tuple<Ts...> m_value;
};
// MARK: maybe_t
template <typename T>
class maybe_t final
{
private:
    std::optional<T> m_value;
};
// MARK: either_t
template <typename Left, typename Right>
class either_t final
{
private:
    std::variant<Left, Right> m_value;
};
}
namespace kawaii::fun
{
template <typename T, size_t N>
using array = ::kawaii_internal::fun::array_t<T, N>;
template <typename... Ts>
using tuple = ::kawaii_internal::fun::tuple_t<Ts...>;
template <typename T>
using maybe = ::kawaii_internal::fun::maybe_t<T>;
template <typename Left, typename Right>
using either = ::kawaii_internal::fun::either_t<Left, Right>;
}
