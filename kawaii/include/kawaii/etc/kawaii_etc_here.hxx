// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <source_location>
#include <cstdint>

namespace kawaii_internal::here
{
struct frame_T final
{
public:
    std::source_location location;
    uint64_t absolute = static_cast<uint64_t>(-1);
    frame_T* parent = nullptr;
public:
    frame_T(std::source_location loc) : location{ loc } {}
public:
    constexpr bool operator==(const frame_T& other) const noexcept
    {
        return location.line() == other.location.line() &&
            location.column() == other.location.column() &&
            location.file_name() == other.location.file_name() &&
            location.function_name() == other.location.function_name() &&
            absolute == absolute &&
            parent == parent;
    }
};
}
namespace kawaii::here
{
using frame = ::kawaii_internal::here::frame_T;
}
