// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <algorithm>
#include <compare>
#include <functional>
#include <memory>
#include <utility>

#include "kawaii/internal/utl/kawaii_utl_intrusive_tree_base.hxx"

namespace kawaii_internal::utl
{
// MARK: intrusive_multiset_t
template <typename T, typename Compare = std::less<T>, typename Node = intrusive_set_node_t>
class intrusive_multiset_t final : public intrusive_set_detail::set_base_t<T, Compare, Node>
{
    using base_type = intrusive_set_detail::set_base_t<T, Compare, Node>;
public:
    using key_type = typename base_type::key_type;
    using value_type = typename base_type::value_type;
    using size_type = typename base_type::size_type;
    using difference_type = typename base_type::difference_type;
    using key_compare = typename base_type::key_compare;
    using value_compare = typename base_type::value_compare;
    using reference = typename base_type::reference;
    using const_reference = typename base_type::const_reference;
    using pointer = typename base_type::pointer;
    using const_pointer = typename base_type::const_pointer;
    using node_type = typename base_type::node_type;
    using iterator = typename base_type::iterator;
    using const_iterator = typename base_type::const_iterator;
    using reverse_iterator = typename base_type::reverse_iterator;
    using const_reverse_iterator = typename base_type::const_reverse_iterator;
public:
    constexpr intrusive_multiset_t() noexcept = default;
    explicit constexpr intrusive_multiset_t(const Compare& comp) : base_type{ comp } {}
    intrusive_multiset_t(const intrusive_multiset_t&) = delete;
    intrusive_multiset_t(intrusive_multiset_t&&) = delete;
    intrusive_multiset_t& operator=(const intrusive_multiset_t&) = delete;
    intrusive_multiset_t& operator=(intrusive_multiset_t&&) = delete;
    constexpr ~intrusive_multiset_t() = default;
public:
    constexpr iterator insert(reference value)
    {
        return this->make_iterator_(this->insert_node_multi_(value));
    }
};

template <typename T, typename Compare, typename Node>
constexpr bool operator==(
    const intrusive_multiset_t<T, Compare, Node>& lhs,
    const intrusive_multiset_t<T, Compare, Node>& rhs
) noexcept
{
    if (lhs.size() != rhs.size())
        return false;
    auto lit = lhs.begin();
    auto rit = rhs.begin();
    while (lit != lhs.end())
    {
        if (std::addressof(*lit) != std::addressof(*rit))
            return false;
        ++lit;
        ++rit;
    }
    return true;
}

template <typename T, typename Compare, typename Node>
requires (requires (const T& a, const T& b) { a <=> b; })
constexpr auto operator<=>(
    const intrusive_multiset_t<T, Compare, Node>& lhs,
    const intrusive_multiset_t<T, Compare, Node>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, typename Compare, typename Node>
constexpr void swap(
    intrusive_multiset_t<T, Compare, Node>& lhs,
    intrusive_multiset_t<T, Compare, Node>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
using intrusive_multiset_node = ::kawaii_internal::utl::intrusive_multiset_node_t;
template <typename T, typename Compare = std::less<T>, typename Node = ::kawaii_internal::utl::intrusive_set_node_t>
using intrusive_multiset = ::kawaii_internal::utl::intrusive_multiset_t<T, Compare, Node>;
}
