// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_BITENUM_HXX
#define UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_BITENUM_HXX
#include <bitset>
#include <cstddef>
#include <initializer_list>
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
    using reference = typename bitset_type::reference;
    static constexpr size_t bit_count = static_cast<size_t>(MAX_ENUM);
private:
    bitset_type m_bits {};
private:
    static size_t bit_index(const T value) noexcept
    {
        return static_cast<size_t>(value);
    }
public:
    bitenum_T() noexcept = default;
    bitenum_T(const bitenum_T& other) noexcept = default;
    bitenum_T(bitenum_T&& other) noexcept = default;
    bitenum_T& operator=(const bitenum_T& other) noexcept = default;
    bitenum_T& operator=(bitenum_T&& other) noexcept = default;
    ~bitenum_T() noexcept = default;
    bitenum_T(std::initializer_list<T> values)
    {
        for (const T value : values)
            m_bits.set(bit_index(value));
    }
    bitenum_T(const bitset_type& bits) noexcept :
        m_bits{ bits } {}
public:
    bool operator[](const T position) const noexcept
    {
        return m_bits[bit_index(position)];
    }
    reference operator[](const T position) noexcept
    {
        return m_bits[bit_index(position)];
    }
    bool test(const T position) const
    {
        return m_bits.test(bit_index(position));
    }
    bitenum_T& set() noexcept
    {
        m_bits.set();
        return *this;
    }
    bitenum_T& set(const T position, const bool value = true)
    {
        m_bits.set(bit_index(position), value);
        return *this;
    }
    bitenum_T& reset() noexcept
    {
        m_bits.reset();
        return *this;
    }
    bitenum_T& reset(const T position)
    {
        m_bits.reset(bit_index(position));
        return *this;
    }
    bitenum_T& flip() noexcept
    {
        m_bits.flip();
        return *this;
    }
    bitenum_T& flip(const T position)
    {
        m_bits.flip(bit_index(position));
        return *this;
    }
    size_t count() const noexcept
    {
        return m_bits.count();
    }
    constexpr size_t size() const noexcept
    {
        return bit_count;
    }
    bool all() const noexcept
    {
        return m_bits.all();
    }
    bool any() const noexcept
    {
        return m_bits.any();
    }
    bool none() const noexcept
    {
        return m_bits.none();
    }
    unsigned long to_ulong() const
    {
        return m_bits.to_ulong();
    }
    unsigned long long to_ullong() const
    {
        return m_bits.to_ullong();
    }
    template <typename CharT = char, typename Traits = std::char_traits<CharT>, typename Allocator = std::allocator<CharT>>
    std::basic_string<CharT, Traits, Allocator> to_string(const CharT zero = CharT('0'), const CharT one = CharT('1')) const
    {
        return m_bits.template to_string<CharT, Traits, Allocator>(zero, one);
    }
    const bitset_type& to_bitset() const noexcept
    {
        return m_bits;
    }
    bitenum_T& operator&=(const bitenum_T& other) noexcept
    {
        m_bits &= other.m_bits;
        return *this;
    }
    bitenum_T& operator|=(const bitenum_T& other) noexcept
    {
        m_bits |= other.m_bits;
        return *this;
    }
    bitenum_T& operator^=(const bitenum_T& other) noexcept
    {
        m_bits ^= other.m_bits;
        return *this;
    }
    bitenum_T& operator<<=(const size_t position) noexcept
    {
        m_bits <<= position;
        return *this;
    }
    bitenum_T& operator>>=(const size_t position) noexcept
    {
        m_bits >>= position;
        return *this;
    }
    bitenum_T operator~() const noexcept
    {
        return bitenum_T{ ~m_bits };
    }
    friend bitenum_T operator&(const bitenum_T& lhs, const bitenum_T& rhs) noexcept
    {
        return bitenum_T{ lhs.m_bits & rhs.m_bits };
    }
    friend bitenum_T operator|(const bitenum_T& lhs, const bitenum_T& rhs) noexcept
    {
        return bitenum_T{ lhs.m_bits | rhs.m_bits };
    }
    friend bitenum_T operator^(const bitenum_T& lhs, const bitenum_T& rhs) noexcept
    {
        return bitenum_T{ lhs.m_bits ^ rhs.m_bits };
    }
    friend bitenum_T operator<<(bitenum_T value, const size_t position) noexcept
    {
        value <<= position;
        return value;
    }
    friend bitenum_T operator>>(bitenum_T value, const size_t position) noexcept
    {
        value >>= position;
        return value;
    }
    friend bool operator==(const bitenum_T& lhs, const bitenum_T& rhs) noexcept
    {
        return lhs.m_bits == rhs.m_bits;
    }
};
}
namespace unennhexium
{
template <auto MAX_ENUM>
using bitenum = ::unennhexium_internal_bitenum::bitenum_T<std::remove_cvref_t<decltype(MAX_ENUM)>, MAX_ENUM>;
}

#endif
