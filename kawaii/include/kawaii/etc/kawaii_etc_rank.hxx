// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstdint>
#include <cassert>

namespace kawaii_internal::etc
{
class rank_T final
{
private:
    uint32_t m_abs = 0;
    uint32_t m_lo = 0;
    uint32_t m_hi = 0;
public:
    constexpr size_t abs() const noexcept { return m_abs; }
    constexpr size_t rel1() const noexcept { return m_lo & 0x7Fu; }
    constexpr size_t rel2() const noexcept { return (m_lo >> 7) & 0xFFu; }
    constexpr size_t rel3() const noexcept { return (m_lo >> 15) & 0xFFu; }
    constexpr size_t rel4() const noexcept { return (m_lo >> 23) & 0x1FFu; }
    constexpr size_t rel5() const noexcept { return m_hi & 0x1FFu; }
    constexpr size_t rel6() const noexcept { return (m_hi >> 9) & 0x1FFu; }
    constexpr size_t rel7() const noexcept { return (m_hi >> 18) & 0x1FFu; }
    constexpr void abs(size_t value) noexcept
    {
        assert(value <= UINT32_MAX);
        m_abs = static_cast<uint32_t>(value);
    }
    constexpr void rel1(size_t value) noexcept
    {
        assert(value <= 64);
        m_lo = (m_lo & ~0x7Fu) | (static_cast<uint32_t>(value) & 0x7Fu);
    }
    constexpr void rel2(size_t value) noexcept
    {
        assert(value <= 128);
        m_lo = (m_lo & ~(0xFFu << 7)) | ((static_cast<uint32_t>(value) & 0xFFu) << 7);
    }
    constexpr void rel3(size_t value) noexcept
    {
        assert(value <= 192);
        m_lo = (m_lo & ~(0xFFu << 15)) | ((static_cast<uint32_t>(value) & 0xFFu) << 15);
    }
    constexpr void rel4(size_t value) noexcept
    {
        assert(value <= 256);
        m_lo = (m_lo & ~(0x1FFu << 23)) | ((static_cast<uint32_t>(value) & 0x1FFu) << 23);
    }
    constexpr void rel5(size_t value) noexcept
    {
        assert(value <= 320);
        m_hi = (m_hi & ~0x1FFu) | (static_cast<uint32_t>(value) & 0x1FFu);
    }
    constexpr void rel6(size_t value) noexcept
    {
        assert(value <= 384);
        m_hi = (m_hi & ~(0x1FFu << 9)) | ((static_cast<uint32_t>(value) & 0x1FFu) << 9);
    }
    constexpr void rel7(size_t value) noexcept
    {
        assert(value <= 448);
        m_hi = (m_hi & ~(0x1FFu << 18)) | ((static_cast<uint32_t>(value) & 0x1FFu) << 18);
    }
};
}
namespace kawaii::etc
{
using rank = ::kawaii_internal::etc::rank_T;
}
