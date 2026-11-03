// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstdint>
#include <concepts>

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
}
namespace kawaii::bflag
{
using ::kawaii_internal::bflag::count;
}
