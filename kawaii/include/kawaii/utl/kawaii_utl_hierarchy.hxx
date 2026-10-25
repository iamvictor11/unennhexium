// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>

#include "kawaii/internal/utl/kawaii_utl_hierarchy_base.hxx"

namespace kawaii_internal::utl
{
// MARK: hierarchy_t
template <typename T, typename Keyed = void>
class hierarchy_t final : public hierarchy_detail::hierarchy_arena_t<
    hierarchy_detail::dynamic_slots_t<T, hierarchy_detail::is_keyed_v<Keyed> >,
    Keyed
>
{
public:
    using value_type = T;
    using size_type = std::size_t;
private:
    using base_type = hierarchy_detail::hierarchy_arena_t<
        hierarchy_detail::dynamic_slots_t<T, hierarchy_detail::is_keyed_v<Keyed> >,
        Keyed
    >;
public:
    constexpr hierarchy_t() noexcept = default;
    constexpr hierarchy_t(const hierarchy_t& other)
    {
        this->template clone_from_<false>(static_cast<const base_type&>(other));
    }
    constexpr hierarchy_t(hierarchy_t&& other) noexcept
    {
        this->steal_storage_(other);
    }
    constexpr ~hierarchy_t() = default;
public:
    constexpr auto operator=(const hierarchy_t& other) -> hierarchy_t&
    {
        if (this != &other)
        {
            hierarchy_t temp{ other };
            swap(temp);
        }
        return *this;
    }
    constexpr auto operator=(hierarchy_t&& other) noexcept -> hierarchy_t&
    {
        if (this != &other)
        {
            this->destroy_storage_();
            this->steal_storage_(other);
        }
        return *this;
    }
public:
    constexpr void swap(hierarchy_t& other) noexcept
    {
        this->swap_storage_(other);
    }
};

// MARK: swap
template <typename T, typename Keyed>
constexpr void swap(hierarchy_t<T, Keyed>& lhs, hierarchy_t<T, Keyed>& rhs) noexcept
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename T, typename Keyed = void>
using hierarchy = ::kawaii_internal::utl::hierarchy_t<T, Keyed>;
}
