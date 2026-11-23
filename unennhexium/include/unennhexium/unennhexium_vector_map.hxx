// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_VECTOR_MAP_HXX
#define UNENNHEXIUM_UNENNHEXIUM_VECTOR_MAP_HXX
#include <algorithm>
#include <compare>
#include <concepts>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace unennhexium_internal
{
// MARK: detail
namespace vector_map_detail
{
template <typename Compare, typename K, typename Key>
concept transparent_lookup =
    requires () { typename Compare::is_transparent; } &&
    requires (const Compare& compare, const K& lhs, const Key& rhs)
    {
        compare(lhs, rhs);
        compare(rhs, lhs);
    };
}

// MARK: vector_map_T
template <
    typename Key, typename T, typename Compare = std::less<Key>,
    typename Vector = std::vector<std::pair<Key, T> >
>
class vector_map_T final
{
    static_assert(
        std::random_access_iterator<typename Vector::iterator>,
        "vector_map requires Vector::iterator to be a random access iterator"
    );
    static_assert(
        std::is_same_v<typename Vector::value_type, std::pair<Key, T> >,
        "vector_map requires Vector::value_type to be std::pair<Key, T>"
    );
public:
    using key_type = Key;
    using mapped_type = T;
    using value_type = std::pair<Key, T>;
    using size_type = typename Vector::size_type;
    using difference_type = typename Vector::difference_type;
    using key_compare = Compare;
    class value_compare final
    {
    private:
        Compare m_compare{};
    public:
        constexpr value_compare() = default;
        constexpr explicit value_compare(const Compare& compare) noexcept : m_compare{ compare } {}
        constexpr bool operator()(const value_type& lhs, const value_type& rhs) const
        {
            return m_compare(lhs.first, rhs.first);
        }
    };
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = typename Vector::pointer;
    using const_pointer = typename Vector::const_pointer;
    using iterator = typename Vector::iterator;
    using const_iterator = typename Vector::const_iterator;
    using reverse_iterator = typename Vector::reverse_iterator;
    using const_reverse_iterator = typename Vector::const_reverse_iterator;
    using vector_type = Vector;
private:
    [[no_unique_address]] Compare m_compare{};
    Vector m_data{};
public:
    constexpr vector_map_T() = default;
    constexpr explicit vector_map_T(const Compare& comp) : m_compare{ comp } {}
    constexpr explicit vector_map_T(Vector data) : m_data{ std::move(data) } { sort_and_unique_(); }
    constexpr vector_map_T(Vector data, const Compare& comp) : m_compare{ comp }, m_data{ std::move(data) }
    {
        sort_and_unique_();
    }
    template <std::input_iterator InputIt>
    constexpr vector_map_T(InputIt first, InputIt last) { insert_range_impl_(first, last); }
    template <std::input_iterator InputIt>
    constexpr vector_map_T(InputIt first, InputIt last, const Compare& comp) : m_compare{ comp }
    {
        insert_range_impl_(first, last);
    }
    constexpr vector_map_T(std::initializer_list<value_type> values) { insert_range_impl_(values.begin(), values.end()); }
    constexpr vector_map_T(std::initializer_list<value_type> values, const Compare& comp) : m_compare{ comp }
    {
        insert_range_impl_(values.begin(), values.end());
    }
    constexpr vector_map_T(const vector_map_T&) = default;
    constexpr vector_map_T(vector_map_T&&) = default;
    constexpr ~vector_map_T() = default;
public:
    constexpr vector_map_T& operator=(const vector_map_T&) = default;
    constexpr vector_map_T& operator=(vector_map_T&&) = default;
    constexpr vector_map_T& operator=(std::initializer_list<value_type> values)
    {
        clear();
        insert_range_impl_(values.begin(), values.end());
        return *this;
    }
public:
    constexpr iterator begin() noexcept { return m_data.begin(); }
    constexpr const_iterator begin() const noexcept { return m_data.cbegin(); }
    constexpr const_iterator cbegin() const noexcept { return m_data.cbegin(); }
    constexpr iterator end() noexcept { return m_data.end(); }
    constexpr const_iterator end() const noexcept { return m_data.cend(); }
    constexpr const_iterator cend() const noexcept { return m_data.cend(); }
    constexpr reverse_iterator rbegin() noexcept { return m_data.rbegin(); }
    constexpr const_reverse_iterator rbegin() const noexcept { return m_data.crbegin(); }
    constexpr const_reverse_iterator crbegin() const noexcept { return m_data.crbegin(); }
    constexpr reverse_iterator rend() noexcept { return m_data.rend(); }
    constexpr const_reverse_iterator rend() const noexcept { return m_data.crend(); }
    constexpr const_reverse_iterator crend() const noexcept { return m_data.crend(); }
public:
    constexpr bool empty() const noexcept { return m_data.empty(); }
    constexpr size_type size() const noexcept { return m_data.size(); }
    constexpr size_type max_size() const noexcept { return m_data.max_size(); }
public:
    constexpr mapped_type& operator[](const key_type& key) { return try_emplace(key).first->second; }
    constexpr mapped_type& operator[](key_type&& key) { return try_emplace(std::move(key)).first->second; }
    constexpr mapped_type& at(const key_type& key)
    {
        const iterator position = find(key);
        if (position == end())
            throw std::out_of_range{ "vector_map::at: key not found" };
        return position->second;
    }
    constexpr const mapped_type& at(const key_type& key) const
    {
        const const_iterator position = find(key);
        if (position == end())
            throw std::out_of_range{ "vector_map::at: key not found" };
        return position->second;
    }
public:
    constexpr void clear() noexcept { m_data.clear(); }
    constexpr std::pair<iterator, bool> insert(const value_type& value) { return insert_value_(value.first, value); }
    constexpr std::pair<iterator, bool> insert(value_type&& value)
    {
        return insert_value_(value.first, std::move(value));
    }
    constexpr iterator insert(const_iterator hint, const value_type& value)
    {
        (void)hint;
        return insert(value).first;
    }
    constexpr iterator insert(const_iterator hint, value_type&& value)
    {
        (void)hint;
        return insert(std::move(value)).first;
    }
    template <std::input_iterator InputIt>
    constexpr void insert(InputIt first, InputIt last)
    {
        insert_range_impl_(first, last);
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, value_type>)
    constexpr void insert_range(Range&& range)
    {
        insert_range_impl_(std::ranges::begin(range), std::ranges::end(range));
    }
    template <typename... Args>
    constexpr std::pair<iterator, bool> emplace(Args&&... args)
    {
        // parentheses are required: braces would prefer the initializer_list constructor
        value_type value(std::forward<Args>(args)...);
        return insert(std::move(value));
    }
    template <typename... Args>
    constexpr iterator emplace_hint(const_iterator hint, Args&&... args)
    {
        (void)hint;
        return emplace(std::forward<Args>(args)...).first;
    }
    template <typename... Args>
    constexpr std::pair<iterator, bool> try_emplace(const key_type& key, Args&&... args)
    {
        const iterator position = lower_bound(key);
        if (position != m_data.end() && !m_compare(key, position->first))
            return { position, false };
        return {
            m_data.emplace(
                position, std::piecewise_construct,
                std::forward_as_tuple(key), std::forward_as_tuple(std::forward<Args>(args)...)
            ),
            true
        };
    }
    template <typename... Args>
    constexpr std::pair<iterator, bool> try_emplace(key_type&& key, Args&&... args)
    {
        const iterator position = lower_bound(key);
        if (position != m_data.end() && !m_compare(key, position->first))
            return { position, false };
        return {
            m_data.emplace(
                position, std::piecewise_construct,
                std::forward_as_tuple(std::move(key)), std::forward_as_tuple(std::forward<Args>(args)...)
            ),
            true
        };
    }
    template <typename M>
    constexpr std::pair<iterator, bool> insert_or_assign(const key_type& key, M&& object)
    {
        const iterator position = lower_bound(key);
        if (position != m_data.end() && !m_compare(key, position->first))
        {
            position->second = std::forward<M>(object);
            return { position, false };
        }
        return {
            m_data.emplace(
                position, std::piecewise_construct,
                std::forward_as_tuple(key), std::forward_as_tuple(std::forward<M>(object))
            ),
            true
        };
    }
    template <typename M>
    constexpr std::pair<iterator, bool> insert_or_assign(key_type&& key, M&& object)
    {
        const iterator position = lower_bound(key);
        if (position != m_data.end() && !m_compare(key, position->first))
        {
            position->second = std::forward<M>(object);
            return { position, false };
        }
        return {
            m_data.emplace(
                position, std::piecewise_construct,
                std::forward_as_tuple(std::move(key)), std::forward_as_tuple(std::forward<M>(object))
            ),
            true
        };
    }
    constexpr iterator erase(const_iterator position) { return m_data.erase(position); }
    constexpr iterator erase(const_iterator first, const_iterator last) { return m_data.erase(first, last); }
    constexpr size_type erase(const key_type& key)
    {
        const iterator position = find(key);
        if (position == end())
            return 0;
        m_data.erase(position);
        return 1;
    }
    constexpr void swap(vector_map_T& other)
    noexcept (std::is_nothrow_swappable_v<Compare> && std::is_nothrow_swappable_v<Vector>)
    {
        using std::swap;
        swap(m_compare, other.m_compare);
        m_data.swap(other.m_data);
    }
public:
    constexpr iterator find(const key_type& key)
    {
        return m_data.begin() + (find_(key) - m_data.cbegin());
    }
    constexpr const_iterator find(const key_type& key) const { return find_(key); }
    constexpr size_type count(const key_type& key) const { return find_(key) == m_data.cend() ? 0 : 1; }
    constexpr bool contains(const key_type& key) const { return find_(key) != m_data.cend(); }
    constexpr iterator lower_bound(const key_type& key)
    {
        return m_data.begin() + (lower_bound_(key) - m_data.cbegin());
    }
    constexpr const_iterator lower_bound(const key_type& key) const { return lower_bound_(key); }
    constexpr iterator upper_bound(const key_type& key)
    {
        return m_data.begin() + (upper_bound_(key) - m_data.cbegin());
    }
    constexpr const_iterator upper_bound(const key_type& key) const { return upper_bound_(key); }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key)
    {
        return { lower_bound(key), upper_bound(key) };
    }
    constexpr std::pair<const_iterator, const_iterator> equal_range(const key_type& key) const
    {
        return { lower_bound(key), upper_bound(key) };
    }
public:
    constexpr key_compare key_comp() const noexcept { return m_compare; }
    constexpr value_compare value_comp() const noexcept { return value_compare{ m_compare }; }
public:
    template <typename K>
    requires (vector_map_detail::transparent_lookup<Compare, K, Key>)
    constexpr iterator find(const K& key)
    {
        return m_data.begin() + (find_(key) - m_data.cbegin());
    }
    template <typename K>
    requires (vector_map_detail::transparent_lookup<Compare, K, Key>)
    constexpr const_iterator find(const K& key) const { return find_(key); }
    template <typename K>
    requires (vector_map_detail::transparent_lookup<Compare, K, Key>)
    constexpr size_type count(const K& key) const { return find_(key) == m_data.cend() ? 0 : 1; }
    template <typename K>
    requires (vector_map_detail::transparent_lookup<Compare, K, Key>)
    constexpr bool contains(const K& key) const { return find_(key) != m_data.cend(); }
    template <typename K>
    requires (vector_map_detail::transparent_lookup<Compare, K, Key>)
    constexpr iterator lower_bound(const K& key)
    {
        return m_data.begin() + (lower_bound_(key) - m_data.cbegin());
    }
    template <typename K>
    requires (vector_map_detail::transparent_lookup<Compare, K, Key>)
    constexpr const_iterator lower_bound(const K& key) const { return lower_bound_(key); }
    template <typename K>
    requires (vector_map_detail::transparent_lookup<Compare, K, Key>)
    constexpr iterator upper_bound(const K& key)
    {
        return m_data.begin() + (upper_bound_(key) - m_data.cbegin());
    }
    template <typename K>
    requires (vector_map_detail::transparent_lookup<Compare, K, Key>)
    constexpr const_iterator upper_bound(const K& key) const { return upper_bound_(key); }
    template <typename K>
    requires (vector_map_detail::transparent_lookup<Compare, K, Key>)
    constexpr std::pair<iterator, iterator> equal_range(const K& key)
    {
        return { lower_bound(key), upper_bound(key) };
    }
    template <typename K>
    requires (vector_map_detail::transparent_lookup<Compare, K, Key>)
    constexpr std::pair<const_iterator, const_iterator> equal_range(const K& key) const
    {
        return { lower_bound(key), upper_bound(key) };
    }
private:
    template <typename K>
    constexpr const_iterator find_(const K& key) const
    {
        const const_iterator position = lower_bound_(key);
        return (position != m_data.cend() && !m_compare(key, position->first)) ? position : m_data.cend();
    }
    template <typename K>
    constexpr const_iterator lower_bound_(const K& key) const
    {
        return std::lower_bound(
            m_data.cbegin(), m_data.cend(), key,
            [this](const value_type& value, const K& k) { return m_compare(value.first, k); }
        );
    }
    template <typename K>
    constexpr const_iterator upper_bound_(const K& key) const
    {
        return std::upper_bound(
            m_data.cbegin(), m_data.cend(), key,
            [this](const K& k, const value_type& value) { return m_compare(k, value.first); }
        );
    }
    constexpr bool element_less_(const value_type& lhs, const value_type& rhs) const
    {
        return m_compare(lhs.first, rhs.first);
    }
    template <typename V>
    constexpr std::pair<iterator, bool> insert_value_(const key_type& key, V&& value)
    {
        const iterator position = lower_bound(key);
        if (position != m_data.end() && !m_compare(key, position->first))
            return { position, false };
        return { m_data.insert(position, std::forward<V>(value)), true };
    }
    constexpr void sort_and_unique_()
    {
        std::sort(
            m_data.begin(), m_data.end(),
            [this](const value_type& lhs, const value_type& rhs) { return element_less_(lhs, rhs); }
        );
        unique_();
    }
    constexpr void unique_()
    {
        const typename Vector::iterator new_end = std::unique(
            m_data.begin(), m_data.end(),
            [this](const value_type& lhs, const value_type& rhs) { return !element_less_(lhs, rhs); }
        );
        m_data.erase(new_end, m_data.end());
    }
    template <std::input_iterator InputIt>
    constexpr void insert_range_impl_(InputIt first, InputIt last)
    {
        Vector incoming{};
        for (; first != last; ++first)
            incoming.push_back(*first);
        if (incoming.empty())
            return;
        if (m_data.empty())
        {
            m_data.swap(incoming);
            sort_and_unique_();
            return;
        }
        const size_type old_size = m_data.size();
        for (value_type& value : incoming)
            m_data.push_back(std::move(value));
        const typename Vector::iterator middle = m_data.begin() + static_cast<difference_type>(old_size);
        std::sort(
            middle, m_data.end(),
            [this](const value_type& lhs, const value_type& rhs) { return element_less_(lhs, rhs); }
        );
        std::inplace_merge(
            m_data.begin(), middle, m_data.end(),
            [this](const value_type& lhs, const value_type& rhs) { return element_less_(lhs, rhs); }
        );
        unique_();
    }
};

template <typename Key, typename T, typename Compare, typename Vector>
constexpr bool operator==(
    const vector_map_T<Key, T, Compare, Vector>& lhs,
    const vector_map_T<Key, T, Compare, Vector>& rhs
)
{
    return lhs.size() == rhs.size() && std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

template <typename Key, typename T, typename Compare, typename Vector>
requires (requires (const std::pair<Key, T>& lhs, const std::pair<Key, T>& rhs) { lhs <=> rhs; })
constexpr auto operator<=>(
    const vector_map_T<Key, T, Compare, Vector>& lhs,
    const vector_map_T<Key, T, Compare, Vector>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename Key, typename T, typename Compare, typename Vector>
constexpr void swap(
    vector_map_T<Key, T, Compare, Vector>& lhs,
    vector_map_T<Key, T, Compare, Vector>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace unennhexium
{
template <
    typename Key, typename T, typename Compare = std::less<Key>,
    typename Vector = std::vector<std::pair<Key, T> >
>
using vector_map = ::unennhexium_internal::vector_map_T<Key, T, Compare, Vector>;
}

#endif
