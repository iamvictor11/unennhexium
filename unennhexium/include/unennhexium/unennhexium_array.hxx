// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_ANSI_HXX
#define UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_ANSI_HXX
#include <array>
#include <cstddef>

namespace unennhexium_internal_array
{
template <typename T, size_t N, size_t... Dims>
struct array_type
{
    using type = std::array<typename array_type<T, Dims ...>::type, N>;
};
template<typename T, size_t N>
struct array_type<T, N>
{
    using type = std::array<T, N>;
};
template <typename T, size_t... Dims>
using array_T = typename array_type<T, Dims ...>::type;
}
namespace unennhexium
{
template <typename T, size_t... Dims>
requires (sizeof...(Dims) > 0)
using array = unennhexium_internal_array::array_T<T, Dims ...>;
}

#endif
