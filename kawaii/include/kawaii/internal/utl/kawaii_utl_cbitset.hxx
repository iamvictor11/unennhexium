// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <cassert>

namespace kawaii_internal::utl
{
template <size_t Bits>
class cbitset_t final
{
    static_assert(Bits > 0, "cbitset_t bit count must be greater than 0");
public:
    using size_type = size_t;
    using word_type = uint64_t;
private:
    static constexpr size_type WordBits = sizeof(word_type) * 8;
    static constexpr size_type WordCount = (Bits + WordBits - 1) / WordBits;
private:
    word_type m_words[WordCount] {};
public:
    constexpr cbitset_t() noexcept = default;
    constexpr cbitset_t(const word_type value) noexcept { m_words[0] = value; mask_tail_(); }
    constexpr cbitset_t(std::initializer_list<size_type> positions) noexcept
    {
        for (const size_type position : positions)
            set(position);
    }
public:
    constexpr size_type size() const noexcept { return Bits; }
    constexpr size_type word_count() const noexcept { return WordCount; }
public:
    constexpr cbitset_t& set(const size_type index) noexcept
    {
        assert(index < Bits && "cbitset_t::set index out of range");
        m_words[index / WordBits] |= (word_type{ 1 } << (index % WordBits));
        return *this;
    }
    constexpr cbitset_t& set(const size_type index, const bool value) noexcept
    {
        return value ? set(index) : reset(index);
    }
    constexpr cbitset_t& reset(const size_type index) noexcept
    {
        assert(index < Bits && "cbitset_t::reset index out of range");
        m_words[index / WordBits] &= ~(word_type{ 1 } << (index % WordBits));
        return *this;
    }
    constexpr cbitset_t& flip(const size_type index) noexcept
    {
        assert(index < Bits && "cbitset_t::flip index out of range");
        m_words[index / WordBits] ^= (word_type{ 1 } << (index % WordBits));
        return *this;
    }
    constexpr bool test(const size_type index) const noexcept
    {
        assert(index < Bits && "cbitset_t::test index out of range");
        return (m_words[index / WordBits] >> (index % WordBits)) & word_type{ 1 };
    }
    constexpr bool operator[](const size_type index) const noexcept { return test(index); }
public:
    constexpr cbitset_t& set() noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] = ~word_type{ 0 };
        mask_tail_();
        return *this;
    }
    constexpr cbitset_t& reset() noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] = word_type{ 0 };
        return *this;
    }
    constexpr cbitset_t& flip() noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] = ~m_words[i];
        mask_tail_();
        return *this;
    }
public:
    constexpr cbitset_t& add(const cbitset_t& other) noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] |= other.m_words[i];
        return *this;
    }
    constexpr cbitset_t& operator&=(const cbitset_t& other) noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] &= other.m_words[i];
        return *this;
    }
    constexpr cbitset_t& operator|=(const cbitset_t& other) noexcept { return add(other); }
    constexpr cbitset_t& operator^=(const cbitset_t& other) noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            m_words[i] ^= other.m_words[i];
        return *this;
    }
    constexpr cbitset_t operator~() const noexcept
    {
        cbitset_t result(*this);
        result.flip();
        return result;
    }
    friend constexpr cbitset_t operator&(const cbitset_t& lhs, const cbitset_t& rhs) noexcept
    {
        cbitset_t result(lhs);
        result &= rhs;
        return result;
    }
    friend constexpr cbitset_t operator|(const cbitset_t& lhs, const cbitset_t& rhs) noexcept
    {
        cbitset_t result(lhs);
        result |= rhs;
        return result;
    }
    friend constexpr cbitset_t operator^(const cbitset_t& lhs, const cbitset_t& rhs) noexcept
    {
        cbitset_t result(lhs);
        result ^= rhs;
        return result;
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
            if (m_words[i] != word_type{ 0 })
                return false;
        return true;
    }
    constexpr bool any() const noexcept { return !none(); }
    constexpr bool all() const noexcept { return count() == Bits; }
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
    constexpr bool operator==(const cbitset_t& other) const noexcept
    {
        for (size_type i = 0; i < WordCount; ++i)
            if (m_words[i] != other.m_words[i])
                return false;
        return true;
    }
    constexpr bool operator!=(const cbitset_t& other) const noexcept { return !(*this == other); }
    constexpr bool equals(const cbitset_t& other) const noexcept { return *this == other; }
public:
    constexpr const word_type* words() const noexcept { return m_words; }
private:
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
}
namespace kawaii::utl
{
template <size_t Bits>
using cbitset = ::kawaii_internal::utl::cbitset_t<Bits>;
}
