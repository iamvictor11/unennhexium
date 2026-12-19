// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_BITENUM_HXX
#define UNENNHEXIUM_UNENNHEXIUM_BITENUM_HXX
#include "./unennhexium_config.hxx"
#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace unennhexium_internal_bitenum
{
template <typename T, auto MAX_ENUM>
class bitenum_T final
{
    static_assert(
        std::is_enum_v<T>,
        "unennhexium::bitenum: T must be an enum type"
    );
    static_assert(
        std::is_same_v<std::remove_cvref_t<decltype(MAX_ENUM)>, T>,
        "unennhexium::bitenum: MAX_ENUM must be a value of the enum type T"
    );
    static_assert(
        static_cast<size_t>(MAX_ENUM) > 0,
        "unennhexium::bitenum: MAX_ENUM must be greater than zero"
    );
public:
    using enum_type = T;
    using bitset_type = std::bitset<static_cast<size_t>(MAX_ENUM)>;
    class reference;
    static constexpr size_t bit_count = static_cast<size_t>(MAX_ENUM);
private:
    using word_type = uint64_t;
    static constexpr size_t s_word_bits = 64;
    static constexpr size_t s_word_count = (bit_count + s_word_bits - 1) / s_word_bits;
    static constexpr word_type s_word_mask = ~word_type{ 0 };
    static constexpr size_t s_last_word_bits = bit_count % s_word_bits;
    static constexpr word_type s_last_word_mask = s_last_word_bits == 0 ? s_word_mask : ((word_type{ 1 } << s_last_word_bits) - 1);
    std::array<word_type, s_word_count> m_words {};
private:
    static constexpr size_t s_bit_index(const T value) noexcept
    {
        return static_cast<size_t>(value);
    }
    static constexpr void s_check_position(const size_t position)
    {
        if (position >= bit_count)
            UNENNHEXIUM_THROW(std::out_of_range{ "unennhexium::bitenum: position out of range" });
    }
    constexpr bool bit_at_(const size_t position) const noexcept
    {
        return ((m_words[position / s_word_bits] >> (position % s_word_bits)) & word_type{ 1 }) != 0;
    }
    constexpr void set_bit_(const size_t position, const bool value) noexcept
    {
        const word_type mask = word_type{ 1 } << (position % s_word_bits);
        if (value)
            m_words[position / s_word_bits] |= mask;
        else
            m_words[position / s_word_bits] &= ~mask;
    }
    constexpr void flip_bit_(const size_t position) noexcept
    {
        m_words[position / s_word_bits] ^= word_type{ 1 } << (position % s_word_bits);
    }
    constexpr void trim_() noexcept
    {
        if constexpr (s_last_word_bits != 0)
            m_words[s_word_count - 1] &= s_last_word_mask;
    }
    template <typename UnsignedInteger>
    constexpr UnsignedInteger to_integral_() const
    {
        static_assert(std::is_unsigned_v<UnsignedInteger>);
        constexpr size_t digits = static_cast<size_t>(std::numeric_limits<UnsignedInteger>::digits);
        UnsignedInteger result = 0;
        for (size_t index = 0; index < bit_count; ++index)
        {
            if (!bit_at_(index))
                continue;
            if (index >= digits)
                UNENNHEXIUM_THROW(std::overflow_error{ "unennhexium::bitenum: value does not fit" });
            result |= static_cast<UnsignedInteger>(UnsignedInteger{ 1 } << index);
        }
        return result;
    }
public:
    class reference final
    {
        friend class bitenum_T;
    private:
        word_type* m_word;
        word_type m_mask;
        constexpr reference(word_type& word, const size_t offset) noexcept :
            m_word{ &word }, m_mask{ word_type{ 1 } << offset } {}
    public:
        constexpr reference(const reference& other) noexcept = default;
        constexpr reference& operator=(const reference& other) noexcept
        {
            return *this = static_cast<bool>(other);
        }
        constexpr reference& operator=(const bool value) noexcept
        {
            if (value)
                *m_word |= m_mask;
            else
                *m_word &= ~m_mask;
            return *this;
        }
        constexpr bool operator~() const noexcept
        {
            return (*m_word & m_mask) == 0;
        }
        constexpr operator bool() const noexcept
        {
            return (*m_word & m_mask) != 0;
        }
        constexpr reference& flip() noexcept
        {
            *m_word ^= m_mask;
            return *this;
        }
        constexpr reference& operator&=(const bool value) noexcept
        {
            if (!value)
                *m_word &= ~m_mask;
            return *this;
        }
        constexpr reference& operator|=(const bool value) noexcept
        {
            if (value)
                *m_word |= m_mask;
            return *this;
        }
        constexpr reference& operator^=(const bool value) noexcept
        {
            if (value)
                *m_word ^= m_mask;
            return *this;
        }
    };
public:
    constexpr bitenum_T() noexcept = default;
    constexpr bitenum_T(const bitenum_T& other) noexcept = default;
    constexpr bitenum_T(bitenum_T&& other) noexcept = default;
    constexpr bitenum_T& operator=(const bitenum_T& other) noexcept = default;
    constexpr bitenum_T& operator=(bitenum_T&& other) noexcept = default;
    constexpr ~bitenum_T() noexcept = default;
    constexpr bitenum_T(std::initializer_list<T> values)
    {
        for (const T value : values)
            set(value);
    }
    bitenum_T(const bitset_type& bits) noexcept
    {
        for (size_t index = 0; index < bit_count; ++index)
            if (bits[index])
                set_bit_(index, true);
    }
public:
    constexpr bool operator[](const T position) const noexcept
    {
        return bit_at_(s_bit_index(position));
    }
    constexpr reference operator[](const T position) noexcept
    {
        const size_t index = s_bit_index(position);
        return reference{ m_words[index / s_word_bits], index % s_word_bits };
    }
    constexpr bool test(const T position) const
    {
        const size_t index = s_bit_index(position);
        s_check_position(index);
        return bit_at_(index);
    }
    constexpr bitenum_T& set() noexcept
    {
        for (word_type& word : m_words)
            word = s_word_mask;
        trim_();
        return *this;
    }
    constexpr bitenum_T& set(const T position, const bool value = true)
    {
        const size_t index = s_bit_index(position);
        s_check_position(index);
        set_bit_(index, value);
        return *this;
    }
    constexpr bitenum_T& reset() noexcept
    {
        for (word_type& word : m_words)
            word = 0;
        return *this;
    }
    constexpr bitenum_T& reset(const T position)
    {
        const size_t index = s_bit_index(position);
        s_check_position(index);
        set_bit_(index, false);
        return *this;
    }
    constexpr bitenum_T& flip() noexcept
    {
        for (word_type& word : m_words)
            word = ~word;
        trim_();
        return *this;
    }
    constexpr bitenum_T& flip(const T position)
    {
        const size_t index = s_bit_index(position);
        s_check_position(index);
        flip_bit_(index);
        return *this;
    }
    constexpr size_t count() const noexcept
    {
        size_t result = 0;
        for (const word_type word : m_words)
        {
            word_type value = word;
            while (value != 0)
            {
                value &= value - 1;
                ++result;
            }
        }
        return result;
    }
    constexpr size_t size() const noexcept
    {
        return bit_count;
    }
    constexpr bool all() const noexcept
    {
        for (size_t index = 0; index + 1 < s_word_count; ++index)
            if (m_words[index] != s_word_mask)
                return false;
        return m_words[s_word_count - 1] == s_last_word_mask;
    }
    constexpr bool any() const noexcept
    {
        for (const word_type word : m_words)
            if (word != 0)
                return true;
        return false;
    }
    constexpr bool none() const noexcept
    {
        return !any();
    }
    constexpr unsigned long to_ulong() const
    {
        return to_integral_<unsigned long>();
    }
    constexpr unsigned long long to_ullong() const
    {
        return to_integral_<unsigned long long>();
    }
    template <typename CharT = char, typename Traits = std::char_traits<CharT>, typename Allocator = std::allocator<CharT>>
    constexpr std::basic_string<CharT, Traits, Allocator> to_string(const CharT zero = CharT('0'), const CharT one = CharT('1')) const
    {
        std::basic_string<CharT, Traits, Allocator> result(bit_count, zero);
        for (size_t index = 0; index < bit_count; ++index)
            if (bit_at_(index))
                result[bit_count - index - 1] = one;
        return result;
    }
    bitset_type to_bitset() const
    {
        bitset_type result {};
        for (size_t index = 0; index < bit_count; ++index)
            if (bit_at_(index))
                result.set(index);
        return result;
    }
    constexpr bitenum_T& operator&=(const bitenum_T& other) noexcept
    {
        for (size_t index = 0; index < s_word_count; ++index)
            m_words[index] &= other.m_words[index];
        return *this;
    }
    constexpr bitenum_T& operator|=(const bitenum_T& other) noexcept
    {
        for (size_t index = 0; index < s_word_count; ++index)
            m_words[index] |= other.m_words[index];
        return *this;
    }
    constexpr bitenum_T& operator^=(const bitenum_T& other) noexcept
    {
        for (size_t index = 0; index < s_word_count; ++index)
            m_words[index] ^= other.m_words[index];
        return *this;
    }
    constexpr bitenum_T& operator<<=(const size_t position) noexcept
    {
        if (position >= bit_count)
        {
            reset();
            return *this;
        }
        const size_t word_shift = position / s_word_bits;
        const size_t bit_shift = position % s_word_bits;
        if (word_shift != 0)
        {
            for (size_t index = s_word_count; index > word_shift; --index)
                m_words[index - 1] = m_words[index - 1 - word_shift];
            for (size_t index = 0; index < word_shift; ++index)
                m_words[index] = 0;
        }
        if (bit_shift != 0)
        {
            for (size_t index = s_word_count - 1; index > 0; --index)
                m_words[index] = (m_words[index] << bit_shift) | (m_words[index - 1] >> (s_word_bits - bit_shift));
            m_words[0] <<= bit_shift;
        }
        trim_();
        return *this;
    }
    constexpr bitenum_T& operator>>=(const size_t position) noexcept
    {
        if (position >= bit_count)
        {
            reset();
            return *this;
        }
        const size_t word_shift = position / s_word_bits;
        const size_t bit_shift = position % s_word_bits;
        if (word_shift != 0)
        {
            for (size_t index = 0; index + word_shift < s_word_count; ++index)
                m_words[index] = m_words[index + word_shift];
            for (size_t index = s_word_count - word_shift; index < s_word_count; ++index)
                m_words[index] = 0;
        }
        if (bit_shift != 0)
        {
            for (size_t index = 0; index + 1 < s_word_count; ++index)
                m_words[index] = (m_words[index] >> bit_shift) | (m_words[index + 1] << (s_word_bits - bit_shift));
            m_words[s_word_count - 1] >>= bit_shift;
        }
        return *this;
    }
    constexpr bitenum_T operator~() const noexcept
    {
        bitenum_T result{ *this };
        result.flip();
        return result;
    }
    friend constexpr bitenum_T operator&(bitenum_T lhs, const bitenum_T& rhs) noexcept
    {
        lhs &= rhs;
        return lhs;
    }
    friend constexpr bitenum_T operator|(bitenum_T lhs, const bitenum_T& rhs) noexcept
    {
        lhs |= rhs;
        return lhs;
    }
    friend constexpr bitenum_T operator^(bitenum_T lhs, const bitenum_T& rhs) noexcept
    {
        lhs ^= rhs;
        return lhs;
    }
    friend constexpr bitenum_T operator<<(bitenum_T value, const size_t position) noexcept
    {
        value <<= position;
        return value;
    }
    friend constexpr bitenum_T operator>>(bitenum_T value, const size_t position) noexcept
    {
        value >>= position;
        return value;
    }
    friend constexpr bool operator==(const bitenum_T& lhs, const bitenum_T& rhs) noexcept
    {
        return lhs.m_words == rhs.m_words;
    }
    friend constexpr bool operator!=(const bitenum_T& lhs, const bitenum_T& rhs) noexcept
    {
        return !(lhs == rhs);
    }
};
}
namespace unennhexium
{
template <auto MAX_ENUM>
using bitenum = ::unennhexium_internal_bitenum::bitenum_T<std::remove_cvref_t<decltype(MAX_ENUM)>, MAX_ENUM>;
}

#endif
