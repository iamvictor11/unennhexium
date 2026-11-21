// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_INTRUSIVE_UNORDERED_MULTISET_HXX
#define KAWAII_UTL_KAWAII_UTL_INTRUSIVE_UNORDERED_MULTISET_HXX
#include "kawaii/internal/kawaii_utl_intrusive_unordered_base.hxx"
#include <functional>
#include <utility>

namespace kawaii_internal::utl
{
// MARK: intrusive_unordered_multiset_T
template <
    typename T,
    typename Hash = std::hash<T>,
    typename KeyEqual = std::equal_to<T>,
    typename Node = intrusive_unordered_set_node_T
>
class intrusive_unordered_multiset_T final :
    public intrusive_unordered_detail::multiset_base_T<T, Hash, KeyEqual, Node>
{
    using base_type = intrusive_unordered_detail::multiset_base_T<T, Hash, KeyEqual, Node>;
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
    constexpr intrusive_unordered_multiset_T() = default;
    intrusive_unordered_multiset_T(const intrusive_unordered_multiset_T&) = delete;
    intrusive_unordered_multiset_T(intrusive_unordered_multiset_T&&) = delete;
    intrusive_unordered_multiset_T& operator=(const intrusive_unordered_multiset_T&) = delete;
    intrusive_unordered_multiset_T& operator=(intrusive_unordered_multiset_T&&) = delete;
    constexpr ~intrusive_unordered_multiset_T() = default;
public:
    constexpr iterator insert(reference value)
    {
        return this->insert_multi_(value);
    }
};

template <typename T, typename Hash, typename KeyEqual, typename Node>
constexpr bool operator==(
    const intrusive_unordered_multiset_T<T, Hash, KeyEqual, Node>& lhs,
    const intrusive_unordered_multiset_T<T, Hash, KeyEqual, Node>& rhs
)
{
    return lhs.equals(rhs);
}

template <typename T, typename Hash, typename KeyEqual, typename Node>
constexpr void swap(
    intrusive_unordered_multiset_T<T, Hash, KeyEqual, Node>& lhs,
    intrusive_unordered_multiset_T<T, Hash, KeyEqual, Node>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
using intrusive_unordered_multiset_node = ::kawaii_internal::utl::iintrusive_unordered_multiset_node_T;
template <
    typename T,
    typename Hash = std::hash<T>,
    typename KeyEqual = std::equal_to<T>,
    typename Node = ::kawaii_internal::utl::intrusive_unordered_set_node_T
>
using intrusive_unordered_multiset =
    ::kawaii_internal::utl::intrusive_unordered_multiset_T<T, Hash, KeyEqual, Node>;
}

#endif
