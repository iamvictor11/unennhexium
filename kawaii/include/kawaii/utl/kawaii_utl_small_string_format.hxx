// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_SMALL_STRING_FORMAT_HXX
#define KAWAII_UTL_KAWAII_UTL_SMALL_STRING_FORMAT_HXX
#include "kawaii/utl/kawaii_utl_small_string.hxx"
#include <version>

// MARK: format
#ifdef __cpp_lib_format
#include <format>

namespace std
{
template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
struct formatter<::kawaii_internal_utl::basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>, CharT> :
    formatter<basic_string_view<CharT, Traits>, CharT>
{
    template <typename ParseContext>
    constexpr auto parse(ParseContext& context)
    {
        return std::formatter<basic_string_view<CharT, Traits>, CharT>::parse(context);
    }
    template <typename FormatContext>
    auto format(
        const ::kawaii_internal_utl::basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& value,
        FormatContext& context
    ) const
    {
        return std::formatter<basic_string_view<CharT, Traits>, CharT>::format(value.view(), context);
    }
};
}
#endif

#endif
