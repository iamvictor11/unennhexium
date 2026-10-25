// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>
#include <type_traits>
#include <utility>

#include "kawaii/internal/utl/kawaii_utl_hierarchy_base.hxx"

namespace kawaii_internal::utl
{
// MARK: fixed_hierarchy_t
template <typename T, std::size_t Capacity, typename Keyed = void>
class fixed_hierarchy_t final : public hierarchy_detail::hierarchy_arena_t<
    hierarchy_detail::fixed_slots_t<T, Capacity + 1, hierarchy_detail::is_keyed_v<Keyed> >,
    Keyed
>
{
    static_assert(Capacity >= 1, "fixed_hierarchy_t requires at least one usable node");
    static_assert(Capacity < 0xFFFF'FFFFu, "fixed_hierarchy_t capacity exceeds the slot index range");
public:
    using value_type = T;
    using size_type = std::size_t;
private:
    using base_type = hierarchy_detail::hierarchy_arena_t<
        hierarchy_detail::fixed_slots_t<T, Capacity + 1, hierarchy_detail::is_keyed_v<Keyed> >,
        Keyed
    >;
public:
    constexpr fixed_hierarchy_t() noexcept = default;
    constexpr fixed_hierarchy_t(const fixed_hierarchy_t& other)
    {
        this->template clone_from_<false>(static_cast<const base_type&>(other));
    }
    constexpr fixed_hierarchy_t(fixed_hierarchy_t&& other)
    noexcept (std::is_nothrow_move_constructible_v<value_type>)
    {
        this->move_inline_slots_(static_cast<base_type&>(other));
        other.clear();
    }
    constexpr ~fixed_hierarchy_t() = default;
public:
    constexpr auto operator=(const fixed_hierarchy_t& other) -> fixed_hierarchy_t&
    {
        if (this != &other)
            this->template clone_from_<false>(static_cast<const base_type&>(other));
        return *this;
    }
    constexpr auto operator=(fixed_hierarchy_t&& other) noexcept (std::is_nothrow_move_constructible_v<value_type>) -> fixed_hierarchy_t&
    {
        if (this != &other)
        {
            this->clear();
            this->move_inline_slots_(static_cast<base_type&>(other));
            other.clear();
        }
        return *this;
    }
public:
    constexpr auto capacity() const noexcept -> size_type
    {
        return Capacity;
    }
    constexpr auto max_size() const noexcept -> size_type
    {
        return Capacity;
    }
public:
    constexpr void swap(fixed_hierarchy_t& other) noexcept (std::is_nothrow_move_constructible_v<value_type>)
    {
        if (this == &other)
            return;
        fixed_hierarchy_t temp{ std::move(*this) };
        *this = std::move(other);
        other = std::move(temp);
    }
};

// MARK: swap
template <typename T, std::size_t Capacity, typename Keyed>
constexpr void swap(fixed_hierarchy_t<T, Capacity, Keyed>& lhs, fixed_hierarchy_t<T, Capacity, Keyed>& rhs)
noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename T, std::size_t Capacity, typename Keyed = void>
using fixed_hierarchy = ::kawaii_internal::utl::fixed_hierarchy_t<T, Capacity, Keyed>;
}
