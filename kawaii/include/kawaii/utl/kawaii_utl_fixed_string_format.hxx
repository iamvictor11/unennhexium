// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_FIXED_STRING_FORMAT_HXX
#define KAWAII_UTL_KAWAII_UTL_FIXED_STRING_FORMAT_HXX
#include "kawaii/utl/kawaii_utl_fixed_string.hxx"
#include <version>

// MARK: format
#ifdef __cpp_lib_format
#include <format>

namespace std
{
template <typename CharT, std::size_t N, typename Traits>
struct formatter<::kawaii_internal::utl::basic_fixed_string_T<CharT, N, Traits>, CharT> :
    formatter<basic_string_view<CharT, Traits>, CharT>
{
    template <typename ParseContext>
    constexpr auto parse(ParseContext& context)
    {
        return std::formatter<basic_string_view<CharT, Traits>, CharT>::parse(context);
    }
    template <typename FormatContext>
    auto format(const ::kawaii_internal::utl::basic_fixed_string_T<CharT, N, Traits>& value,
        FormatContext& context) const
    {
        return std::formatter<basic_string_view<CharT, Traits>, CharT>::format(value.view(), context);
    }
};
}
#endif

#endif
