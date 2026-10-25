// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <functional>
#include <utility>

#include "kawaii/internal/utl/kawaii_utl_intrusive_unordered_base.hxx"

namespace kawaii_internal::utl
{
// MARK: intrusive_unordered_multimap_t
template <
    typename T,
    typename KeyOfValue,
    typename Hash = std::hash<intrusive_unordered_detail::key_of_value_key_t<KeyOfValue, T>>,
    typename KeyEqual = std::equal_to<intrusive_unordered_detail::key_of_value_key_t<KeyOfValue, T>>,
    typename Node = intrusive_unordered_map_node_t
>
class intrusive_unordered_multimap_t final :
    public intrusive_unordered_detail::multimap_base_t<T, KeyOfValue, Hash, KeyEqual, Node>
{
    using base_type = intrusive_unordered_detail::multimap_base_t<T, KeyOfValue, Hash, KeyEqual, Node>;
public:
    using key_type = typename base_type::key_type;
    using value_type = typename base_type::value_type;
    using size_type = typename base_type::size_type;
    using difference_type = typename base_type::difference_type;
    using hasher = typename base_type::hasher;
    using key_equal = typename base_type::key_equal;
    using reference = typename base_type::reference;
    using const_reference = typename base_type::const_reference;
    using pointer = typename base_type::pointer;
    using const_pointer = typename base_type::const_pointer;
    using node_type = typename base_type::node_type;
    using iterator = typename base_type::iterator;
    using const_iterator = typename base_type::const_iterator;
public:
    constexpr intrusive_unordered_multimap_t() = default;
    intrusive_unordered_multimap_t(const intrusive_unordered_multimap_t&) = delete;
    intrusive_unordered_multimap_t(intrusive_unordered_multimap_t&&) = delete;
    intrusive_unordered_multimap_t& operator=(const intrusive_unordered_multimap_t&) = delete;
    intrusive_unordered_multimap_t& operator=(intrusive_unordered_multimap_t&&) = delete;
    constexpr ~intrusive_unordered_multimap_t() = default;
public:
    constexpr iterator insert(reference value)
    {
        return this->insert_multi_(value);
    }
};

template <typename T, typename KeyOfValue, typename Hash, typename KeyEqual, typename Node>
constexpr bool operator==(
    const intrusive_unordered_multimap_t<T, KeyOfValue, Hash, KeyEqual, Node>& lhs,
    const intrusive_unordered_multimap_t<T, KeyOfValue, Hash, KeyEqual, Node>& rhs
)
{
    return lhs.equals(rhs);
}

template <typename T, typename KeyOfValue, typename Hash, typename KeyEqual, typename Node>
constexpr void swap(
    intrusive_unordered_multimap_t<T, KeyOfValue, Hash, KeyEqual, Node>& lhs,
    intrusive_unordered_multimap_t<T, KeyOfValue, Hash, KeyEqual, Node>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
using intrusive_unordered_multimap_node = ::kawaii_internal::utl::intrusive_unordered_multimap_node_t;
template <
    typename T,
    typename KeyOfValue,
    typename Hash = std::hash<
        ::kawaii_internal::utl::intrusive_unordered_detail::key_of_value_key_t<KeyOfValue, T>
    >,
    typename KeyEqual = std::equal_to<
        ::kawaii_internal::utl::intrusive_unordered_detail::key_of_value_key_t<KeyOfValue, T>
    >,
    typename Node = ::kawaii_internal::utl::intrusive_unordered_map_node_t
>
using intrusive_unordered_multimap =
    ::kawaii_internal::utl::intrusive_unordered_multimap_t<T, KeyOfValue, Hash, KeyEqual, Node>;
}
