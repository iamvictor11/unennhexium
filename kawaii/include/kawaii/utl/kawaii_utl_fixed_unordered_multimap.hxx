// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <utility>

#include "kawaii/internal/utl/kawaii_utl_unordered_base.hxx"

namespace kawaii_internal::utl
{
// MARK: fixed_unordered_multimap_t
template <
    typename Key,
    typename T,
    size_t Capacity,
    typename Hash = std::hash<Key>,
    typename KeyEqual = std::equal_to<Key>
>
class fixed_unordered_multimap_t final : public unordered_detail::unordered_base_t<
    Key,
    std::pair<const Key, T>,
    unordered_detail::first_key_of,
    Capacity,
    Hash,
    KeyEqual,
    true
>
{
    using base_type = unordered_detail::unordered_base_t<
        Key,
        std::pair<const Key, T>,
        unordered_detail::first_key_of,
        Capacity,
        Hash,
        KeyEqual,
        true
    >;
    static_assert(Capacity > 0, "fixed_unordered_multimap_t capacity must be greater than 0");
    static_assert(
        std::destructible<Key> && std::destructible<T>,
        "fixed_unordered_multimap_t requires destructible key and mapped types"
    );
    static_assert(!std::is_const_v<Key>, "fixed_unordered_multimap_t requires a non-const key type");
    static_assert(
        !std::is_reference_v<Key> && !std::is_reference_v<T>,
        "fixed_unordered_multimap_t requires object types"
    );
public:
    using key_type = typename base_type::key_type;
    using mapped_type = T;
    using value_type = typename base_type::value_type;
    using size_type = typename base_type::size_type;
    using difference_type = typename base_type::difference_type;
    using hasher = typename base_type::hasher;
    using key_equal = typename base_type::key_equal;
    using reference = typename base_type::reference;
    using const_reference = typename base_type::const_reference;
    using pointer = typename base_type::pointer;
    using const_pointer = typename base_type::const_pointer;
    using iterator = typename base_type::iterator;
    using const_iterator = typename base_type::const_iterator;
private:
    static constexpr bool s_nothrowMove = std::is_nothrow_move_constructible_v<value_type>;
public:
    constexpr fixed_unordered_multimap_t() noexcept = default;
    template <std::input_iterator InputIt>
    constexpr fixed_unordered_multimap_t(InputIt first, InputIt last)
    {
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            this->release_all_();
            throw;
        }
    }
    constexpr fixed_unordered_multimap_t(std::initializer_list<value_type> values)
        : fixed_unordered_multimap_t(values.begin(), values.end()) {}
    constexpr fixed_unordered_multimap_t(const fixed_unordered_multimap_t& other)
    requires (std::copy_constructible<value_type>)
    {
        try
        {
            insert(other.begin(), other.end());
        }
        catch (...)
        {
            this->release_all_();
            throw;
        }
    }
    constexpr fixed_unordered_multimap_t(fixed_unordered_multimap_t&& other) noexcept (s_nothrowMove)
    {
        if constexpr (!s_nothrowMove)
        {
            try
            {
                move_from_(other);
            }
            catch (...)
            {
                this->release_all_();
                throw;
            }
        }
        else
        {
            move_from_(other);
        }
    }
    constexpr ~fixed_unordered_multimap_t()
    {
        if constexpr (!std::is_trivially_destructible_v<value_type>)
            this->release_all_();
    }
public:
    constexpr fixed_unordered_multimap_t& operator=(const fixed_unordered_multimap_t& other)
    requires (std::copy_constructible<value_type>)
    {
        if (this != &other)
        {
            this->clear();
            try
            {
                insert(other.begin(), other.end());
            }
            catch (...)
            {
                this->release_all_();
                throw;
            }
        }
        return *this;
    }
    constexpr fixed_unordered_multimap_t& operator=(fixed_unordered_multimap_t&& other) noexcept (s_nothrowMove)
    {
        if (this != &other)
        {
            this->clear();
            if constexpr (!s_nothrowMove)
            {
                try
                {
                    move_from_(other);
                }
                catch (...)
                {
                    this->release_all_();
                    throw;
                }
            }
            else
            {
                move_from_(other);
            }
        }
        return *this;
    }
public:
    constexpr iterator insert(const_reference value)
    {
        return this->insert_multi_(
            value.first,
            "fixed_unordered_multimap_t::insert: capacity exceeded",
            value
        );
    }
    constexpr iterator insert(value_type&& value)
    {
        return this->insert_multi_(
            value.first,
            "fixed_unordered_multimap_t::insert: capacity exceeded",
            std::move(value)
        );
    }
    template <std::input_iterator InputIt>
    constexpr void insert(InputIt first, InputIt last)
    {
        for (; first != last; ++first)
            insert(*first);
    }
    constexpr void insert(std::initializer_list<value_type> values) { insert(values.begin(), values.end()); }
    template <typename... Args>
    constexpr iterator emplace(Args&&... args)
    {
        auto value = value_type(std::forward<Args>(args)...);
        return insert(std::move(value));
    }
    constexpr void swap(fixed_unordered_multimap_t& other) noexcept (s_nothrowMove)
    {
        if (this == &other)
            return;
        fixed_unordered_multimap_t temp{ std::move(other) };
        other = std::move(*this);
        *this = std::move(temp);
    }
private:
    constexpr void move_from_(fixed_unordered_multimap_t& other)
    {
        for (iterator it = other.begin(); it != other.end(); ++it)
            insert(std::move(*it));
        other.clear();
    }
};

template <typename Key, typename T, size_t Capacity, typename Hash, typename KeyEqual>
constexpr bool operator==(
    const fixed_unordered_multimap_t<Key, T, Capacity, Hash, KeyEqual>& lhs,
    const fixed_unordered_multimap_t<Key, T, Capacity, Hash, KeyEqual>& rhs
)
{
    if (lhs.size() != rhs.size())
        return false;
    return std::is_permutation(lhs.begin(), lhs.end(), rhs.begin());
}

template <typename Key, typename T, size_t Capacity, typename Hash, typename KeyEqual>
constexpr void swap(
    fixed_unordered_multimap_t<Key, T, Capacity, Hash, KeyEqual>& lhs,
    fixed_unordered_multimap_t<Key, T, Capacity, Hash, KeyEqual>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <
    typename Key,
    typename T,
    size_t Capacity,
    typename Hash = std::hash<Key>,
    typename KeyEqual = std::equal_to<Key>
>
using fixed_unordered_multimap =
    ::kawaii_internal::utl::fixed_unordered_multimap_t<Key, T, Capacity, Hash, KeyEqual>;
}
