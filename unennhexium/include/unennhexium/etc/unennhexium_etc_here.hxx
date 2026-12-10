// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_HERE_HXX
#define UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_HERE_HXX
#include <source_location>
#include <string_view>
#include <cstdint>

#if __cpp_lib_source_location
namespace unennhexium_internal_here
{
struct frame_T final
{
public:
    std::source_location location;
    uint64_t absolute = static_cast<uint64_t>(-1);
    frame_T* parent = nullptr;
public:
    constexpr frame_T(std::source_location loc) noexcept : location{ loc } {}
public:
    constexpr bool operator==(const frame_T& other) const noexcept
    {
        return location.line() == other.location.line() &&
            location.column() == other.location.column() &&
            std::string_view{ location.file_name() } == std::string_view{ other.location.file_name() } &&
            std::string_view{ location.function_name() } == std::string_view{ other.location.function_name() } &&
            absolute == other.absolute &&
            parent == other.parent;
    }
    constexpr bool operator!=(const frame_T& other) const noexcept
    {
        return !(*this == other);
    }
};
}
namespace unennhexium::here
{
using frame = ::unennhexium_internal_here::frame_T;
}
#endif

#endif
