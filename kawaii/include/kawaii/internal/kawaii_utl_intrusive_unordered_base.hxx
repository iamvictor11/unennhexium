// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_INTERNAL_KAWAII_UTL_INTRUSIVE_UNORDERED_BASE_HXX
#define KAWAII_INTERNAL_KAWAII_UTL_INTRUSIVE_UNORDERED_BASE_HXX
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
template <typename Node>
struct intrusive_unordered_set_node_policy;

template <typename Node>
struct intrusive_unordered_map_node_policy;

// MARK: intrusive_unordered_set_node_T
class intrusive_unordered_set_node_T
{
    template <typename> friend struct intrusive_unordered_set_node_policy;
private:
    intrusive_unordered_set_node_T* m_intrusiveUnorderedSetNext { nullptr };
    bool m_intrusiveUnorderedSetLinked { false };
public:
    constexpr intrusive_unordered_set_node_T() noexcept = default;
};

using iintrusive_unordered_multiset_node_T = intrusive_unordered_set_node_T;

// MARK: intrusive_unordered_map_node_T
class intrusive_unordered_map_node_T
{
    template <typename> friend struct intrusive_unordered_map_node_policy;
private:
    intrusive_unordered_map_node_T* m_intrusiveUnorderedMapNext { nullptr };
    bool m_intrusiveUnorderedMapLinked { false };
public:
    constexpr intrusive_unordered_map_node_T() noexcept = default;
};

using intrusive_unordered_multimap_node_T = intrusive_unordered_map_node_T;

// MARK: intrusive_unordered_set_node_policy
template <typename Node>
struct intrusive_unordered_set_node_policy
{
    using node_type = Node;
    static constexpr node_type* next(node_type* node) noexcept
    {
        return static_cast<node_type*>(node->m_intrusiveUnorderedSetNext);
    }
    static constexpr void set_next(node_type* node, node_type* value) noexcept
    {
        node->m_intrusiveUnorderedSetNext = value;
    }
    static constexpr bool linked(const node_type* node) noexcept
    {
        return node->m_intrusiveUnorderedSetLinked;
    }
    static constexpr void set_linked(node_type* node, const bool value) noexcept
    {
        node->m_intrusiveUnorderedSetLinked = value;
    }
};

// MARK: intrusive_unordered_map_node_policy
template <typename Node>
struct intrusive_unordered_map_node_policy
{
    using node_type = Node;
    static constexpr node_type* next(node_type* node) noexcept
    {
        return static_cast<node_type*>(node->m_intrusiveUnorderedMapNext);
    }
    static constexpr void set_next(node_type* node, node_type* value) noexcept
    {
        node->m_intrusiveUnorderedMapNext = value;
    }
    static constexpr bool linked(const node_type* node) noexcept
    {
        return node->m_intrusiveUnorderedMapLinked;
    }
    static constexpr void set_linked(node_type* node, const bool value) noexcept
    {
        node->m_intrusiveUnorderedMapLinked = value;
    }
};

// MARK: intrusive_unordered_detail
namespace intrusive_unordered_detail
{
template <typename KeyOfValue, typename T, typename = void>
struct key_of_value_key
{
    using type = std::remove_cvref_t<std::invoke_result_t<KeyOfValue, const T&>>;
};

template <typename KeyOfValue, typename T>
struct key_of_value_key<KeyOfValue, T, std::void_t<typename KeyOfValue::key_type>>
{
    using type = typename KeyOfValue::key_type;
};

template <typename KeyOfValue, typename T>
using key_of_value_key_t = typename key_of_value_key<KeyOfValue, T>::type;

struct identity_key_of
{
    template <typename T>
    constexpr const T& operator()(const T& value) const noexcept
    {
        return value;
    }
};

// MARK: iterator_T
template <typename Container, bool Const>
class iterator_T final
{
public:
    using iterator_concept = std::forward_iterator_tag;
    using iterator_category = std::forward_iterator_tag;
    using value_type = typename Container::value_type;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<Const, const value_type*, value_type*>;
    using reference = std::conditional_t<Const, const value_type&, value_type&>;
private:
    using node_type = typename Container::node_type;
    using policy_type = typename Container::policy_type;
    using size_type = typename Container::size_type;
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
    using container_pointer = std::conditional_t<Const, const Container*, Container*>;
private:
    node_pointer m_node { nullptr };
    container_pointer m_container { nullptr };
    size_type m_index { 0 };
public:
    constexpr iterator_T() noexcept = default;
    explicit constexpr iterator_T(
        node_pointer node,
        container_pointer container,
        const size_type index
    ) noexcept :
        m_node{ node }, m_container{ container }, m_index{ index } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr iterator_T(const iterator_T<Container, OtherConst>& other) noexcept :
        m_node{ other.node() }, m_container{ other.container() }, m_index{ other.index() } {}
public:
    constexpr reference operator*() const noexcept { return static_cast<reference>(*m_node); }
    constexpr pointer operator->() const noexcept { return static_cast<pointer>(m_node); }
    constexpr iterator_T& operator++() noexcept
    {
        if (m_node == nullptr)
            return *this;
        node_type* next = policy_type::next(const_cast<node_type*>(m_node));
        if (next != nullptr)
        {
            m_node = next;
            return *this;
        }
        const size_type count = m_container->m_bucketCount;
        size_type index = m_index + 1;
        while (index < count && m_container->m_buckets[index] == nullptr)
            ++index;
        if (index >= count)
        {
            m_node = nullptr;
            m_index = count;
            return *this;
        }
        m_node = m_container->m_buckets[index];
        m_index = index;
        return *this;
    }
    constexpr iterator_T operator++(int) noexcept
    {
        iterator_T temp = *this;
        ++(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
    constexpr container_pointer container() const noexcept { return m_container; }
    constexpr size_type index() const noexcept { return m_index; }
};

template <typename Container, bool LhsConst, bool RhsConst>
constexpr bool operator==(
    const iterator_T<Container, LhsConst>& lhs,
    const iterator_T<Container, RhsConst>& rhs
) noexcept
{
    return lhs.node() == rhs.node();
}

// MARK: bucket_base_T
template <
    typename T,
    typename KeyOf,
    typename Hash,
    typename KeyEqual,
    typename ElementEqual,
    typename Node,
    typename Hook,
    typename Policy,
    bool Multi
>
class bucket_base_T
{
    static_assert(std::derived_from<T, Node>, "intrusive_unordered_t: T must publicly derive from Node");
    static_assert(
        std::derived_from<Node, Hook>,
        "intrusive_unordered_t: Node must derive from the matching hook"
    );
    static_assert(!std::is_const_v<T>, "intrusive_unordered_t requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "intrusive_unordered_t requires an object type");
    static_assert(!std::is_const_v<Node>, "intrusive_unordered_t requires a non-const node type");
public:
    using key_type = key_of_value_key_t<KeyOf, T>;
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using hasher = Hash;
    using key_equal = KeyEqual;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using node_type = Node;
    using policy_type = Policy;
    using iterator = iterator_T<bucket_base_T, false>;
    using const_iterator = iterator_T<bucket_base_T, true>;
private:
    using element_equal = ElementEqual;
    using bucket_allocator_type = std::allocator<node_type*>;
    using bucket_allocator_traits = std::allocator_traits<bucket_allocator_type>;
    static constexpr size_type s_initialBucketCount { 16 };
    template <typename, bool> friend class iterator_T;
private:
    node_type** m_buckets { nullptr };
    size_type m_bucketCount { 0 };
    size_type m_size { 0 };
    [[no_unique_address]] hasher m_hash {};
    [[no_unique_address]] key_equal m_eq {};
    float m_maxLoadFactor { 1.0f };
protected:
    constexpr bucket_base_T() { init_(); }
    bucket_base_T(const bucket_base_T&) = delete;
    bucket_base_T(bucket_base_T&&) = delete;
    bucket_base_T& operator=(const bucket_base_T&) = delete;
    bucket_base_T& operator=(bucket_base_T&&) = delete;
    constexpr ~bucket_base_T() { deallocate_buckets_(m_buckets, m_bucketCount); }
public:
    constexpr iterator begin() noexcept
    {
        for (size_type i = 0; i < m_bucketCount; ++i)
        {
            if (m_buckets[i] != nullptr)
                return iterator{ m_buckets[i], this, i };
        }
        return end();
    }
    constexpr const_iterator begin() const noexcept
    {
        for (size_type i = 0; i < m_bucketCount; ++i)
        {
            if (m_buckets[i] != nullptr)
                return const_iterator{ m_buckets[i], this, i };
        }
        return end();
    }
    constexpr const_iterator cbegin() const noexcept { return begin(); }
    constexpr iterator end() noexcept { return iterator{ nullptr, this, m_bucketCount }; }
    constexpr const_iterator end() const noexcept { return const_iterator{ nullptr, this, m_bucketCount }; }
    constexpr const_iterator cend() const noexcept { return end(); }
public:
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr size_type size() const noexcept { return m_size; }
public:
    constexpr void clear() noexcept
    {
        for (size_type i = 0; i < m_bucketCount; ++i)
        {
            node_type* node = m_buckets[i];
            m_buckets[i] = nullptr;
            while (node != nullptr)
            {
                node_type* next = policy_type::next(node);
                policy_type::set_next(node, nullptr);
                policy_type::set_linked(node, false);
                node = next;
            }
        }
        m_size = 0;
    }
    constexpr iterator erase(const_iterator position)
    {
        node_type* target = node_of_(position);
        assert(target != nullptr && "intrusive_unordered_t::erase: invalid position");
        const size_type index = position.index();
        node_type* previous = nullptr;
        node_type* node = m_buckets[index];
        while (node != nullptr && node != target)
        {
            previous = node;
            node = policy_type::next(node);
        }
        assert(node == target && "intrusive_unordered_t::erase: iterator does not belong to this container");
        node_type* next = policy_type::next(node);
        if (previous == nullptr)
            m_buckets[index] = next;
        else
            policy_type::set_next(previous, next);
        policy_type::set_next(node, nullptr);
        policy_type::set_linked(node, false);
        --m_size;
        if (next != nullptr)
            return iterator{ next, this, index };
        return next_bucket_iterator_(index);
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        iterator it{ node_of_(first), this, first.index() };
        while (it != last)
            it = erase(it);
        return it;
    }
    constexpr size_type erase(const key_type& key)
    {
        if constexpr (Multi)
        {
            size_type removed = 0;
            iterator position = find(key);
            while (position != end() && m_eq(key_of_(*position), key))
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
        return iterator{ node, this, index };
    }
    constexpr const_iterator find(const key_type& key) const
    {
        const size_type index = bucket_of_(key);
        node_type* node = find_in_bucket_(index, key);
        if (node == nullptr)
            return end();
        return const_iterator{ node, this, index };
    }
    constexpr bool contains(const key_type& key) const { return find(key) != end(); }
    constexpr size_type count(const key_type& key) const
    {
        if constexpr (Multi)
        {
            size_type result = 0;
            for (const_iterator position = find(key); position != end(); ++position)
            {
                if (!m_eq(key_of_(*position), key))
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
            while (last != end() && m_eq(key_of_(*last), key))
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
            while (last != end() && m_eq(key_of_(*last), key))
                ++last;
        }
        return { first, last };
    }
public:
    constexpr size_type bucket_count() const noexcept { return m_bucketCount; }
    constexpr size_type bucket(const key_type& key) const { return bucket_of_(key); }
    constexpr float load_factor() const noexcept
    {
        return static_cast<float>(m_size) / static_cast<float>(m_bucketCount);
    }
    constexpr float max_load_factor() const noexcept { return m_maxLoadFactor; }
    constexpr void max_load_factor(const float value)
    {
        assert(value > 0.0f && "intrusive_unordered_t::max_load_factor: value must be positive");
        m_maxLoadFactor = value;
    }
    constexpr hasher hash_function() const { return m_hash; }
    constexpr key_equal key_eq() const { return m_eq; }
    constexpr void rehash(const size_type count)
    {
        size_type target = count;
        if (const size_type minimum = minimum_bucket_count_(); target < minimum)
            target = minimum;
        if (target < 1)
            target = 1;
        assert(
            static_cast<float>(m_size) <= static_cast<float>(target) * m_maxLoadFactor
            && "intrusive_unordered_t::rehash: bucket count is too small"
        );
        if (target == m_bucketCount)
            return;
        node_type** buckets = allocate_buckets_(target);
        for (size_type i = 0; i < m_bucketCount; ++i)
        {
            node_type* node = m_buckets[i];
            while (node != nullptr)
            {
                node_type* next = policy_type::next(node);
                const size_type index = static_cast<size_type>(m_hash(key_of_(*node))) % target;
                if constexpr (!Multi)
                {
                    assert(
                        find_in_chain_(buckets[index], key_of_(*node)) == nullptr
                        && "intrusive_unordered_t::rehash: duplicate key"
                    );
                }
                policy_type::set_next(node, buckets[index]);
                buckets[index] = node;
                node = next;
            }
        }
        deallocate_buckets_(m_buckets, m_bucketCount);
        m_buckets = buckets;
        m_bucketCount = target;
    }
    constexpr void reserve(const size_type count)
    {
        size_type target = 0;
        const float required = static_cast<float>(count) / m_maxLoadFactor;
        target = static_cast<size_type>(required);
        if (static_cast<float>(target) < required)
            ++target;
        if (target > m_bucketCount)
            rehash(target);
    }
    constexpr void swap(bucket_base_T& other)
    noexcept (std::is_nothrow_swappable_v<hasher> && std::is_nothrow_swappable_v<key_equal>)
    {
        if (this == &other)
            return;
        using std::swap;
        swap(m_buckets, other.m_buckets);
        swap(m_bucketCount, other.m_bucketCount);
        swap(m_size, other.m_size);
        swap(m_hash, other.m_hash);
        swap(m_eq, other.m_eq);
        swap(m_maxLoadFactor, other.m_maxLoadFactor);
    }
public:
    constexpr bool equals(const bucket_base_T& other) const
    {
        if (m_size != other.m_size)
            return false;
        if constexpr (!Multi)
        {
            for (const_iterator position = begin(); position != end(); ++position)
            {
                const key_type& key = key_of_(*position);
                const const_iterator found = other.find(key);
                if (found == other.end() || !element_equal{}(*found, *position))
                    return false;
            }
            return true;
        }
        else
        {
            for (const_iterator position = begin(); position != end(); ++position)
            {
                if (count_matching_(*position) != other.count_matching_(*position))
                    return false;
            }
            return true;
        }
    }
protected:
    constexpr std::pair<iterator, bool> insert_unique_(reference value)
    {
        node_type* node = node_of_(value);
        assert(node != nullptr && "intrusive_unordered_t::insert: invalid element");
        assert(is_free_(node) && "intrusive_unordered_t::insert: element is already linked");
        const auto& key = key_of_(*node);
        const size_type index = bucket_of_(key);
        if (node_type* existing = find_in_bucket_(index, key); existing != nullptr)
            return { iterator{ existing, this, index }, false };
        grow_if_needed_();
        const size_type target = bucket_of_(key);
        assert(is_free_(node) && "intrusive_unordered_t::insert: element is already linked");
        assert(
            !contains_node_(m_buckets[target], node) &&
            "intrusive_unordered_t::insert: element is already linked"
        );
        policy_type::set_next(node, m_buckets[target]);
        policy_type::set_linked(node, true);
        m_buckets[target] = node;
        ++m_size;
        return { iterator{ node, this, target }, true };
    }
    constexpr iterator insert_multi_(reference value)
    {
        node_type* node = node_of_(value);
        assert(node != nullptr && "intrusive_unordered_t::insert: invalid element");
        assert(is_free_(node) && "intrusive_unordered_t::insert: element is already linked");
        const auto& key = key_of_(*node);
        const size_type index = bucket_of_(key);
        assert(
            !contains_node_(m_buckets[index], node) &&
            "intrusive_unordered_t::insert: element is already linked"
        );
        grow_if_needed_();
        const size_type target = bucket_of_(key);
        node_type* previous = nullptr;
        node_type* position = m_buckets[target];
        while (position != nullptr && !m_eq(key_of_(*position), key))
        {
            previous = position;
            position = policy_type::next(position);
        }
        if (position != nullptr)
        {
            while (policy_type::next(position) != nullptr && m_eq(key_of_(*policy_type::next(position)), key))
                position = policy_type::next(position);
            previous = position;
        }
        policy_type::set_next(
            node,
            previous != nullptr ? policy_type::next(previous) : m_buckets[target]
        );
        if (previous != nullptr)
            policy_type::set_next(previous, node);
        else
            m_buckets[target] = node;
        policy_type::set_linked(node, true);
        ++m_size;
        return iterator{ node, this, target };
    }
    constexpr iterator next_bucket_iterator_(const size_type index) noexcept
    {
        for (size_type i = index + 1; i < m_bucketCount; ++i)
        {
            if (m_buckets[i] != nullptr)
                return iterator{ m_buckets[i], this, i };
        }
        return end();
    }
protected:
    constexpr size_type bucket_of_(const key_type& key) const
    {
        assert(m_bucketCount > 0 && "intrusive_unordered_t: empty bucket array");
        return static_cast<size_type>(m_hash(key)) % m_bucketCount;
    }
    constexpr node_type* find_in_bucket_(const size_type index, const key_type& key) const
    {
        return find_in_chain_(m_buckets[index], key);
    }
    constexpr node_type* find_in_chain_(node_type* head, const key_type& key) const
    {
        for (node_type* node = head; node != nullptr; node = policy_type::next(node))
        {
            if (m_eq(key_of_(*node), key))
                return node;
        }
        return nullptr;
    }
    static constexpr bool contains_node_(node_type* head, const node_type* target) noexcept
    {
        for (node_type* node = head; node != nullptr; node = policy_type::next(node))
        {
            if (node == target)
                return true;
        }
        return false;
    }
    static constexpr bool is_free_(node_type* node) noexcept
    {
        return node != nullptr &&
            policy_type::next(node) == nullptr &&
            !policy_type::linked(node);
    }
    static constexpr node_type* node_of_(reference value) noexcept
    {
        return static_cast<node_type*>(std::addressof(value));
    }
    static constexpr node_type* node_of_(const_iterator position) noexcept
    {
        return const_cast<node_type*>(position.node());
    }
    template <typename NodeLike>
    static constexpr decltype(auto) key_of_(const NodeLike& node)
    {
        return KeyOf{}(static_cast<const value_type&>(node));
    }
private:
    constexpr void init_()
    {
        m_buckets = allocate_buckets_(s_initialBucketCount);
        m_bucketCount = s_initialBucketCount;
    }
    constexpr size_type count_matching_(const_reference value) const
    {
        size_type result = 0;
        for (const_iterator position = begin(); position != end(); ++position)
        {
            if (element_equal{}(*position, value))
                ++result;
        }
        return result;
    }
    constexpr size_type minimum_bucket_count_() const noexcept
    {
        const float required = static_cast<float>(m_size) / m_maxLoadFactor;
        size_type count = static_cast<size_type>(required);
        if (static_cast<float>(count) < required)
            ++count;
        return count;
    }
    constexpr void grow_if_needed_()
    {
        if (static_cast<float>(m_size + 1) <= static_cast<float>(m_bucketCount) * m_maxLoadFactor)
            return;
        size_type target = m_bucketCount * 2;
        while (static_cast<float>(m_size + 1) > static_cast<float>(target) * m_maxLoadFactor)
            target *= 2;
        rehash(target);
    }
    static constexpr node_type** allocate_buckets_(const size_type count)
    {
        bucket_allocator_type allocator;
        node_type** buckets = bucket_allocator_traits::allocate(allocator, count);
        for (size_type i = 0; i < count; ++i)
            std::construct_at(buckets + i, nullptr);
        return buckets;
    }
    static constexpr void deallocate_buckets_(node_type** buckets, const size_type count) noexcept
    {
        if (buckets == nullptr)
            return;
        bucket_allocator_type allocator;
        bucket_allocator_traits::deallocate(allocator, buckets, count);
    }
};

// MARK: set_base_T
template <typename T, typename Hash, typename KeyEqual, typename Node>
using set_base_T = bucket_base_T<
    T,
    identity_key_of,
    Hash,
    KeyEqual,
    KeyEqual,
    Node,
    intrusive_unordered_set_node_T,
    intrusive_unordered_set_node_policy<Node>,
    false
>;

// MARK: multiset_base_T
template <typename T, typename Hash, typename KeyEqual, typename Node>
using multiset_base_T = bucket_base_T<
    T,
    identity_key_of,
    Hash,
    KeyEqual,
    KeyEqual,
    Node,
    intrusive_unordered_set_node_T,
    intrusive_unordered_set_node_policy<Node>,
    true
>;

// MARK: map_base_T
template <typename T, typename KeyOfValue, typename Hash, typename KeyEqual, typename Node>
using map_base_T = bucket_base_T<
    T,
    KeyOfValue,
    Hash,
    KeyEqual,
    std::equal_to<T>,
    Node,
    intrusive_unordered_map_node_T,
    intrusive_unordered_map_node_policy<Node>,
    false
>;

// MARK: multimap_base_T
template <typename T, typename KeyOfValue, typename Hash, typename KeyEqual, typename Node>
using multimap_base_T = bucket_base_T<
    T,
    KeyOfValue,
    Hash,
    KeyEqual,
    std::equal_to<T>,
    Node,
    intrusive_unordered_map_node_T,
    intrusive_unordered_map_node_policy<Node>,
    true
>;
}
}

#endif
