// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_CELL_HXX
#define UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_CELL_HXX
#include <cassert>
#include <cstddef>

namespace unennhexium_internal_db
{
// MARK: null / cell
// Projection result of select: cell<T> views one column of a row; a missing row (left join) is empty.
// An empty cell is represented by udb::null.
struct null_type final {};
inline constexpr null_type null {};
template <typename T>
class cell final
{
public:
    using value_type = T;
public:
    constexpr cell() noexcept = default;
    constexpr cell(null_type) noexcept {}
    constexpr cell(const T* value) noexcept :
        m_value{ value } {}
    constexpr cell& operator=(null_type) noexcept
    {
        m_value = nullptr;
        return *this;
    }
    constexpr cell& operator=(const T* value) noexcept
    {
        m_value = value;
        return *this;
    }
public:
    [[nodiscard]]
    constexpr bool has_value() const noexcept
    {
        return m_value != nullptr;
    }
    [[nodiscard]]
    constexpr explicit operator bool() const noexcept
    {
        return m_value != nullptr;
    }
    [[nodiscard]]
    constexpr const T& value() const noexcept
    {
        assert(m_value != nullptr);
        return *m_value;
    }
    [[nodiscard]]
    constexpr const T& operator*() const noexcept
    {
        return value();
    }
    [[nodiscard]]
    constexpr const T* operator->() const noexcept
    {
        return m_value;
    }
    [[nodiscard]]
    constexpr const T* get() const noexcept
    {
        return m_value;
    }
    [[nodiscard]]
    constexpr bool operator==(null_type) const noexcept
    {
        return m_value == nullptr;
    }
    [[nodiscard]]
    constexpr bool operator!=(null_type) const noexcept
    {
        return m_value != nullptr;
    }
private:
    const T* m_value { nullptr };
};
}
namespace unennhexium::db
{
using ::unennhexium_internal_db::null_type;
using ::unennhexium_internal_db::null;
using ::unennhexium_internal_db::cell;
}

#endif
