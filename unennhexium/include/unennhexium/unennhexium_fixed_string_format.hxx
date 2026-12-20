// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_FIXED_STRING_FORMAT_HXX
#define UNENNHEXIUM_UNENNHEXIUM_FIXED_STRING_FORMAT_HXX
#include "./unennhexium_fixed_string.hxx"
#include <version>

// MARK: format
#ifdef __cpp_lib_format
#include <format>

namespace std
{
template <typename CharT, size_t N, typename Traits>
struct formatter<::unennhexium_internal_fixed_string::basic_fixed_string_T<CharT, N, Traits>, CharT> :
    formatter<basic_string_view<CharT, Traits>, CharT>
{
    template <typename ParseContext>
    constexpr auto parse(ParseContext& context)
    {
        return std::formatter<basic_string_view<CharT, Traits>, CharT>::parse(context);
    }
    template <typename FormatContext>
    auto format(const ::unennhexium_internal_fixed_string::basic_fixed_string_T<CharT, N, Traits>& value, FormatContext& context) const
    {
        return std::formatter<basic_string_view<CharT, Traits>, CharT>::format(value.view(), context);
    }
};
}
#endif

#endif
