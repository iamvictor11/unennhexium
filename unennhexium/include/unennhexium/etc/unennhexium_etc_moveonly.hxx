// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_MOVEONLY_HXX
#define UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_MOVEONLY_HXX
#include <type_traits>
#include <utility>

namespace unennhexium_internal_raii
{
template <typename Fields, typename Deleter>
class moveonly_T
{
protected:
    Fields m_fields {};
    [[no_unique_address]] Deleter m_deleter {};
public:
    constexpr moveonly_T() noexcept = default;
    explicit moveonly_T(Fields fields, Deleter deleter = {}) noexcept :
        m_fields{ std::move(fields) }, m_deleter{ std::move(deleter) } {}
    moveonly_T(const moveonly_T&) = delete;
    moveonly_T& operator=(const moveonly_T&) = delete;
    moveonly_T(moveonly_T&& other) noexcept :
        m_fields{ std::exchange(other.m_fields, Fields{}) },
        m_deleter{ std::move(other.m_deleter) } {}
    moveonly_T& operator=(moveonly_T&& other) noexcept
    {
        if (this != &other)
        {
            m_deleter(m_fields);
            m_fields = std::exchange(other.m_fields, Fields{});
            m_deleter = std::move(other.m_deleter);
        }
        return *this;
    }
    ~moveonly_T() noexcept { m_deleter(m_fields); }
public:
    Fields& fields() noexcept { return m_fields; }
    const Fields& fields() const noexcept { return m_fields; }
};
}
namespace unennhexium::raii
{
template <typename Fields, typename Deleter>
using moveonly = ::unennhexium_internal_raii::moveonly_T<Fields, Deleter>;
}

#endif
