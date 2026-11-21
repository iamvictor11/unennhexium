// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_FIXED_MULTISET_HXX
#define KAWAII_UTL_KAWAII_UTL_FIXED_MULTISET_HXX
#include "kawaii/internal/kawaii_utl_fixed_tree_base.hxx"
#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
// MARK: fixed_multiset_T
template <typename T, size_t Capacity, typename Compare = std::less<T> >
class fixed_multiset_T final : private fixed_tree_detail::multiset_tree_T<T, Capacity, Compare>
{
    using base_type = fixed_tree_detail::multiset_tree_T<T, Capacity, Compare>;
    static_assert(Capacity > 0, "fixed_multiset capacity must be greater than 0");
    static_assert(std::destructible<T>, "fixed_multiset requires a destructible element type");
    static_assert(!std::is_const_v<T>, "fixed_multiset requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "fixed_multiset requires an object type");
public:
    using key_type = typename base_type::key_type;
    using value_type = typename base_type::value_type;
    using size_type = typename base_type::size_type;
    using difference_type = typename base_type::difference_type;
    using key_compare = typename base_type::key_compare;
    using value_compare = Compare;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = typename base_type::iterator;
    using const_iterator = typename base_type::const_iterator;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
private:
    using node_type = typename base_type::node_type;
    static constexpr bool s_nothrowMove = std::is_nothrow_move_constructible_v<value_type>;
public:
    constexpr fixed_multiset_T() noexcept = default;
    explicit constexpr fixed_multiset_T(const Compare& comp) : base_type{ comp } {}
    template <std::input_iterator InputIt>
    constexpr fixed_multiset_T(InputIt first, InputIt last)
    {
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    template <std::input_iterator InputIt>
    constexpr fixed_multiset_T(InputIt first, InputIt last, const Compare& comp) : base_type{ comp }
    {
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    constexpr fixed_multiset_T(std::initializer_list<value_type> values) : fixed_multiset_T(values.begin(), values.end()) {}
    constexpr fixed_multiset_T(std::initializer_list<value_type> values, const Compare& comp) :
        fixed_multiset_T(values.begin(), values.end(), comp) {}
    constexpr fixed_multiset_T(const fixed_multiset_T& other)
    requires (std::copy_constructible<value_type>) : base_type{ other.m_comp }
    {
        try
        {
            insert(other.begin(), other.end());
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    constexpr fixed_multiset_T(fixed_multiset_T&& other) noexcept (s_nothrowMove) : base_type{ other.m_comp }
    {
        if constexpr (!s_nothrowMove)
        {
            try
            {
                move_from_(other);
            }
            catch (...)
            {
                this->clear_();
                throw;
            }
        }
        else
        {
            move_from_(other);
        }
    }
    constexpr ~fixed_multiset_T()
    {
        if constexpr (!std::is_trivially_destructible_v<value_type>)
            this->clear_();
    }
public:
    constexpr fixed_multiset_T& operator=(const fixed_multiset_T& other)
    requires (std::copy_constructible<value_type>)
    {
        if (this != &other)
        {
            this->clear_();
            this->m_comp = other.m_comp;
            try
            {
                insert(other.begin(), other.end());
            }
            catch (...)
            {
                this->clear_();
                throw;
            }
        }
        return *this;
    }
    constexpr fixed_multiset_T& operator=(fixed_multiset_T&& other) noexcept (s_nothrowMove)
    {
        if (this != &other)
        {
            this->clear_();
            this->m_comp = other.m_comp;
            if constexpr (!s_nothrowMove)
            {
                try
                {
                    move_from_(other);
                }
                catch (...)
                {
                    this->clear_();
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
    constexpr iterator begin() noexcept { return this->begin_(); }
    constexpr const_iterator begin() const noexcept { return this->begin_(); }
    constexpr const_iterator cbegin() const noexcept { return this->begin_(); }
    constexpr iterator end() noexcept { return this->end_(); }
    constexpr const_iterator end() const noexcept { return this->end_(); }
    constexpr const_iterator cend() const noexcept { return this->end_(); }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator{ end() }; }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{ end() }; }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator{ cend() }; }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator{ cbegin() }; }
public:
    constexpr bool empty() const noexcept { return this->m_size == 0; }
    constexpr size_type size() const noexcept { return this->m_size; }
    constexpr size_type capacity() const noexcept { return Capacity; }
    constexpr size_type max_size() const noexcept { return Capacity; }
    constexpr key_compare key_comp() const { return this->m_comp; }
    constexpr value_compare value_comp() const { return this->m_comp; }
public:
    constexpr void clear() noexcept { this->clear_(); }
    constexpr iterator insert(const_reference value) { return this->make_iterator_(this->insert_multi_(value, value)); }
    constexpr iterator insert(value_type&& value)
    {
        return this->make_iterator_(this->insert_multi_(value, std::move(value)));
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
    constexpr iterator erase(const_iterator position)
    {
        node_type* node = this->node_of_(position);
        assert(node != nullptr && "fixed_multiset::erase: invalid position");
        node_type* next = fixed_tree_detail::successor_node_(node);
        this->erase_(node);
        return this->make_iterator_(next);
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        node_type* stop = this->node_of_(last);
        node_type* node = this->node_of_(first);
        while (node != stop)
        {
            node_type* next = fixed_tree_detail::successor_node_(node);
            this->erase_(node);
            node = next;
        }
        return this->make_iterator_(stop);
    }
    constexpr size_type erase(const key_type& key) { return this->erase_key_(key); }
public:
    constexpr iterator find(const key_type& key) { return this->make_iterator_(this->find_node_(key)); }
    constexpr const_iterator find(const key_type& key) const { return this->make_iterator_(this->find_node_(key)); }
    constexpr bool contains(const key_type& key) const { return this->find_node_(key) != nullptr; }
    constexpr size_type count(const key_type& key) const { return this->count_key_(key); }
    constexpr iterator lower_bound(const key_type& key) { return this->make_iterator_(this->lower_bound_node_(key)); }
    constexpr const_iterator lower_bound(const key_type& key) const
    {
        return this->make_iterator_(this->lower_bound_node_(key));
    }
    constexpr iterator upper_bound(const key_type& key) { return this->make_iterator_(this->upper_bound_node_(key)); }
    constexpr const_iterator upper_bound(const key_type& key) const
    {
        return this->make_iterator_(this->upper_bound_node_(key));
    }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key)
    {
        return
        {
            this->make_iterator_(this->lower_bound_node_(key)),
            this->make_iterator_(this->upper_bound_node_(key))
        };
    }
    constexpr std::pair<const_iterator, const_iterator> equal_range(const key_type& key) const
    {
        return
        {
            this->make_iterator_(this->lower_bound_node_(key)),
            this->make_iterator_(this->upper_bound_node_(key))
        };
    }
public:
    constexpr void swap(fixed_multiset_T& other) noexcept (s_nothrowMove)
    {
        if (this == &other)
            return;
        fixed_multiset_T temp{ std::move(other) };
        other = std::move(*this);
        *this = std::move(temp);
    }
private:
    constexpr void move_from_(fixed_multiset_T& other)
    {
        for (iterator it = other.begin(); it != other.end(); ++it)
            insert(std::move(*it));
        other.clear();
    }
};

template <typename T, size_t Capacity, typename Compare>
constexpr bool operator==(
    const fixed_multiset_T<T, Capacity, Compare>& lhs,
    const fixed_multiset_T<T, Capacity, Compare>& rhs
)
{
    if (lhs.size() != rhs.size())
        return false;
    return std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

template <typename T, size_t Capacity, typename Compare>
requires (requires (const T& a, const T& b) { a <=> b; })
constexpr auto operator<=>(
    const fixed_multiset_T<T, Capacity, Compare>& lhs,
    const fixed_multiset_T<T, Capacity, Compare>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, size_t Capacity, typename Compare>
constexpr void swap(fixed_multiset_T<T, Capacity, Compare>& lhs, fixed_multiset_T<T, Capacity, Compare>& rhs)
noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename T, size_t Capacity, typename Compare = std::less<T> >
using fixed_multiset = ::kawaii_internal::utl::fixed_multiset_T<T, Capacity, Compare>;
}

#endif
