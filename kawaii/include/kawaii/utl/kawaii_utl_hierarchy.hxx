// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_HIERARCHY_HXX
#define KAWAII_UTL_KAWAII_UTL_HIERARCHY_HXX
#include "kawaii/internal/kawaii_utl_hierarchy_base.hxx"
#include <cstddef>

namespace kawaii_internal::utl
{
// MARK: hierarchy_T
template <typename T, typename Keyed = void>
class hierarchy_T final : public hierarchy_detail::hierarchy_arena_T<
    hierarchy_detail::dynamic_slots_T<T, hierarchy_detail::is_keyed_v<Keyed> >,
    Keyed
>
{
public:
    using value_type = T;
    using size_type = std::size_t;
private:
    using base_type = hierarchy_detail::hierarchy_arena_T<
        hierarchy_detail::dynamic_slots_T<T, hierarchy_detail::is_keyed_v<Keyed> >,
        Keyed
    >;
public:
    constexpr hierarchy_T() noexcept = default;
    constexpr hierarchy_T(const hierarchy_T& other)
    {
        this->template clone_from_<false>(static_cast<const base_type&>(other));
    }
    constexpr hierarchy_T(hierarchy_T&& other) noexcept
    {
        this->steal_storage_(other);
    }
    constexpr ~hierarchy_T() = default;
public:
    constexpr auto operator=(const hierarchy_T& other) -> hierarchy_T&
    {
        if (this != &other)
        {
            hierarchy_T temp{ other };
            swap(temp);
        }
        return *this;
    }
    constexpr auto operator=(hierarchy_T&& other) noexcept -> hierarchy_T&
    {
        if (this != &other)
        {
            this->destroy_storage_();
            this->steal_storage_(other);
        }
        return *this;
    }
public:
    constexpr void swap(hierarchy_T& other) noexcept
    {
        this->swap_storage_(other);
    }
};

// MARK: swap
template <typename T, typename Keyed>
constexpr void swap(hierarchy_T<T, Keyed>& lhs, hierarchy_T<T, Keyed>& rhs) noexcept
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename T, typename Keyed = void>
using hierarchy = ::kawaii_internal::utl::hierarchy_T<T, Keyed>;
}

#endif
