// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_FIXED_MAP_HXX
#define KAWAII_UTL_KAWAII_UTL_FIXED_MAP_HXX
#include "kawaii/internal/kawaii_utl_fixed_tree_base.hxx"
#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
// MARK: fixed_map_T
template <typename Key, typename T, size_t Capacity, typename Compare = std::less<Key> >
class fixed_map_T final : private fixed_tree_detail::map_tree_T<Key, T, Capacity, Compare>
{
    using base_type = fixed_tree_detail::map_tree_T<Key, T, Capacity, Compare>;
    static_assert(Capacity > 0, "fixed_map capacity must be greater than 0");
    static_assert(
        std::destructible<Key> && std::destructible<T>,
        "fixed_map requires destructible key and mapped types"
    );
    static_assert(!std::is_const_v<Key>, "fixed_map requires a non-const key type");
    static_assert(!std::is_reference_v<Key> && !std::is_reference_v<T>, "fixed_map requires object types");
public:
    using key_type = Key;
    using mapped_type = T;
    using value_type = std::pair<const Key, T>;
    using size_type = typename base_type::size_type;
    using difference_type = typename base_type::difference_type;
    using key_compare = typename base_type::key_compare;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = typename base_type::iterator;
    using const_iterator = typename base_type::const_iterator;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    class value_compare
    {
        friend class fixed_map_T;
    private:
        Compare m_comp;
        explicit constexpr value_compare(const Compare& comp) : m_comp{ comp } {}
    public:
        constexpr bool operator()(const value_type& lhs, const value_type& rhs) const
        {
            return m_comp(lhs.first, rhs.first);
        }
    };
private:
    using node_type = typename base_type::node_type;
    static constexpr bool s_nothrowMove = std::is_nothrow_move_constructible_v<value_type>;
public:
    constexpr fixed_map_T() noexcept = default;
    explicit constexpr fixed_map_T(const Compare& comp) : base_type{ comp } {}
    template <std::input_iterator InputIt>
    constexpr fixed_map_T(InputIt first, InputIt last)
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
    constexpr fixed_map_T(InputIt first, InputIt last, const Compare& comp) : base_type{ comp }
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
    constexpr fixed_map_T(std::initializer_list<value_type> values) : fixed_map_T(values.begin(), values.end()) {}
    constexpr fixed_map_T(std::initializer_list<value_type> values, const Compare& comp) :
        fixed_map_T(values.begin(), values.end(), comp) {}
    constexpr fixed_map_T(const fixed_map_T& other)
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
    constexpr fixed_map_T(fixed_map_T&& other) noexcept (s_nothrowMove) : base_type{ other.m_comp }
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
    constexpr ~fixed_map_T()
    {
        if constexpr (!std::is_trivially_destructible_v<value_type>)
            this->clear_();
    }
public:
    constexpr fixed_map_T& operator=(const fixed_map_T& other)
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
    constexpr fixed_map_T& operator=(fixed_map_T&& other) noexcept (s_nothrowMove)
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
    constexpr value_compare value_comp() const { return value_compare{ this->m_comp }; }
public:
    constexpr void clear() noexcept { this->clear_(); }
    constexpr std::pair<iterator, bool> insert(const_reference value)
    {
        const auto result = this->insert_unique_(value.first, value);
        return { this->make_iterator_(result.first), result.second };
    }
    constexpr std::pair<iterator, bool> insert(value_type&& value)
    {
        const auto result = this->insert_unique_(value.first, std::move(value));
        return { this->make_iterator_(result.first), result.second };
    }
    template <std::input_iterator InputIt>
    constexpr void insert(InputIt first, InputIt last)
    {
        for (; first != last; ++first)
            insert(*first);
    }
    constexpr void insert(std::initializer_list<value_type> values) { insert(values.begin(), values.end()); }
    template <typename... Args>
    constexpr std::pair<iterator, bool> emplace(Args&&... args)
    {
        auto value = value_type(std::forward<Args>(args)...);
        return insert(std::move(value));
    }
    template <typename... Args>
    constexpr std::pair<iterator, bool> try_emplace(const key_type& key, Args&&... args)
    {
        return try_emplace_impl_(key, std::forward<Args>(args)...);
    }
    template <typename... Args>
    constexpr std::pair<iterator, bool> try_emplace(key_type&& key, Args&&... args)
    {
        return try_emplace_impl_(std::move(key), std::forward<Args>(args)...);
    }
    template <typename M>
    requires (std::is_assignable_v<mapped_type&, M&&>)
    constexpr std::pair<iterator, bool> insert_or_assign(const key_type& key, M&& obj)
    {
        return insert_or_assign_impl_(key, std::forward<M>(obj));
    }
    template <typename M>
    requires (std::is_assignable_v<mapped_type&, M&&>)
    constexpr std::pair<iterator, bool> insert_or_assign(key_type&& key, M&& obj)
    {
        return insert_or_assign_impl_(std::move(key), std::forward<M>(obj));
    }
    constexpr mapped_type& operator[](const key_type& key)
    requires (std::default_initializable<mapped_type>)
    {
        node_type* node = this->find_node_(key);
        if (node != nullptr)
            return node->slot.value.second;
        const auto result = this->insert_unique_(
            key,
            std::piecewise_construct,
            std::forward_as_tuple(key),
            std::tuple<>{}
        );
        return result.first->slot.value.second;
    }
    constexpr mapped_type& operator[](key_type&& key)
    requires (std::default_initializable<mapped_type>)
    {
        node_type* node = this->find_node_(key);
        if (node != nullptr)
            return node->slot.value.second;
        const auto result = this->insert_unique_(
            key,
            std::piecewise_construct,
            std::forward_as_tuple(std::move(key)),
            std::tuple<>{}
        );
        return result.first->slot.value.second;
    }
    constexpr mapped_type& at(const key_type& key)
    {
        node_type* node = this->find_node_(key);
        if (node == nullptr)
            throw std::out_of_range("fixed_map_T::at: key not found");
        return node->slot.value.second;
    }
    constexpr const mapped_type& at(const key_type& key) const
    {
        node_type* node = this->find_node_(key);
        if (node == nullptr)
            throw std::out_of_range("fixed_map_T::at: key not found");
        return node->slot.value.second;
    }
    constexpr iterator erase(const_iterator position)
    {
        node_type* node = this->node_of_(position);
        assert(node != nullptr && "fixed_map::erase: invalid position");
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
    constexpr void swap(fixed_map_T& other) noexcept (s_nothrowMove)
    {
        if (this == &other)
            return;
        fixed_map_T temp{ std::move(other) };
        other = std::move(*this);
        *this = std::move(temp);
    }
private:
    template <typename KeyArg, typename... Args>
    constexpr std::pair<iterator, bool> try_emplace_impl_(KeyArg&& key, Args&&... args)
    {
        node_type* node = this->find_node_(key);
        if (node != nullptr)
            return { this->make_iterator_(node), false };
        const auto result = this->insert_unique_(
            key,
            std::piecewise_construct,
            std::forward_as_tuple(std::forward<KeyArg>(key)),
            std::forward_as_tuple(std::forward<Args>(args)...)
        );
        return { this->make_iterator_(result.first), result.second };
    }
    template <typename KeyArg, typename M>
    constexpr std::pair<iterator, bool> insert_or_assign_impl_(KeyArg&& key, M&& obj)
    {
        node_type* node = this->find_node_(key);
        if (node != nullptr)
        {
            node->slot.value.second = std::forward<M>(obj);
            return { this->make_iterator_(node), false };
        }
        const auto result = this->insert_unique_(
            key,
            std::piecewise_construct,
            std::forward_as_tuple(std::forward<KeyArg>(key)),
            std::forward_as_tuple(std::forward<M>(obj))
        );
        return { this->make_iterator_(result.first), result.second };
    }
    constexpr void move_from_(fixed_map_T& other)
    {
        for (iterator it = other.begin(); it != other.end(); ++it)
            insert(std::move(*it));
        other.clear();
    }
};

template <typename Key, typename T, size_t Capacity, typename Compare>
constexpr bool operator==(
    const fixed_map_T<Key, T, Capacity, Compare>& lhs,
    const fixed_map_T<Key, T, Capacity, Compare>& rhs
)
{
    if (lhs.size() != rhs.size())
        return false;
    return std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

template <typename Key, typename T, size_t Capacity, typename Compare>
requires (requires (const std::pair<const Key, T>& a, const std::pair<const Key, T>& b) { a <=> b; })
constexpr auto operator<=>(
    const fixed_map_T<Key, T, Capacity, Compare>& lhs,
    const fixed_map_T<Key, T, Capacity, Compare>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename Key, typename T, size_t Capacity, typename Compare>
constexpr void swap(
    fixed_map_T<Key, T, Capacity, Compare>& lhs,
    fixed_map_T<Key, T, Capacity, Compare>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename Key, typename T, size_t Capacity, typename Compare = std::less<Key> >
using fixed_map = ::kawaii_internal::utl::fixed_map_T<Key, T, Capacity, Compare>;
}

#endif
