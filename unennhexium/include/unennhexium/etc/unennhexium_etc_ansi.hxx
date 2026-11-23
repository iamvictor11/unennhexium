// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_ANSI_HXX
#define UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_ANSI_HXX
#include <string_view>
#include <array>
#include <cstdint>

namespace unennhexium_internal_ansi
{
inline constexpr std::string_view reset     = "\033[0m";
inline constexpr std::string_view bold      = "\033[1m";
inline constexpr std::string_view dim       = "\033[2m";
inline constexpr std::string_view italic    = "\033[3m";
inline constexpr std::string_view underline = "\033[4m";
inline constexpr std::string_view reverse   = "\033[7m";

inline constexpr std::string_view fg_black      = "\033[30m";
inline constexpr std::string_view fg_red        = "\033[31m";
inline constexpr std::string_view fg_green      = "\033[32m";
inline constexpr std::string_view fg_yellow     = "\033[33m";
inline constexpr std::string_view fg_blue       = "\033[34m";
inline constexpr std::string_view fg_magenta    = "\033[35m";
inline constexpr std::string_view fg_cyan       = "\033[36m";
inline constexpr std::string_view fg_white      = "\033[37m";

inline constexpr std::string_view fg_bright_black   = "\033[90m";
inline constexpr std::string_view fg_bright_red     = "\033[91m";
inline constexpr std::string_view fg_bright_green   = "\033[92m";
inline constexpr std::string_view fg_bright_yellow  = "\033[93m";
inline constexpr std::string_view fg_bright_blue    = "\033[94m";
inline constexpr std::string_view fg_bright_magenta = "\033[95m";
inline constexpr std::string_view fg_bright_cyan    = "\033[96m";
inline constexpr std::string_view fg_bright_white   = "\033[97m";

inline constexpr std::string_view bg_black      = "\033[40m";
inline constexpr std::string_view bg_red        = "\033[41m";
inline constexpr std::string_view bg_green      = "\033[42m";
inline constexpr std::string_view bg_yellow     = "\033[43m";
inline constexpr std::string_view bg_blue       = "\033[44m";
inline constexpr std::string_view bg_magenta    = "\033[45m";
inline constexpr std::string_view bg_cyan       = "\033[46m";
inline constexpr std::string_view bg_white      = "\033[47m";

inline constexpr std::string_view bg_bright_black   = "\033[100m";
inline constexpr std::string_view bg_bright_red     = "\033[101m";
inline constexpr std::string_view bg_bright_green   = "\033[102m";
inline constexpr std::string_view bg_bright_yellow  = "\033[103m";
inline constexpr std::string_view bg_bright_blue    = "\033[104m";
inline constexpr std::string_view bg_bright_magenta = "\033[105m";
inline constexpr std::string_view bg_bright_cyan    = "\033[106m";
inline constexpr std::string_view bg_bright_white   = "\033[107m";
namespace detail
{
struct ansi256_table final
{
    static constexpr size_t MAX_LEN = 12;
    std::array<std::array<char, MAX_LEN>, 256> data{};
    std::array<uint8_t, 256> lens{};

    constexpr ansi256_table(std::string_view prefix) noexcept
    {
        for (int n = 0; n < 256; ++n)
        {
            size_t p = 0;
            for (char c : prefix) data[n][p++] = c;

            char tmp[3];
            int d = 0;
            int v = n;
            if (v == 0) { tmp[d++] = '0'; }
            else {
                while (v > 0) { tmp[d++] = static_cast<char>('0' + v % 10); v /= 10; }
            }
            while (d > 0) data[n][p++] = tmp[--d];

            data[n][p++] = 'm';
            lens[n] = static_cast<uint8_t>(p);
        }
    }
};
inline constexpr ansi256_table fg256_table{"\033[38;5;"};
inline constexpr ansi256_table bg256_table{"\033[48;5;"};
}
inline constexpr std::string_view fg256(uint8_t n) noexcept { return { detail::fg256_table.data[n].data(), detail::fg256_table.lens[n] }; }
inline constexpr std::string_view bg256(uint8_t n) noexcept { return { detail::bg256_table.data[n].data(), detail::bg256_table.lens[n] }; }
}
namespace unennhexium
{
namespace ansi = ::unennhexium_internal_ansi;
}

#endif
