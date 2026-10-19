// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <cassert>
#include <stdexcept>
#include <string>
#include <memory>
#include <limits>
#include <ios>
#include <istream>
#include <ostream>

namespace kawaii_internal::utl
{
template <size_t Bits>
class bitset_t final
{
    static_assert(Bits > 0, "bitset_t bit count must be greater than 0");
public:
    using size_type = size_t;
    using word_type = uint64_t;
private:
    static constexpr size_type WordBits = sizeof(word_type) * 8;
    static constexpr size_type WordCount = (Bits + WordBits - 1) / WordBits;
private:
    word_type m_words[WordCount] {};
public:
    class reference final
    {
        friend class bitset_t;
    private:
        bitset_t* m_bits;
        size_type m_pos;
    private:
        constexpr reference(bitset_t& bits, size_type pos) noexcept : m_bits(&bits), m_pos(pos) {}
    public:
        constexpr reference(const reference&) noexcept = default;
        constexpr reference& operator=(const reference& other) noexcept
        {
            return *this = static_cast<bool>(other);
        }
        constexpr reference& operator=(bool value) noexcept
        {
            m_bits->set_bit_unchecked_(m_pos, value);
            return *this;
        }
        constexpr operator bool() const noexcept
        {
            return m_bits->get_bit_(m_pos);
        }
        constexpr bool operator~() const noexcept
        {
            return !m_bits->get_bit_(m_pos);
        }
        constexpr reference& flip() noexcept
        {
            m_bits->flip_bit_unchecked_(m_pos);
            return *this;
        }
        constexpr reference& operator&=(bool value) noexcept
        {
            if (!value)
                m_bits->set_bit_unchecked_(m_pos, false);
            return *this;
        }
        constexpr reference& operator|=(bool value) noexcept
        {
            if (value)
                m_bits->set_bit_unchecked_(m_pos, true);
            return *this;
        }
        constexpr reference& operator^=(bool value) noexcept
        {
            if (value)
                m_bits->flip_bit_unchecked_(m_pos);
            return *this;
        }
    };
public:
    constexpr bitset_t() noexcept = default;
    constexpr bitset_t(const word_type value) noexcept
    {
        m_words[0] = value;
        mask_tail_();
    }
    template <typename CharT, typename Traits, typename Alloc>
    explicit bitset_t(
        const std::basic_string<CharT, Traits, Alloc>& str,
        size_type pos = 0,
        size_type n = std::basic_string<CharT, Traits, Alloc>::npos,
        CharT zero = CharT('0'),
        CharT one = CharT('1')
    )
    {
        init_from_chars_(str.data(), str.size(), pos, n, zero, one);
    }
    template <typename CharT>
    explicit bitset_t(
        const CharT* str,
        size_type n = size_type(-1),
        CharT zero = CharT('0'),
        CharT one = CharT('1')
    )
    {
        if (str == nullptr)
            throw std::invalid_argument("bitset_t: null string");

        size_type len = 0;
        while (str[len] != CharT())
            ++len;

        init_from_chars_(str, len, 0, n, zero, one);
    }
    constexpr bitset_t(std::initializer_list<size_type> positions)
    {
        for (const size_type position : positions)
            set(position);
    }
public:
    constexpr size_type size() const noexcept { return Bits; }
    constexpr size_type word_count() const noexcept { return WordCount; }
public:
    constexpr reference operator[](const size_type index) noexcept
    {
        assert(index < Bits && "bitset_t::operator[] index out of range");
        return reference(*this, index);
    }
    constexpr bool operator[](const size_type index) const noexcept
    {
        assert(index < Bits && "bitset_t::operator[] index out of range");
        return get_bit_(index);
    }
public:
    constexpr bitset_t& set(const size_type index)
    {
        if (index >= Bits)
            throw std::out_of_range("bitset_t::set index out of range");

        set_bit_unchecked_(index, true);
        return *this;
    }
    constexpr bitset_t& set(const size_type index, const bool value)
    {
        if (index >= Bits)
            throw std::out_of_range("bitset_t::set index out of range");

        set_bit_unchecked_(index, value);
        return *this;
    }
    constexpr bitset_t& reset(const size_type index)
    {
        if (index >= Bits)
            throw std::out_of_range("bitset_t::reset index out of range");

        set_bit_unchecked_(index, false);
        return *this;
    }
    constexpr bitset_t& flip(const size_type index)
    {
        if (index >= Bits)
            throw std::out_of_range("bitset_t::flip index out of range");

        flip_bit_unchecked_(index);
        return *this;
    }
    constexpr bool test(const size_type index) const
    {
        if (index >= Bits)
            throw std::out_of_range("bitset_t::test index out of range");

        return get_bit_(index);
    }
public:
    constexpr bitset_t& set() noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] = ~word_type{ 0 };

        mask_tail_();
        return *this;
    }
    constexpr bitset_t& reset() noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] = word_type{ 0 };

        return *this;
    }
    constexpr bitset_t& flip() noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] = ~m_words[i];

        mask_tail_();
        return *this;
    }
public:
    constexpr bitset_t& add(const bitset_t& other) noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] |= other.m_words[i];

        return *this;
    }
    constexpr bitset_t& operator&=(const bitset_t& other) noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] &= other.m_words[i];

        return *this;
    }
    constexpr bitset_t& operator|=(const bitset_t& other) noexcept
    {
        return add(other);
    }
    constexpr bitset_t& operator^=(const bitset_t& other) noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] ^= other.m_words[i];

        return *this;
    }
    constexpr bitset_t operator~() const noexcept
    {
        bitset_t result(*this);
        result.flip();
        return result;
    }
    friend constexpr bitset_t operator&(const bitset_t& lhs, const bitset_t& rhs) noexcept
    {
        bitset_t result(lhs);
        result &= rhs;
        return result;
    }
    friend constexpr bitset_t operator|(const bitset_t& lhs, const bitset_t& rhs) noexcept
    {
        bitset_t result(lhs);
        result |= rhs;
        return result;
    }
    friend constexpr bitset_t operator^(const bitset_t& lhs, const bitset_t& rhs) noexcept
    {
        bitset_t result(lhs);
        result ^= rhs;
        return result;
    }
public:
    constexpr bitset_t& operator<<=(const size_type pos) noexcept
    {
        if (pos >= Bits)
        {
            reset();
            return *this;
        }

        if (pos == 0)
            return *this;

        const size_type word_shift = pos / WordBits;
        const size_type bit_shift = pos % WordBits;

        if (bit_shift == 0)
        {
            for (size_type i = WordCount; i-- > word_shift; )
                m_words[i] = m_words[i - word_shift];
        }
        else
        {
            for (size_type i = WordCount; i-- > word_shift; )
            {
                word_type value = m_words[i - word_shift] << bit_shift;

                if (i > word_shift)
                    value |= m_words[i - word_shift - 1] >> (WordBits - bit_shift);

                m_words[i] = value;
            }
        }

        for (size_type i = 0; i < word_shift; ++i)
            m_words[i] = word_type{ 0 };

        mask_tail_();
        return *this;
    }
    constexpr bitset_t& operator>>=(const size_type pos) noexcept
    {
        if (pos >= Bits)
        {
            reset();
            return *this;
        }

        if (pos == 0)
            return *this;

        const size_type word_shift = pos / WordBits;
        const size_type bit_shift = pos % WordBits;

        if (bit_shift == 0)
        {
            for (size_type i = 0; i + word_shift < WordCount; ++i)
                m_words[i] = m_words[i + word_shift];
        }
        else
        {
            for (size_type i = 0; i + word_shift < WordCount; ++i)
            {
                word_type value = m_words[i + word_shift] >> bit_shift;

                if (i + word_shift + 1 < WordCount)
                    value |= m_words[i + word_shift + 1] << (WordBits - bit_shift);

                m_words[i] = value;
            }
        }

        for (size_type i = WordCount - word_shift; i < WordCount; ++i)
            m_words[i] = word_type{ 0 };

        mask_tail_();
        return *this;
    }
    friend constexpr bitset_t operator<<(bitset_t lhs, const size_type pos) noexcept
    {
        lhs <<= pos;
        return lhs;
    }
    friend constexpr bitset_t operator>>(bitset_t lhs, const size_type pos) noexcept
    {
        lhs >>= pos;
        return lhs;
    }
public:
    constexpr size_type count() const noexcept
    {
        size_type result = 0;

        for (size_type i = 0; i < WordCount; ++i)
            result += popcount_(m_words[i]);

        return result;
    }
    constexpr bool none() const noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
        {
            if (m_words[i] != word_type{ 0 })
                return false;
        }

        return true;
    }
    constexpr bool any() const noexcept
    {
        return !none();
    }
    constexpr bool all() const noexcept
    {
        return count() == Bits;
    }
public:
    constexpr size_type find_first() const noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
        {
            const word_type word = m_words[i];

            if (word == word_type{ 0 })
                continue;

            const size_type index = i * WordBits + count_trailing_zeros_(word);
            return index < Bits ? index : Bits;
        }

        return Bits;
    }
public:
    template <
        typename CharT = char,
        typename Traits = std::char_traits<CharT>,
        typename Allocator = std::allocator<CharT>
    >
    std::basic_string<CharT, Traits, Allocator> to_string(
        CharT zero = CharT('0'),
        CharT one = CharT('1')
    ) const
    {
        std::basic_string<CharT, Traits, Allocator> result;
        result.resize(Bits);

        for (size_type i = 0; i < Bits; ++i)
            result[i] = get_bit_(Bits - 1 - i) ? one : zero;

        return result;
    }
    unsigned long to_ulong() const
    {
        constexpr size_type target_bits = std::numeric_limits<unsigned long>::digits;

        if (has_any_above_(target_bits))
            throw std::overflow_error("bitset_t::to_ulong overflow");

        unsigned long long value = 0;

        for (size_type i = 0; i < WordCount && i * WordBits < target_bits; ++i)
        {
            unsigned long long word = m_words[i];
            const size_type remaining = target_bits - i * WordBits;

            if (remaining < WordBits)
                word &= ((word_type{ 1 } << remaining) - 1);

            value |= word << (i * WordBits);
        }

        return static_cast<unsigned long>(value);
    }
    unsigned long long to_ullong() const
    {
        constexpr size_type target_bits = std::numeric_limits<unsigned long long>::digits;

        if (has_any_above_(target_bits))
            throw std::overflow_error("bitset_t::to_ullong overflow");

        unsigned long long value = 0;

        for (size_type i = 0; i < WordCount && i * WordBits < target_bits; ++i)
        {
            unsigned long long word = m_words[i];
            const size_type remaining = target_bits - i * WordBits;

            if (remaining < WordBits)
                word &= ((word_type{ 1 } << remaining) - 1);

            value |= word << (i * WordBits);
        }

        return value;
    }
public:
    constexpr bool operator==(const bitset_t& other) const noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
        {
            if (m_words[i] != other.m_words[i])
                return false;
        }

        return true;
    }
    constexpr bool operator!=(const bitset_t& other) const noexcept
    {
        return !(*this == other);
    }
    constexpr bool equals(const bitset_t& other) const noexcept
    {
        return *this == other;
    }
public:
    constexpr const word_type* words() const noexcept
    {
        return m_words;
    }
private:
    template <typename CharT>
    void init_from_chars_(
        const CharT* data,
        const size_type len,
        const size_type pos,
        const size_type n,
        const CharT zero,
        const CharT one
    )
    {
        if (pos > len)
            throw std::out_of_range("bitset_t: string position out of range");

        size_type take = len - pos;

        if (n < take)
            take = n;

        if (take > Bits)
            take = Bits;

        reset();

        for (size_type i = 0; i < take; ++i)
        {
            const CharT ch = data[pos + i];
            const size_type bit = take - 1 - i;

            if (ch == one)
            {
                set_bit_unchecked_(bit, true);
            }
            else if (ch == zero)
            {
            }
            else
            {
                throw std::invalid_argument("bitset_t: invalid character");
            }
        }
    }
    constexpr bool has_any_above_(const size_type bits) const noexcept
    {
        for (size_type i = bits; i < Bits; ++i)
        {
            if (get_bit_(i))
                return true;
        }

        return false;
    }
    constexpr void set_bit_unchecked_(const size_type index, const bool value) noexcept
    {
        const word_type mask = word_type{ 1 } << (index % WordBits);

        if (value)
            m_words[index / WordBits] |= mask;
        else
            m_words[index / WordBits] &= ~mask;
    }
    constexpr void flip_bit_unchecked_(const size_type index) noexcept
    {
        m_words[index / WordBits] ^= (word_type{ 1 } << (index % WordBits));
    }
    constexpr bool get_bit_(const size_type index) const noexcept
    {
        return (m_words[index / WordBits] >> (index % WordBits)) & word_type{ 1 };
    }
    constexpr void mask_tail_() noexcept
    {
        constexpr size_type tail = Bits % WordBits;

        if constexpr (tail != 0)
            m_words[WordCount - 1] &= ((word_type{ 1 } << tail) - 1);
    }
    static constexpr size_type popcount_(word_type word) noexcept
    {
        size_type result = 0;

        while (word != word_type{ 0 })
        {
            word &= word - word_type{ 1 };
            ++result;
        }

        return result;
    }
    static constexpr size_type count_trailing_zeros_(word_type word) noexcept
    {
        size_type result = 0;

        while ((word & word_type{ 1 }) == word_type{ 0 })
        {
            word >>= 1;
            ++result;
        }

        return result;
    }
};

template <size_t Bits, typename CharT, typename Traits>
std::basic_ostream<CharT, Traits>& operator<<(
    std::basic_ostream<CharT, Traits>& os,
    const bitset_t<Bits>& bits
)
{
    return os << bits.template to_string<CharT, Traits, std::allocator<CharT>>(
        os.widen('0'),
        os.widen('1'));
}
template <size_t Bits, typename CharT, typename Traits>
std::basic_istream<CharT, Traits>& operator>>(
    std::basic_istream<CharT, Traits>& is,
    bitset_t<Bits>& bits
)
{
    std::basic_string<CharT, Traits> str;
    str.reserve(Bits);

    for (size_t i = 0; i < Bits; ++i)
    {
        CharT ch;

        if (!is.get(ch))
            break;

        if (ch == CharT('0') || ch == CharT('1'))
        {
            str.push_back(ch);
        }
        else
        {
            is.setstate(std::ios_base::failbit);
            break;
        }
    }

    if (!str.empty())
        bits = bitset_t<Bits>(str);
    else
        bits.reset();

    return is;
}
}

namespace kawaii::utl
{
template <size_t Bits>
using bitset = ::kawaii_internal::utl::bitset_t<Bits>;
}
