// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_UUID_HXX
#define UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_UUID_HXX
#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <string_view>

namespace unennhexium_internal_uuid
{
enum class uuid_variant : uint8_t
{
    ncs = 0,
    rfc4122 = 1,
    microsoft = 2,
    future = 3
};

class uuid_T final
{
public:
    using byte_type = uint8_t;
    using array_type = std::array<byte_type, 16>;
    using string_type = std::string;
    static constexpr size_t byte_count = 16;
private:
    array_type m_bytes {};
private:
    static constexpr int s_hex_value(const char c) noexcept
    {
        if (c >= '0' && c <= '9')
            return c - '0';
        if (c >= 'a' && c <= 'f')
            return c - 'a' + 10;
        if (c >= 'A' && c <= 'F')
            return c - 'A' + 10;
        return -1;
    }
    static constexpr char s_lower(const char c) noexcept
    {
        if (c >= 'A' && c <= 'Z')
            return static_cast<char>(c - 'A' + 'a');
        return c;
    }
    static constexpr bool s_equals_ignore_case(const std::string_view left, const std::string_view right) noexcept
    {
        if (left.size() != right.size())
            return false;
        for (size_t index = 0; index < left.size(); ++index)
            if (s_lower(left[index]) != s_lower(right[index]))
                return false;
        return true;
    }
public:
    constexpr uuid_T() noexcept = default;
    constexpr uuid_T(const uuid_T& other) noexcept = default;
    constexpr uuid_T& operator=(const uuid_T& other) noexcept = default;
    constexpr ~uuid_T() noexcept = default;
    constexpr explicit uuid_T(const array_type& bytes) noexcept :
        m_bytes{ bytes } {}
    constexpr uuid_T(const uint64_t high, const uint64_t low) noexcept
    {
        for (size_t index = 0; index < 8; ++index)
        {
            m_bytes[index] = static_cast<byte_type>(high >> (56 - 8 * index));
            m_bytes[8 + index] = static_cast<byte_type>(low >> (56 - 8 * index));
        }
    }
public:
    static constexpr uuid_T nil() noexcept
    {
        return uuid_T{};
    }
    constexpr bool is_nil() const noexcept
    {
        return m_bytes == array_type{};
    }
    constexpr uint8_t version() const noexcept
    {
        return static_cast<uint8_t>(m_bytes[6] >> 4);
    }
    constexpr uuid_variant variant() const noexcept
    {
        const byte_type value = m_bytes[8];
        if ((value & 0x80) == 0)
            return uuid_variant::ncs;
        if ((value & 0xC0) == 0x80)
            return uuid_variant::rfc4122;
        if ((value & 0xE0) == 0xC0)
            return uuid_variant::microsoft;
        return uuid_variant::future;
    }
public:
    constexpr const array_type& bytes() const noexcept
    {
        return m_bytes;
    }
    constexpr byte_type* data() noexcept
    {
        return m_bytes.data();
    }
    constexpr const byte_type* data() const noexcept
    {
        return m_bytes.data();
    }
    constexpr size_t size() const noexcept
    {
        return byte_count;
    }
    constexpr byte_type& operator[](const size_t index) noexcept
    {
        return m_bytes[index];
    }
    constexpr const byte_type& operator[](const size_t index) const noexcept
    {
        return m_bytes[index];
    }
    constexpr array_type::iterator begin() noexcept
    {
        return m_bytes.begin();
    }
    constexpr array_type::const_iterator begin() const noexcept
    {
        return m_bytes.begin();
    }
    constexpr array_type::iterator end() noexcept
    {
        return m_bytes.end();
    }
    constexpr array_type::const_iterator end() const noexcept
    {
        return m_bytes.end();
    }
public:
    static constexpr uuid_T from_string(std::string_view text) noexcept
    {
        std::string_view view = text;
        if (view.size() >= 2 && view.front() == '{' && view.back() == '}')
            view = view.substr(1, view.size() - 2);
        if (view.size() >= 9 && s_equals_ignore_case(view.substr(0, 9), "urn:uuid:"))
            view.remove_prefix(9);
        if (view.size() >= 2 && view.front() == '{' && view.back() == '}')
            view = view.substr(1, view.size() - 2);
        const bool dashed = view.size() == 36;
        if (!dashed && view.size() != 32)
            return uuid_T::nil();
        if (dashed && (view[8] != '-' || view[13] != '-' || view[18] != '-' || view[23] != '-'))
            return uuid_T::nil();
        uuid_T result {};
        size_t nibble = 0;
        for (size_t index = 0; index < view.size(); ++index)
        {
            if (dashed && (index == 8 || index == 13 || index == 18 || index == 23))
                continue;
            const int value = s_hex_value(view[index]);
            if (value < 0)
                return uuid_T::nil();
            if ((nibble % 2) == 0)
                result.m_bytes[nibble / 2] = static_cast<byte_type>(value << 4);
            else
                result.m_bytes[nibble / 2] = static_cast<byte_type>(result.m_bytes[nibble / 2] | value);
            ++nibble;
        }
        return result;
    }
    constexpr std::string to_string() const
    {
        constexpr char digits[] = "0123456789abcdef";
        std::string result(36, '-');
        size_t out = 0;
        for (size_t index = 0; index < 16; ++index)
        {
            if (index == 4 || index == 6 || index == 8 || index == 10)
                ++out;
            result[out++] = digits[m_bytes[index] >> 4];
            result[out++] = digits[m_bytes[index] & 0x0F];
        }
        return result;
    }
    static uuid_T random()
    {
        return random(uuid_variant::rfc4122);
    }
    static uuid_T random(const uuid_variant variant, const uint8_t version = 4)
    {
        std::random_device device {};
        std::mt19937_64 engine { static_cast<uint64_t>(device()) ^ (static_cast<uint64_t>(device()) << 32) };
        uuid_T result { engine(), engine() };
        result.m_bytes[6] = static_cast<byte_type>((result.m_bytes[6] & 0x0F) | (static_cast<byte_type>(version & 0x0F) << 4));
        byte_type& variant_byte = result.m_bytes[8];
        switch (variant)
        {
        case uuid_variant::ncs:
            variant_byte = static_cast<byte_type>(variant_byte & 0x7F);
            break;
        case uuid_variant::rfc4122:
            variant_byte = static_cast<byte_type>((variant_byte & 0x3F) | 0x80);
            break;
        case uuid_variant::microsoft:
            variant_byte = static_cast<byte_type>((variant_byte & 0x1F) | 0xC0);
            break;
        case uuid_variant::future:
            variant_byte = static_cast<byte_type>((variant_byte & 0x1F) | 0xE0);
            break;
        }
        return result;
    }
public:
    friend constexpr bool operator==(const uuid_T& lhs, const uuid_T& rhs) noexcept
    {
        return lhs.m_bytes == rhs.m_bytes;
    }
    friend constexpr auto operator<=>(const uuid_T& lhs, const uuid_T& rhs) noexcept
    {
        return lhs.m_bytes <=> rhs.m_bytes;
    }
};
}
namespace unennhexium
{
using uuid_variant = ::unennhexium_internal_uuid::uuid_variant;
inline constexpr auto uuid_variant_ncs = uuid_variant::ncs;
inline constexpr auto uuid_variant_rfc4122 = uuid_variant::rfc4122;
inline constexpr auto uuid_variant_microsoft = uuid_variant::microsoft;
inline constexpr auto uuid_variant_future = uuid_variant::future;
using uuid = ::unennhexium_internal_uuid::uuid_T;
}
namespace std
{
template <>
struct hash<::unennhexium_internal_uuid::uuid_T>
{
    size_t operator()(const ::unennhexium_internal_uuid::uuid_T& value) const noexcept
    {
        size_t result = static_cast<size_t>(14695981039346656037ull);
        for (const uint8_t byte : value.bytes())
        {
            result ^= byte;
            result *= static_cast<size_t>(1099511628211ull);
        }
        return result;
    }
};
}

#endif
