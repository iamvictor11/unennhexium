// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_INTRUSIVE_MAP_HXX
#define UNENNHEXIUM_UNENNHEXIUM_INTRUSIVE_MAP_HXX
#include "./unennhexium_config.hxx"
#include <cassert>
#include <cstddef>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace unennhexium_internal
{
namespace intrusive_map_detail
{
template <typename T, auto KeyOfValue>
constexpr auto key_type_helper()
{
    using spec_type = std::remove_cv_t<decltype(KeyOfValue)>;
    if constexpr (requires{ typename spec_type::key_type; })
        return std::type_identity<typename spec_type::key_type>{};
    else
        return std::type_identity<std::remove_cvref_t<std::invoke_result_t<spec_type, const T&>>>{};
}

template <typename T, auto KeyOfValue>
using key_type_t = typename decltype(key_type_helper<T, KeyOfValue>())::type;
}

template <typename Tag>
class intrusive_map_node_T;

template <
    typename Tag, typename T, auto KeyOfValue,
    typename Hash = std::hash<intrusive_map_detail::key_type_t<T, KeyOfValue>>,
    typename KeyEqual = std::equal_to<intrusive_map_detail::key_type_t<T, KeyOfValue>>,
    typename Allocator = std::allocator<T>
>
class intrusive_map_T;

template <
    typename Tag, typename T, auto KeyOfValue, typename Hash, typename KeyEqual, typename Allocator,
    bool Const
>
class intrusive_map_iterator_T;

// MARK: intrusive_map_node_T
template <typename Tag>
class intrusive_map_node_T
{
private:
    intrusive_map_node_T* m_next { nullptr };
    intrusive_map_node_T* m_pprev { nullptr };
public:
    constexpr bool is_linked() const noexcept { return m_pprev != nullptr; }
private:
    template <typename, typename, auto, typename, typename, typename> friend class intrusive_map_T;
    template <typename, typename, auto, typename, typename, typename, bool> friend class intrusive_map_iterator_T;
};

// MARK: intrusive_map_iterator_T
template <
    typename Tag, typename T, auto KeyOfValue, typename Hash, typename KeyEqual, typename Allocator,
    bool Const
>
class intrusive_map_iterator_T
{
public:
    using node_type = intrusive_map_node_T<Tag>;
private:
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
    using bucket_pointer = node_type**;
    node_pointer m_node { nullptr };
    bucket_pointer m_bucket { nullptr };
    bucket_pointer m_bucket_end { nullptr };
    constexpr intrusive_map_iterator_T(
        node_pointer node, bucket_pointer bucket, bucket_pointer bucket_end
    ) noexcept :
        m_node{ node }, m_bucket{ bucket }, m_bucket_end{ bucket_end } {}
public:
    using iterator_concept = std::forward_iterator_tag;
    using iterator_category = std::forward_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using reference = std::conditional_t<Const, const T&, T&>;
    using pointer = std::conditional_t<Const, const T*, T*>;

    constexpr intrusive_map_iterator_T() noexcept = default;
    template <bool OtherConst>
    requires (Const && (!OtherConst))
    constexpr intrusive_map_iterator_T(
        const intrusive_map_iterator_T<Tag, T, KeyOfValue, Hash, KeyEqual, Allocator, OtherConst>& other
    ) noexcept :
        m_node{ other.m_node }, m_bucket{ other.m_bucket }, m_bucket_end{ other.m_bucket_end } {}
    constexpr reference operator*() const noexcept { return static_cast<reference>(*m_node); }
    constexpr pointer operator->() const noexcept { return static_cast<pointer>(m_node); }
    constexpr intrusive_map_iterator_T& operator++() noexcept
    {
        m_node = m_node->m_next;
        while (m_node == nullptr)
        {
            ++m_bucket;
            if (m_bucket == m_bucket_end)
                return *this;
            m_node = *m_bucket;
        }
        return *this;
    }
    constexpr intrusive_map_iterator_T operator++(int) noexcept
    {
        const intrusive_map_iterator_T copy { *this };
        ++(*this);
        return copy;
    }
    friend constexpr bool operator==(
        const intrusive_map_iterator_T& lhs,
        const intrusive_map_iterator_T& rhs
    ) noexcept
    {
        return lhs.m_node == rhs.m_node;
    }
private:
    template <typename, typename, auto, typename, typename, typename, bool>
    friend class intrusive_map_iterator_T;
    template <typename, typename, auto, typename, typename, typename> friend class intrusive_map_T;
};

// MARK: intrusive_map_T
template <
    typename Tag, typename T, auto KeyOfValue, typename Hash, typename KeyEqual, typename Allocator
>
class intrusive_map_T final
{
    static_assert(
        std::is_base_of_v<intrusive_map_node_T<Tag>, T>,
        "unennhexium::intrusive_map: T must derive from intrusive_map_node<Tag>"
    );
    static_assert(
        requires (intrusive_map_node_T<Tag>* node) { static_cast<T*>(node); },
        "unennhexium::intrusive_map: intrusive_map_node<Tag> must be a public, non-virtual base of T"
    );
    static_assert(
        std::is_invocable_v<std::remove_cv_t<decltype(KeyOfValue)>, const T&>,
        "unennhexium::intrusive_map: KeyOfValue must be callable with a const T&"
    );
public:
    using key_type = intrusive_map_detail::key_type_t<T, KeyOfValue>;
    using mapped_type = T;
    using value_type = T;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using hasher = Hash;
    using key_equal = KeyEqual;
    using allocator_type = Allocator;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using node_type = intrusive_map_node_T<Tag>;
    using iterator = intrusive_map_iterator_T<Tag, T, KeyOfValue, Hash, KeyEqual, Allocator, false>;
    using const_iterator = intrusive_map_iterator_T<Tag, T, KeyOfValue, Hash, KeyEqual, Allocator, true>;
private:
    using bucket_allocator = typename std::allocator_traits<Allocator>::template rebind_alloc<node_type*>;
    using bucket_allocator_traits = std::allocator_traits<bucket_allocator>;
private:
    node_type** m_buckets { nullptr };
    size_type m_bucket_count { 0 };
    size_type m_size { 0 };
    [[no_unique_address]] Hash m_hash {};
    [[no_unique_address]] KeyEqual m_equal {};
    [[no_unique_address]] Allocator m_alloc {};
    float m_max_load_factor { 1.0f };
public:
    constexpr intrusive_map_T() :
        intrusive_map_T{ size_type{ 1 }, Hash{}, KeyEqual{}, Allocator{} } {}
    constexpr explicit intrusive_map_T(
        const size_type bucket_count,
        const Hash& hash = Hash{},
        const KeyEqual& equal = KeyEqual{},
        const Allocator& alloc = Allocator{}
    ) :
        m_hash{ hash }, m_equal{ equal }, m_alloc{ alloc }
    {
        const size_type count = s_next_power_of_two(bucket_count == 0 ? 1 : bucket_count);
        m_buckets = allocate_buckets_(count);
        m_bucket_count = count;
    }
    constexpr ~intrusive_map_T()
    {
        if (m_buckets != nullptr)
            deallocate_buckets_(m_buckets, m_bucket_count);
    }
    intrusive_map_T(const intrusive_map_T&) = delete;
    intrusive_map_T(intrusive_map_T&&) = delete;
    intrusive_map_T& operator=(const intrusive_map_T&) = delete;
    intrusive_map_T& operator=(intrusive_map_T&&) = delete;
public:
    constexpr iterator begin() noexcept
    {
        node_type** bucket = m_buckets;
        node_type** end = buckets_end_();
        while (bucket != end && *bucket == nullptr)
            ++bucket;
        if (bucket == end)
            return iterator{ nullptr, end, end };
        return iterator{ *bucket, bucket, end };
    }
    constexpr const_iterator begin() const noexcept
    {
        return cbegin_();
    }
    constexpr const_iterator cbegin() const noexcept
    {
        return cbegin_();
    }
    constexpr iterator end() noexcept
    {
        return iterator{ nullptr, buckets_end_(), buckets_end_() };
    }
    constexpr const_iterator end() const noexcept
    {
        return cend_();
    }
    constexpr const_iterator cend() const noexcept
    {
        return cend_();
    }
public:
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr size_type size() const noexcept { return m_size; }
    constexpr size_type max_size() const noexcept { return std::numeric_limits<size_type>::max() / sizeof(node_type); }
    constexpr reference at(const key_type& key)
    {
        const const_iterator position = find_const_(key);
        if (position.m_node == nullptr)
            UNENNHEXIUM_THROW(std::out_of_range{ "unennhexium::intrusive_map::at: key not found" });
        return static_cast<reference>(*const_cast<node_type*>(position.m_node));
    }
    constexpr const_reference at(const key_type& key) const
    {
        const const_iterator position = find_const_(key);
        if (position.m_node == nullptr)
            UNENNHEXIUM_THROW(std::out_of_range{ "unennhexium::intrusive_map::at: key not found" });
        return static_cast<const_reference>(*position.m_node);
    }
public:
    constexpr void clear() noexcept
    {
        for (size_type index = 0; index < m_bucket_count; ++index)
        {
            node_type** bucket = m_buckets + index;
            node_type* node = *bucket;
            while (node != nullptr)
            {
                node_type* next = node->m_next;
                node->m_next = nullptr;
                node->m_pprev = nullptr;
                node = next;
            }
            *bucket = nullptr;
        }
        m_size = 0;
    }
    constexpr iterator insert(reference value)
    {
        node_type* node = &static_cast<node_type&>(value);
        assert(!node->is_linked());
        const key_type& key = key_of_(value);
        const size_type hash = m_hash(key);
        [[maybe_unused]] const size_type index = hash & (m_bucket_count - 1);
        assert(!has_key_(index, key));
        if (static_cast<double>(m_size + 1) > static_cast<double>(m_bucket_count) * static_cast<double>(m_max_load_factor))
        {
            size_type target = m_bucket_count * 2;
            while (static_cast<double>(m_size + 1) > static_cast<double>(target) * static_cast<double>(m_max_load_factor))
                target *= 2;
            rehash(target);
        }
        const size_type new_index = hash & (m_bucket_count - 1);
        node_type** bucket = m_buckets + new_index;
        s_link_at_head(bucket, *node);
        ++m_size;
        return iterator{ node, bucket, buckets_end_() };
    }
    constexpr iterator insert(const_iterator hint, reference value)
    {
        (void)hint;
        return insert(value);
    }
    constexpr iterator erase(const_iterator position)
    {
        node_type* node = const_cast<node_type*>(position.m_node);
        assert(node->is_linked());
        const_iterator next = position;
        ++next;
        unlink_(*node, position.m_bucket);
        return s_to_iterator(next);
    }
    constexpr size_type erase(const key_type& key)
    {
        const size_type index = bucket_index_(key);
        node_type** bucket = m_buckets + index;
        for (node_type* node = *bucket; node != nullptr; node = node->m_next)
        {
            if (m_equal(key_of_(static_cast<const_reference>(*node)), key))
            {
                unlink_(*node, bucket);
                return 1;
            }
        }
        return 0;
    }
    constexpr void swap(intrusive_map_T& other)
    noexcept (std::is_nothrow_swappable_v<Hash>
        && std::is_nothrow_swappable_v<KeyEqual>
        && std::is_nothrow_swappable_v<Allocator>)
    {
        using std::swap;
        swap(m_buckets, other.m_buckets);
        swap(m_bucket_count, other.m_bucket_count);
        swap(m_size, other.m_size);
        swap(m_hash, other.m_hash);
        swap(m_equal, other.m_equal);
        swap(m_alloc, other.m_alloc);
        swap(m_max_load_factor, other.m_max_load_factor);
    }
public:
    constexpr iterator find(const key_type& key)
    {
        return s_to_iterator(find_const_(key));
    }
    constexpr const_iterator find(const key_type& key) const
    {
        return find_const_(key);
    }
    constexpr size_type count(const key_type& key) const
    {
        return (find_const_(key).m_node == nullptr) ? 0 : 1;
    }
    constexpr bool contains(const key_type& key) const
    {
        return find_const_(key).m_node != nullptr;
    }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key)
    {
        const const_iterator first = find_const_(key);
        if (first.m_node == nullptr)
            return { end(), end() };
        const_iterator last = first;
        ++last;
        return{ s_to_iterator(first), s_to_iterator(last) };
    }
    constexpr std::pair<const_iterator, const_iterator> equal_range(const key_type& key) const
    {
        const const_iterator first = find_const_(key);
        if (first.m_node == nullptr)
            return { cend(), cend() };
        const_iterator last = first;
        ++last;
        return{ first, last };
    }
public:
    constexpr size_type bucket_count() const noexcept { return m_bucket_count; }
    constexpr size_type max_bucket_count() const noexcept
    {
        return std::numeric_limits<size_type>::max() / sizeof(node_type*);
    }
    constexpr size_type bucket_size(const size_type index) const
    {
        assert(index < m_bucket_count);
        node_type* const* bucket = m_buckets + index;
        size_type count = 0;
        for (const node_type* node = *bucket; node != nullptr; node = node->m_next)
            ++count;
        return count;
    }
    constexpr size_type bucket(const key_type& key) const
    {
        return bucket_index_(key);
    }
    constexpr float load_factor() const noexcept
    {
        return static_cast<float>(m_size) / static_cast<float>(m_bucket_count);
    }
    constexpr float max_load_factor() const noexcept { return m_max_load_factor; }
    constexpr void max_load_factor(const float value)
    {
        assert(value > 0.0f);
        m_max_load_factor = value;
        if (load_factor() > value)
            rehash(0);
    }
    constexpr void rehash(const size_type count)
    {
        const size_type minimum = minimum_bucket_count_();
        const size_type target = s_next_power_of_two((count > minimum) ? count : minimum);
        if (target == m_bucket_count)
            return;
        node_type** buckets = allocate_buckets_(target);
        for (size_type index = 0; index < m_bucket_count; ++index)
        {
            node_type* node = m_buckets[index];
            while (node != nullptr)
            {
                node_type* next = node->m_next;
                const size_type new_index = m_hash(key_of_(static_cast<const_reference>(*node))) & (target - 1);
                s_link_at_head(buckets + new_index, *node);
                node = next;
            }
        }
        deallocate_buckets_(m_buckets, m_bucket_count);
        m_buckets = buckets;
        m_bucket_count = target;
    }
    constexpr void reserve(const size_type count)
    {
        if (static_cast<double>(count) > static_cast<double>(m_bucket_count) * static_cast<double>(m_max_load_factor))
        {
            const double required = static_cast<double>(count) / static_cast<double>(m_max_load_factor);
            size_type buckets = static_cast<size_type>(required);
            if (static_cast<double>(buckets) < required)
                ++buckets;
            rehash(buckets);
        }
    }
public:
    constexpr hasher hash_function() const { return m_hash; }
    constexpr key_equal key_eq() const { return m_equal; }
    constexpr allocator_type get_allocator() const noexcept { return m_alloc; }
private:
    constexpr const_iterator cbegin_() const noexcept
    {
        node_type** bucket = m_buckets;
        node_type** end = m_buckets + m_bucket_count;
        while (bucket != end && *bucket == nullptr)
            ++bucket;
        if (bucket == end)
            return const_iterator{ nullptr, end, end };
        return const_iterator{ *bucket, bucket, end };
    }
    constexpr const_iterator cend_() const noexcept
    {
        node_type** end = m_buckets + m_bucket_count;
        return const_iterator{ nullptr, end, end };
    }
    static constexpr iterator s_to_iterator(const const_iterator& position) noexcept
    {
        return iterator{
            const_cast<node_type*>(position.m_node),
            position.m_bucket,
            position.m_bucket_end
        };
    }
    static constexpr node_type** s_buckets_end_of(node_type** buckets, const size_type count) noexcept
    {
        return buckets + count;
    }
    constexpr node_type** buckets_end_() noexcept
    {
        return s_buckets_end_of(m_buckets, m_bucket_count);
    }
    constexpr decltype(auto) key_of_(const_reference value) const
    {
        return std::invoke(KeyOfValue, value);
    }
    constexpr size_type bucket_index_(const key_type& key) const
    {
        return m_hash(key) & (m_bucket_count - 1);
    }
    constexpr bool has_key_(const size_type index, const key_type& key) const
    {
        node_type* const* bucket = m_buckets + index;
        for (const node_type* node = *bucket; node != nullptr; node = node->m_next)
        {
            if (m_equal(key_of_(static_cast<const_reference>(*node)), key))
                return true;
        }
        return false;
    }
    constexpr const_iterator find_const_(const key_type& key) const
    {
        const size_type index = bucket_index_(key);
        node_type** bucket = m_buckets + index;
        node_type** end = m_buckets + m_bucket_count;
        for (const node_type* node = *bucket; node != nullptr; node = node->m_next)
        {
            if (m_equal(key_of_(static_cast<const_reference>(*node)), key))
                return const_iterator{ node, bucket, end };
        }
        return const_iterator{ nullptr, end, end };
    }
    constexpr size_type minimum_bucket_count_() const
    {
        const double required = static_cast<double>(m_size) / static_cast<double>(m_max_load_factor);
        size_type count = static_cast<size_type>(required);
        if (static_cast<double>(count) < required)
            ++count;
        return (count == 0) ? 1 : count;
    }
    static constexpr size_type s_next_power_of_two(size_type value) noexcept
    {
        size_type result = 1;
        while (result < value && result <= (std::numeric_limits<size_type>::max() >> 1))
            result <<= 1;
        return result;
    }
    static constexpr void s_link_at_head(node_type** bucket, node_type& node) noexcept
    {
        node.m_next = *bucket;
        node.m_pprev = &node;
        if (node.m_next != nullptr)
            node.m_next->m_pprev = &node;
        *bucket = &node;
    }
    constexpr void unlink_(node_type& node, node_type** bucket) noexcept
    {
        if (node.m_pprev == &node)
        {
            *bucket = node.m_next;
            if (node.m_next != nullptr)
                node.m_next->m_pprev = node.m_next;
        }
        else
        {
            node.m_pprev->m_next = node.m_next;
            if (node.m_next != nullptr)
                node.m_next->m_pprev = node.m_pprev;
        }
        node.m_next = nullptr;
        node.m_pprev = nullptr;
        --m_size;
    }
    constexpr node_type** allocate_buckets_(const size_type count) const
    {
        bucket_allocator allocator { m_alloc };
        node_type** buckets = bucket_allocator_traits::allocate(allocator, count);
        for (size_type index = 0; index < count; ++index)
            bucket_allocator_traits::construct(allocator, buckets + index, nullptr);
        return buckets;
    }
    constexpr void deallocate_buckets_(node_type** buckets, const size_type count) const noexcept
    {
        bucket_allocator allocator { m_alloc };
        for (size_type index = 0; index < count; ++index)
            bucket_allocator_traits::destroy(allocator, buckets + index);
        bucket_allocator_traits::deallocate(allocator, buckets, count);
    }
};

template <
    typename Tag, typename T, auto KeyOfValue, typename Hash, typename KeyEqual, typename Allocator
>
constexpr void swap(
    intrusive_map_T<Tag, T, KeyOfValue, Hash, KeyEqual, Allocator>& lhs,
    intrusive_map_T<Tag, T, KeyOfValue, Hash, KeyEqual, Allocator>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

template <
    typename Tag, typename T, auto KeyOfValue, typename Hash, typename KeyEqual, typename Allocator
>
requires (requires (const T& lhs_value, const T& rhs_value) { lhs_value == rhs_value; })
constexpr bool operator==(
    const intrusive_map_T<Tag, T, KeyOfValue, Hash, KeyEqual, Allocator>& lhs,
    const intrusive_map_T<Tag, T, KeyOfValue, Hash, KeyEqual, Allocator>& rhs
)
{
    if (lhs.size() != rhs.size())
        return false;
    for (const T& value : lhs)
    {
        const auto position = rhs.find(std::invoke(KeyOfValue, value));
        if (position == rhs.end() || !(*position == value))
            return false;
    }
    return true;
}
}

namespace unennhexium
{
template <typename Tag>
using intrusive_map_node = ::unennhexium_internal::intrusive_map_node_T<Tag>;
template <
    typename Tag, typename T, auto KeyOfValue,
    typename Hash = std::hash<::unennhexium_internal::intrusive_map_detail::key_type_t<T, KeyOfValue>>,
    typename KeyEqual = std::equal_to<::unennhexium_internal::intrusive_map_detail::key_type_t<T, KeyOfValue>>,
    typename Allocator = std::allocator<T>
>
using intrusive_map = ::unennhexium_internal::intrusive_map_T<Tag, T, KeyOfValue, Hash, KeyEqual, Allocator>;
}

#endif
