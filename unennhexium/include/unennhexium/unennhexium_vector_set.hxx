// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_VECTOR_SET_HXX
#define UNENNHEXIUM_UNENNHEXIUM_VECTOR_SET_HXX
#include <algorithm>
#include <compare>
#include <concepts>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>
#include <vector>

namespace unennhexium_internal
{
// MARK: detail
namespace vector_set_detail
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

// MARK: vector_set_T
template <typename Key, typename Compare = std::less<Key>, typename Vector = std::vector<Key> >
class vector_set_T final
{
    static_assert(
        std::random_access_iterator<typename Vector::iterator>,
        "vector_set requires Vector::iterator to be a random access iterator"
    );
    static_assert(
        std::is_same_v<typename Vector::value_type, Key>,
        "vector_set requires Vector::value_type to be Key"
    );
public:
    using key_type = Key;
    using value_type = Key;
    using size_type = typename Vector::size_type;
    using difference_type = typename Vector::difference_type;
    using key_compare = Compare;
    using value_compare = Compare;
    using reference = const value_type&;
    using const_reference = const value_type&;
    using pointer = typename Vector::const_pointer;
    using const_pointer = typename Vector::const_pointer;
    using iterator = typename Vector::const_iterator;
    using const_iterator = typename Vector::const_iterator;
    using reverse_iterator = typename Vector::const_reverse_iterator;
    using const_reverse_iterator = typename Vector::const_reverse_iterator;
    using vector_type = Vector;
private:
    [[no_unique_address]] Compare m_compare{};
    Vector m_data{};
public:
    constexpr vector_set_T() = default;
    constexpr explicit vector_set_T(const Compare& comp) : m_compare{ comp } {}
    constexpr explicit vector_set_T(Vector data) : m_data{ std::move(data) } { sort_and_unique_(); }
    constexpr vector_set_T(Vector data, const Compare& comp) : m_compare{ comp }, m_data{ std::move(data) }
    {
        sort_and_unique_();
    }
    template <std::input_iterator InputIt>
    constexpr vector_set_T(InputIt first, InputIt last) { insert_range_impl_(first, last); }
    template <std::input_iterator InputIt>
    constexpr vector_set_T(InputIt first, InputIt last, const Compare& comp) : m_compare{ comp }
    {
        insert_range_impl_(first, last);
    }
    constexpr vector_set_T(std::initializer_list<value_type> values) { insert_range_impl_(values.begin(), values.end()); }
    constexpr vector_set_T(std::initializer_list<value_type> values, const Compare& comp) : m_compare{ comp }
    {
        insert_range_impl_(values.begin(), values.end());
    }
    constexpr vector_set_T(const vector_set_T&) = default;
    constexpr vector_set_T(vector_set_T&&) = default;
    constexpr ~vector_set_T() = default;
public:
    constexpr vector_set_T& operator=(const vector_set_T&) = default;
    constexpr vector_set_T& operator=(vector_set_T&&) = default;
    constexpr vector_set_T& operator=(std::initializer_list<value_type> values)
    {
        clear();
        insert_range_impl_(values.begin(), values.end());
        return *this;
    }
public:
    constexpr iterator begin() noexcept { return m_data.cbegin(); }
    constexpr const_iterator begin() const noexcept { return m_data.cbegin(); }
    constexpr const_iterator cbegin() const noexcept { return m_data.cbegin(); }
    constexpr iterator end() noexcept { return m_data.cend(); }
    constexpr const_iterator end() const noexcept { return m_data.cend(); }
    constexpr const_iterator cend() const noexcept { return m_data.cend(); }
    constexpr reverse_iterator rbegin() noexcept { return m_data.crbegin(); }
    constexpr const_reverse_iterator rbegin() const noexcept { return m_data.crbegin(); }
    constexpr const_reverse_iterator crbegin() const noexcept { return m_data.crbegin(); }
    constexpr reverse_iterator rend() noexcept { return m_data.crend(); }
    constexpr const_reverse_iterator rend() const noexcept { return m_data.crend(); }
    constexpr const_reverse_iterator crend() const noexcept { return m_data.crend(); }
public:
    constexpr bool empty() const noexcept { return m_data.empty(); }
    constexpr size_type size() const noexcept { return m_data.size(); }
    constexpr size_type max_size() const noexcept { return m_data.max_size(); }
public:
    constexpr void clear() noexcept { m_data.clear(); }
    constexpr std::pair<iterator, bool> insert(const value_type& value) { return insert_value_(value); }
    constexpr std::pair<iterator, bool> insert(value_type&& value) { return insert_value_(std::move(value)); }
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
    constexpr iterator erase(const_iterator position) { return m_data.erase(position); }
    constexpr iterator erase(const_iterator first, const_iterator last) { return m_data.erase(first, last); }
    constexpr size_type erase(const key_type& key)
    {
        const iterator position = find(key);
        if (position == cend())
            return 0;
        m_data.erase(position);
        return 1;
    }
    constexpr void swap(vector_set_T& other)
    noexcept (std::is_nothrow_swappable_v<Compare> && std::is_nothrow_swappable_v<Vector>)
    {
        using std::swap;
        swap(m_compare, other.m_compare);
        m_data.swap(other.m_data);
    }
public:
    constexpr iterator find(const key_type& key) const
    {
        const iterator position = lower_bound_(key);
        return (position != cend() && !m_compare(key, *position)) ? position : cend();
    }
    constexpr size_type count(const key_type& key) const { return find(key) == cend() ? 0 : 1; }
    constexpr bool contains(const key_type& key) const { return find(key) != cend(); }
    constexpr iterator lower_bound(const key_type& key) const { return lower_bound_(key); }
    constexpr iterator upper_bound(const key_type& key) const { return upper_bound_(key); }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key) const
    {
        return { lower_bound_(key), upper_bound_(key) };
    }
public:
    constexpr key_compare key_comp() const noexcept { return m_compare; }
    constexpr value_compare value_comp() const noexcept { return m_compare; }
public:
    template <typename K>
    requires (vector_set_detail::transparent_lookup<Compare, K, Key>)
    constexpr iterator find(const K& key) const
    {
        const iterator position = lower_bound_(key);
        return (position != cend() && !m_compare(key, *position)) ? position : cend();
    }
    template <typename K>
    requires (vector_set_detail::transparent_lookup<Compare, K, Key>)
    constexpr size_type count(const K& key) const { return find(key) == cend() ? 0 : 1; }
    template <typename K>
    requires (vector_set_detail::transparent_lookup<Compare, K, Key>)
    constexpr bool contains(const K& key) const { return find(key) != cend(); }
    template <typename K>
    requires (vector_set_detail::transparent_lookup<Compare, K, Key>)
    constexpr iterator lower_bound(const K& key) const { return lower_bound_(key); }
    template <typename K>
    requires (vector_set_detail::transparent_lookup<Compare, K, Key>)
    constexpr iterator upper_bound(const K& key) const { return upper_bound_(key); }
    template <typename K>
    requires (vector_set_detail::transparent_lookup<Compare, K, Key>)
    constexpr std::pair<iterator, iterator> equal_range(const K& key) const
    {
        return { lower_bound_(key), upper_bound_(key) };
    }
private:
    constexpr bool element_less_(const value_type& lhs, const value_type& rhs) const
    {
        return m_compare(lhs, rhs);
    }
    template <typename K>
    constexpr iterator lower_bound_(const K& key) const
    {
        return std::lower_bound(
            m_data.cbegin(), m_data.cend(), key,
            [this](const value_type& value, const K& k) { return m_compare(value, k); }
        );
    }
    template <typename K>
    constexpr iterator upper_bound_(const K& key) const
    {
        return std::upper_bound(
            m_data.cbegin(), m_data.cend(), key,
            [this](const K& k, const value_type& value) { return m_compare(k, value); }
        );
    }
    template <typename V>
    constexpr std::pair<iterator, bool> insert_value_(V&& value)
    {
        const iterator position = lower_bound_(value);
        if (position != cend() && !element_less_(value, *position))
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

template <typename Key, typename Compare, typename Vector>
constexpr bool operator==(
    const vector_set_T<Key, Compare, Vector>& lhs,
    const vector_set_T<Key, Compare, Vector>& rhs
)
{
    return lhs.size() == rhs.size() && std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

template <typename Key, typename Compare, typename Vector>
requires (requires (const Key& lhs, const Key& rhs) { lhs <=> rhs; })
constexpr auto operator<=>(
    const vector_set_T<Key, Compare, Vector>& lhs,
    const vector_set_T<Key, Compare, Vector>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename Key, typename Compare, typename Vector>
constexpr void swap(
    vector_set_T<Key, Compare, Vector>& lhs,
    vector_set_T<Key, Compare, Vector>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace unennhexium
{
template <typename Key, typename Compare = std::less<Key>, typename Vector = std::vector<Key> >
using vector_set = ::unennhexium_internal::vector_set_T<Key, Compare, Vector>;
}

#endif
