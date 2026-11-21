// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_INTERNAL_KAWAII_UTL_UNORDERED_BASE_HXX
#define KAWAII_INTERNAL_KAWAII_UTL_UNORDERED_BASE_HXX
#include <cassert>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
// MARK: unordered_detail
namespace unordered_detail
{
template <typename T>
struct node_T
{
    node_T* next{ nullptr };
    union slot_T
    {
        T value;
        constexpr slot_T() {}
        constexpr ~slot_T() {}
    } slot;
};

template <typename T, size_t Capacity, bool Const>
class iterator_T final
{
public:
    using iterator_concept = std::forward_iterator_tag;
    using iterator_category = std::forward_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<Const, const T*, T*>;
    using reference = std::conditional_t<Const, const T&, T&>;
private:
    using node_type = node_T<T>;
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
    using bucket_pointer = std::conditional_t<Const, const node_type* const*, node_type* const*>;
private:
    node_pointer m_node { nullptr };
    bucket_pointer m_buckets { nullptr };
    size_t m_index { 0 };
public:
    constexpr iterator_T() noexcept = default;
    explicit constexpr iterator_T(node_pointer node, bucket_pointer buckets, const size_t index) noexcept :
        m_node{ node }, m_buckets{ buckets }, m_index{ index } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr iterator_T(const iterator_T<T, Capacity, OtherConst>& other) noexcept :
        m_node{ other.node() }, m_buckets{ other.buckets() }, m_index{ other.index() } {}
public:
    constexpr reference operator*() const noexcept { return m_node->slot.value; }
    constexpr pointer operator->() const noexcept { return std::addressof(m_node->slot.value); }
    constexpr iterator_T& operator++() noexcept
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
    constexpr iterator_T operator++(int) noexcept
    {
        iterator_T temp = *this;
        ++(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
    constexpr bucket_pointer buckets() const noexcept { return m_buckets; }
    constexpr size_t index() const noexcept { return m_index; }
};

template <typename T, size_t Capacity, bool LhsConst, bool RhsConst>
constexpr bool operator==(
    const iterator_T<T, Capacity, LhsConst>& lhs,
    const iterator_T<T, Capacity, RhsConst>& rhs
) noexcept
{
    return lhs.node() == rhs.node();
}

struct identity_key_of
{
    template <typename T>
    constexpr const T& operator()(const T& value) const noexcept { return value; }
};

struct first_key_of
{
    template <typename Pair>
    constexpr const auto& operator()(const Pair& value) const noexcept { return value.first; }
};

// MARK: unordered_base_t
template <
    typename Key,
    typename Value,
    typename KeyOfValue,
    size_t Capacity,
    typename Hash,
    typename KeyEqual,
    bool Multi
>
class unordered_base_t
{
public:
    using key_type = Key;
    using value_type = Value;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using hasher = Hash;
    using key_equal = KeyEqual;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using node_type = node_T<value_type>;
    using iterator = iterator_T<value_type, Capacity, false>;
    using const_iterator = iterator_T<value_type, Capacity, true>;
protected:
    static constexpr bool s_trivialDtor = std::is_trivially_destructible_v<value_type>;
protected:
    node_type m_nodes[Capacity];
    node_type* m_buckets[Capacity] {};
    node_type* m_free { nullptr };
    size_type m_size { 0 };
    [[no_unique_address]] hasher m_hash {};
    [[no_unique_address]] key_equal m_eq {};
protected:
    constexpr unordered_base_t() noexcept { init_(); }
    unordered_base_t(const unordered_base_t&) = delete;
    unordered_base_t(unordered_base_t&&) = delete;
    unordered_base_t& operator=(const unordered_base_t&) = delete;
    unordered_base_t& operator=(unordered_base_t&&) = delete;
    constexpr ~unordered_base_t() = default;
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
    constexpr iterator erase(const_iterator position)
    {
        node_type* target = node_of_(position);
        assert(target != nullptr && "fixed_unordered_t::erase: invalid position");
        const size_type index = position.index();
        node_type* previous = nullptr;
        node_type* node = m_buckets[index];
        while (node != nullptr && node != target)
        {
            previous = node;
            node = node->next;
        }
        assert(node == target && "fixed_unordered_t::erase: iterator does not belong to this container");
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
        if constexpr (Multi)
        {
            size_type removed = 0;
            iterator position = find(key);
            while (position != end() && m_eq(KeyOfValue{}(*position), key))
            {
                position = erase(position);
                ++removed;
            }
            return removed;
        }
        else
        {
            const iterator position = find(key);
            if (position == end())
                return 0;
            erase(position);
            return 1;
        }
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
    constexpr size_type count(const key_type& key) const
    {
        if constexpr (Multi)
        {
            size_type result = 0;
            for (const_iterator position = find(key); position != end(); ++position)
            {
                if (!m_eq(KeyOfValue{}(*position), key))
                    break;
                ++result;
            }
            return result;
        }
        else
        {
            return find(key) != end() ? 1 : 0;
        }
    }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key)
    {
        iterator first = find(key);
        if (first == end())
            return { first, first };
        iterator last = first;
        ++last;
        if constexpr (Multi)
        {
            while (last != end() && m_eq(KeyOfValue{}(*last), key))
                ++last;
        }
        return { first, last };
    }
    constexpr std::pair<const_iterator, const_iterator> equal_range(const key_type& key) const
    {
        const_iterator first = find(key);
        if (first == end())
            return { first, first };
        const_iterator last = first;
        ++last;
        if constexpr (Multi)
        {
            while (last != end() && m_eq(KeyOfValue{}(*last), key))
                ++last;
        }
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
protected:
    constexpr size_type bucket_of_(const key_type& key) const
    {
        return static_cast<size_type>(m_hash(key)) % Capacity;
    }
    constexpr node_type* find_in_bucket_(const size_type index, const key_type& key) const
    {
        for (node_type* node = m_buckets[index]; node != nullptr; node = node->next)
        {
            if (m_eq(KeyOfValue{}(node->slot.value), key))
                return node;
        }
        return nullptr;
    }
    template <typename... Args>
    constexpr node_type* create_node_(
        const size_type index,
        [[maybe_unused]] const char* message,
        Args&&... args
    )
    {
        assert(m_size < Capacity && message);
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
    template <typename... Args>
    constexpr node_type* create_multi_node_(
        const size_type index,
        const key_type& key,
        [[maybe_unused]] const char* message,
        Args&&... args
    )
    {
        assert(m_size < Capacity && message);
        node_type* previous = nullptr;
        node_type* position = m_buckets[index];
        while (position != nullptr && !m_eq(KeyOfValue{}(position->slot.value), key))
        {
            previous = position;
            position = position->next;
        }
        if (position != nullptr)
        {
            while (position->next != nullptr && m_eq(KeyOfValue{}(position->next->slot.value), key))
                position = position->next;
            previous = position;
        }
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
        node->next = previous != nullptr ? previous->next : m_buckets[index];
        if (previous != nullptr)
            previous->next = node;
        else
            m_buckets[index] = node;
        ++m_size;
        return node;
    }
    template <typename... Args>
    constexpr std::pair<iterator, bool> insert_unique_(
        const key_type& key,
        const char* message,
        Args&&... args
    )
    {
        const size_type index = bucket_of_(key);
        node_type* node = find_in_bucket_(index, key);
        if (node != nullptr)
            return { iterator{ node, m_buckets, index }, false };
        node = create_node_(index, message, std::forward<Args>(args)...);
        return { iterator{ node, m_buckets, index }, true };
    }
    template <typename... Args>
    constexpr iterator insert_multi_(const key_type& key, const char* message, Args&&... args)
    {
        const size_type index = bucket_of_(key);
        node_type* node = create_multi_node_(index, key, message, std::forward<Args>(args)...);
        return iterator{ node, m_buckets, index };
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
    static constexpr node_type* node_of_(const_iterator position) noexcept
    {
        return const_cast<node_type*>(position.node());
    }
};
}
}

#endif
