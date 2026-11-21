// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_INTRUSIVE_MULTIMAP_HXX
#define KAWAII_UTL_KAWAII_UTL_INTRUSIVE_MULTIMAP_HXX
#include "kawaii/internal/kawaii_utl_intrusive_tree_base.hxx"
#include <algorithm>
#include <compare>
#include <functional>
#include <memory>
#include <utility>

namespace kawaii_internal::utl
{
// MARK: intrusive_multimap_T
template <
    typename T,
    typename KeyOfValue,
    typename Compare = std::less<intrusive_map_detail::key_of_value_key_t<KeyOfValue, T>>,
    typename Node = intrusive_map_node_T
>
class intrusive_multimap_T final : public intrusive_map_detail::map_base_T<T, KeyOfValue, Compare, Node>
{
    using base_type = intrusive_map_detail::map_base_T<T, KeyOfValue, Compare, Node>;
public:
    using key_type = typename base_type::key_type;
    using value_type = typename base_type::value_type;
    using size_type = typename base_type::size_type;
    using difference_type = typename base_type::difference_type;
    using key_compare = typename base_type::key_compare;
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
    constexpr intrusive_multimap_T() noexcept = default;
    explicit constexpr intrusive_multimap_T(const Compare& comp) : base_type{ comp } {}
    intrusive_multimap_T(const intrusive_multimap_T&) = delete;
    intrusive_multimap_T(intrusive_multimap_T&&) = delete;
    intrusive_multimap_T& operator=(const intrusive_multimap_T&) = delete;
    intrusive_multimap_T& operator=(intrusive_multimap_T&&) = delete;
    constexpr ~intrusive_multimap_T() = default;
public:
    constexpr iterator insert(reference value)
    {
        return this->make_iterator_(this->insert_node_multi_(value));
    }
};

template <typename T, typename KeyOfValue, typename Compare, typename Node>
constexpr bool operator==(
    const intrusive_multimap_T<T, KeyOfValue, Compare, Node>& lhs,
    const intrusive_multimap_T<T, KeyOfValue, Compare, Node>& rhs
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

template <typename T, typename KeyOfValue, typename Compare, typename Node>
requires (requires (const T& a, const T& b) { a <=> b; })
constexpr auto operator<=>(
    const intrusive_multimap_T<T, KeyOfValue, Compare, Node>& lhs,
    const intrusive_multimap_T<T, KeyOfValue, Compare, Node>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, typename KeyOfValue, typename Compare, typename Node>
constexpr void swap(
    intrusive_multimap_T<T, KeyOfValue, Compare, Node>& lhs,
    intrusive_multimap_T<T, KeyOfValue, Compare, Node>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
using intrusive_multimap_node = ::kawaii_internal::utl::intrusive_multimap_node_t;
template <
    typename T,
    typename KeyOfValue,
    typename Compare = std::less<
        ::kawaii_internal::utl::intrusive_map_detail::key_of_value_key_t<KeyOfValue, T>
    >,
    typename Node = ::kawaii_internal::utl::intrusive_map_node_T
>
using intrusive_multimap = ::kawaii_internal::utl::intrusive_multimap_T<T, KeyOfValue, Compare, Node>;
}

#endif
