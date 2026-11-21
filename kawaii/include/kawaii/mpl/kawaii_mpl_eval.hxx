// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_MPL_KAWAII_MPL_EVAL_HXX
#define KAWAII_MPL_KAWAII_MPL_EVAL_HXX
#include <cstdint>
#include <cstddef>
#include <climits>
#include <algorithm>
#include <type_traits>

namespace kawaii_internal::mpl
{
// MARK: size
template<typename... T>
inline constexpr size_t pack_size_of = (0 + ... + sizeof(T));
// MARK: domain
template <typename T>
inline constexpr auto domain_of = []() consteval -> size_t
{
    constexpr size_t bits = sizeof(T) * CHAR_BIT;
    size_t result = 1;
    for (size_t i = 0; i < bits; ++i)
        result *= 2;
    return result;
}();
// MARK: sequence
template <typename Num, Num... X>
requires (std::is_arithmetic_v<Num>)
struct sequence_traits final
{
    static constexpr size_t len = sizeof...(X);
    static constexpr bool empty = (len == 0);
    static constexpr Num sum = (Num{0} + ... + X);
    static constexpr double avg = empty ? 0.0 : static_cast<double>(sum) / len;
    static constexpr Num min = empty ? Num{} : std::min({X...});
    static constexpr Num max = empty ? Num{} : std::max({X...});
    static constexpr size_t zeroc = (0 + ... + (X == 0 ? 1 : 0));
};
}

namespace kawaii::mpl
{
using ::kawaii_internal::mpl::pack_size_of;
using ::kawaii_internal::mpl::domain_of;
template <typename Num, Num... X> using sequence = ::kawaii_internal::mpl::sequence_traits<Num, X...>;
template <typename Num, Num... X> inline constexpr auto sum_v = sequence<Num, X...>::sum;
template <typename Num, Num... X> inline constexpr auto avg_v = sequence<Num, X...>::avg;
template <typename Num, Num... X> inline constexpr auto min_v = sequence<Num, X...>::min;
template <typename Num, Num... X> inline constexpr auto max_v = sequence<Num, X...>::max;
}

#endif
