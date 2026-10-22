// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
// MARK: fixed_unordered_set_detail
namespace fixed_unordered_set_detail
{
template <typename T>
struct node_t
{
    node_t* next{ nullptr };
    union slot_t
    {
        T value;
        constexpr slot_t() {}
        constexpr ~slot_t() {}
    } slot;
};

template <typename T, size_t Capacity, bool Const>
class iterator_t final
{
public:
    using iterator_concept = std::forward_iterator_tag;
    using iterator_category = std::forward_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<Const, const T*, T*>;
    using reference = std::conditional_t<Const, const T&, T&>;
private:
    using node_type = node_t<T>;
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
    using bucket_pointer = std::conditional_t<Const, const node_type* const*, node_type* const*>;
private:
    node_pointer m_node{ nullptr };
    bucket_pointer m_buckets{ nullptr };
    size_t m_index{ 0 };
public:
    constexpr iterator_t() noexcept = default;
    explicit constexpr iterator_t(node_pointer node, bucket_pointer buckets, const size_t index) noexcept :
        m_node{ node }, m_buckets{ buckets }, m_index{ index } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr iterator_t(const iterator_t<T, Capacity, OtherConst>& other) noexcept :
        m_node{ other.node() }, m_buckets{ other.buckets() }, m_index{ other.index() } {}
public:
    constexpr reference operator*() const noexcept { return m_node->slot.value; }
    constexpr pointer operator->() const noexcept { return std::addressof(m_node->slot.value); }
    constexpr iterator_t& operator++() noexcept
    {
        m_node = m_node->next;
        while (m_node == nullptr && m_index + 1 < Capacity)
        {
            ++m_index;
            m_node = m_buckets[m_index];
        }
        if (m_node == nullptr)
            m_index = Capacity;
        return *this;
    }
    constexpr iterator_t operator++(int) noexcept
    {
        iterator_t temp = *this;
        ++(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
    constexpr bucket_pointer buckets() const noexcept { return m_buckets; }
    constexpr size_t index() const noexcept { return m_index; }
};

template <typename T, size_t Capacity, bool LhsConst, bool RhsConst>
constexpr bool operator==(
    const iterator_t<T, Capacity, LhsConst>& lhs,
    const iterator_t<T, Capacity, RhsConst>& rhs
) noexcept
{
    return lhs.node() == rhs.node();
}
}

// MARK: fixed_unordered_set_t
template <typename T, size_t Capacity, typename Hash = std::hash<T>, typename KeyEqual = std::equal_to<T> >
class fixed_unordered_set_t final
{
    static_assert(Capacity > 0, "fixed_unordered_set_t capacity must be greater than 0");
    static_assert(std::destructible<T>, "fixed_unordered_set_t requires a destructible element type");
    static_assert(!std::is_const_v<T>, "fixed_unordered_set_t requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "fixed_unordered_set_t requires an object type");
public:
    using key_type = T;
    using value_type = T;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using hasher = Hash;
    using key_equal = KeyEqual;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = fixed_unordered_set_detail::iterator_t<value_type, Capacity, false>;
    using const_iterator = fixed_unordered_set_detail::iterator_t<value_type, Capacity, true>;
private:
    using node_type = fixed_unordered_set_detail::node_t<value_type>;
    static constexpr bool s_trivialDtor = std::is_trivially_destructible_v<value_type>;
    static constexpr bool s_nothrowMove = std::is_nothrow_move_constructible_v<value_type>;
private:
    node_type m_nodes[Capacity];
    node_type* m_buckets[Capacity]{};
    node_type* m_free{ nullptr };
    size_type m_size{ 0 };
    [[no_unique_address]] hasher m_hash{};
    [[no_unique_address]] key_equal m_eq{};
public:
    constexpr fixed_unordered_set_t() noexcept { init_(); }
    template <std::input_iterator InputIt>
    constexpr fixed_unordered_set_t(InputIt first, InputIt last)
    {
        init_();
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            release_all_();
            throw;
        }
    }
    constexpr fixed_unordered_set_t(std::initializer_list<value_type> values)
        : fixed_unordered_set_t(values.begin(), values.end()) {}
    constexpr fixed_unordered_set_t(const fixed_unordered_set_t& other)
    requires (std::copy_constructible<value_type>)
    {
        init_();
        try
        {
            insert(other.begin(), other.end());
        }
        catch (...)
        {
            release_all_();
            throw;
        }
    }
    constexpr fixed_unordered_set_t(fixed_unordered_set_t&& other) noexcept (s_nothrowMove)
    {
        init_();
        if constexpr (!s_nothrowMove)
        {
            try
            {
                move_from_(other);
            }
            catch (...)
            {
                release_all_();
                throw;
            }
        }
        else
        {
            move_from_(other);
        }
    }
    constexpr ~fixed_unordered_set_t()
    {
        if constexpr (!s_trivialDtor)
            release_all_();
    }
public:
    constexpr fixed_unordered_set_t& operator=(const fixed_unordered_set_t& other)
    requires (std::copy_constructible<value_type>)
    {
        if (this != &other)
        {
            clear();
            try
            {
                insert(other.begin(), other.end());
            }
            catch (...)
            {
                release_all_();
                throw;
            }
        }
        return *this;
    }
    constexpr fixed_unordered_set_t& operator=(fixed_unordered_set_t&& other) noexcept (s_nothrowMove)
    {
        if (this != &other)
        {
            clear();
            if constexpr (!s_nothrowMove)
            {
                try
                {
                    move_from_(other);
                }
                catch (...)
                {
                    release_all_();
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
    constexpr iterator begin() noexcept
    {
        for (size_type i = 0; i < Capacity; ++i)
        {
            if (m_buckets[i] != nullptr)
                return iterator{ m_buckets[i], m_buckets, i };
        }
        return end();
    }
    constexpr const_iterator begin() const noexcept
    {
        for (size_type i = 0; i < Capacity; ++i)
        {
            if (m_buckets[i] != nullptr)
                return const_iterator{ m_buckets[i], m_buckets, i };
        }
        return end();
    }
    constexpr const_iterator cbegin() const noexcept { return begin(); }
    constexpr iterator end() noexcept { return iterator{ nullptr, m_buckets, Capacity }; }
    constexpr const_iterator end() const noexcept { return const_iterator{ nullptr, m_buckets, Capacity }; }
    constexpr const_iterator cend() const noexcept { return end(); }
public:
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr size_type size() const noexcept { return m_size; }
    constexpr size_type capacity() const noexcept { return Capacity; }
    constexpr size_type max_size() const noexcept { return Capacity; }
public:
    constexpr void clear() noexcept { release_all_(); }
    constexpr std::pair<iterator, bool> insert(const_reference value)
    {
        const size_type index = bucket_of_(value);
        node_type* node = find_in_bucket_(index, value);
        if (node != nullptr)
            return { iterator{ node, m_buckets, index }, false };
        assert(m_size < Capacity && "fixed_unordered_set_t::insert: capacity exceeded");
        return { iterator{ create_node_(index, value), m_buckets, index }, true };
    }
    constexpr std::pair<iterator, bool> insert(value_type&& value)
    {
        const size_type index = bucket_of_(value);
        node_type* node = find_in_bucket_(index, value);
        if (node != nullptr)
            return { iterator{ node, m_buckets, index }, false };
        assert(m_size < Capacity && "fixed_unordered_set_t::insert: capacity exceeded");
        return { iterator{ create_node_(index, std::move(value)), m_buckets, index }, true };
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
    constexpr iterator erase(const_iterator position)
    {
        node_type* target = node_of_(position);
        assert(target != nullptr && "fixed_unordered_set_t::erase: invalid position");
        const size_type index = position.index();
        node_type* previous = nullptr;
        node_type* node = m_buckets[index];
        while (node != nullptr && node != target)
        {
            previous = node;
            node = node->next;
        }
        assert(node == target && "fixed_unordered_set_t::erase: iterator does not belong to this container");
        iterator result = iterator{ node, m_buckets, index };
        ++result;
        if (previous == nullptr)
            m_buckets[index] = node->next;
        else
            previous->next = node->next;
        node->next = nullptr;
        destroy_value_(node);
        give_node_(node);
        --m_size;
        return result;
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        iterator it = iterator{ node_of_(first), m_buckets, first.index() };
        const iterator stop = iterator{ node_of_(last), m_buckets, last.index() };
        while (it != stop)
            it = erase(it);
        return it;
    }
    constexpr size_type erase(const key_type& key)
    {
        const iterator position = find(key);
        if (position == end())
            return 0;
        erase(position);
        return 1;
    }
    constexpr void swap(fixed_unordered_set_t& other) noexcept (s_nothrowMove)
    {
        if (this == &other)
            return;
        fixed_unordered_set_t temp{ std::move(other) };
        other = std::move(*this);
        *this = std::move(temp);
    }
public:
    constexpr iterator find(const key_type& key)
    {
        const size_type index = bucket_of_(key);
        node_type* node = find_in_bucket_(index, key);
        if (node == nullptr)
            return end();
        return iterator{ node, m_buckets, index };
    }
    constexpr const_iterator find(const key_type& key) const
    {
        const size_type index = bucket_of_(key);
        node_type* node = find_in_bucket_(index, key);
        if (node == nullptr)
            return end();
        return const_iterator{ node, m_buckets, index };
    }
    constexpr bool contains(const key_type& key) const { return find(key) != end(); }
    constexpr size_type count(const key_type& key) const { return find(key) != end() ? 1 : 0; }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key)
    {
        iterator first = find(key);
        if (first == end())
            return { first, first };
        iterator last = first;
        ++last;
        return { first, last };
    }
    constexpr std::pair<const_iterator, const_iterator> equal_range(const key_type& key) const
    {
        const_iterator first = find(key);
        if (first == end())
            return { first, first };
        const_iterator last = first;
        ++last;
        return { first, last };
    }
public:
    constexpr size_type bucket_count() const noexcept { return Capacity; }
    constexpr size_type bucket(const key_type& key) const { return bucket_of_(key); }
    constexpr float load_factor() const noexcept
    {
        return static_cast<float>(m_size) / static_cast<float>(Capacity);
    }
    constexpr float max_load_factor() const noexcept { return 1.0f; }
    constexpr hasher hash_function() const { return m_hash; }
    constexpr key_equal key_eq() const { return m_eq; }
private:
    constexpr void init_() noexcept
    {
        m_free = nullptr;
        for (size_type i = Capacity; i > 0; --i)
        {
            node_type* node = &m_nodes[i - 1];
            node->next = m_free;
            m_free = node;
        }
        m_size = 0;
    }
    constexpr node_type* take_node_() noexcept
    {
        node_type* node = m_free;
        m_free = node->next;
        node->next = nullptr;
        return node;
    }
    constexpr void give_node_(node_type* node) noexcept
    {
        node->next = m_free;
        m_free = node;
    }
    constexpr void destroy_value_(node_type* node) noexcept
    {
        if constexpr (s_trivialDtor)
        {
            (void)node;
        }
        else
        {
            std::destroy_at(std::addressof(node->slot.value));
        }
    }
    constexpr void release_all_() noexcept
    {
        for (size_type i = 0; i < Capacity; ++i)
        {
            node_type* node = m_buckets[i];
            m_buckets[i] = nullptr;
            while (node != nullptr)
            {
                node_type* next = node->next;
                destroy_value_(node);
                node = next;
            }
        }
        init_();
    }
    constexpr size_type bucket_of_(const key_type& key) const { return static_cast<size_type>(m_hash(key)) % Capacity; }
    constexpr node_type* find_in_bucket_(const size_type index, const key_type& key) const
    {
        for (node_type* node = m_buckets[index]; node != nullptr; node = node->next)
        {
            if (m_eq(node->slot.value, key))
                return node;
        }
        return nullptr;
    }
    template <typename... Args>
    constexpr node_type* create_node_(const size_type index, Args&&... args)
    {
        node_type* node = take_node_();
        try
        {
            std::construct_at(std::addressof(node->slot.value), std::forward<Args>(args)...);
        }
        catch (...)
        {
            give_node_(node);
            throw;
        }
        node->next = m_buckets[index];
        m_buckets[index] = node;
        ++m_size;
        return node;
    }
    static constexpr node_type* node_of_(const_iterator position) noexcept
    {
        return const_cast<node_type*>(position.node());
    }
    constexpr void move_from_(fixed_unordered_set_t& other)
    {
        for (iterator it = other.begin(); it != other.end(); ++it)
            insert(std::move(*it));
        other.clear();
    }
};

template <typename T, size_t Capacity, typename Hash, typename KeyEqual>
constexpr bool operator==(
    const fixed_unordered_set_t<T, Capacity, Hash, KeyEqual>& lhs,
    const fixed_unordered_set_t<T, Capacity, Hash, KeyEqual>& rhs
)
{
    if (lhs.size() != rhs.size())
        return false;
    for (const auto& value : lhs)
    {
        if (!rhs.contains(value))
            return false;
    }
    return true;
}

template <typename T, size_t Capacity, typename Hash, typename KeyEqual>
constexpr void swap(
    fixed_unordered_set_t<T, Capacity, Hash, KeyEqual>& lhs,
    fixed_unordered_set_t<T, Capacity, Hash, KeyEqual>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename T, size_t Capacity, typename Hash = std::hash<T>, typename KeyEqual = std::equal_to<T> >
using fixed_unordered_set = ::kawaii_internal::utl::fixed_unordered_set_t<T, Capacity, Hash, KeyEqual>;
}
