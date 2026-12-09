// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_HIVE_HXX
#define UNENNHEXIUM_UNENNHEXIUM_HIVE_HXX
#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <new>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace unennhexium_internal
{
template <typename T>
struct hive_slot_T;

template <typename T>
struct hive_block_T;

// MARK: hive_limits_T
struct hive_limits_T
{
    size_t min;
    size_t max;
    constexpr hive_limits_T(const size_t minimum, const size_t maximum) noexcept :
        min{ minimum }, max{ maximum } {}
};

inline constexpr size_t hive_default_first_block_capacity = 4;

template <
    typename T,
    size_t FirstBlockCapacity = hive_default_first_block_capacity,
    typename Allocator = std::allocator<T>
>
class hive_T;

template <typename T, typename Allocator, bool Const>
class hive_iterator_T;

// MARK: hive_slot_T
template <typename T>
struct hive_slot_T
{
    alignas(T) std::byte storage[sizeof(T)];
    hive_block_T<T>* owner { nullptr };
    hive_slot_T* next_free { nullptr };
    bool occupied { false };
};

// MARK: hive_block_T
template <typename T>
struct hive_block_T
{
    hive_block_T* next { nullptr };
    hive_block_T* prev { nullptr };
    hive_slot_T<T>* slots { nullptr };
    size_t capacity { 0 };
    size_t used { 0 };
    size_t size { 0 };
    size_t order { 0 };
};

// MARK: hive_iterator_T
template <typename T, typename Allocator, bool Const>
class hive_iterator_T
{
public:
    using block_type = hive_block_T<T>;
    using slot_type = hive_slot_T<T>;
private:
    using block_pointer = std::conditional_t<Const, const block_type*, block_type*>;
    block_pointer m_block { nullptr };
    size_t m_index { 0 };
    hive_iterator_T(block_pointer block, const size_t index) noexcept :
        m_block{ block }, m_index{ index } {}
public:
    using iterator_concept = std::bidirectional_iterator_tag;
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using reference = std::conditional_t<Const, const T&, T&>;
    using pointer = std::conditional_t<Const, const T*, T*>;
public:
    hive_iterator_T() noexcept = default;
    template <bool OtherConst>
    requires (Const && (!OtherConst))
    hive_iterator_T(const hive_iterator_T<T, Allocator, OtherConst>& other) noexcept :
        m_block{ other.m_block }, m_index{ other.m_index } {}
    reference operator*() const noexcept
    {
        return *std::launder(reinterpret_cast<pointer>(slot_pointer_()->storage));
    }
    pointer operator->() const noexcept
    {
        return std::launder(reinterpret_cast<pointer>(slot_pointer_()->storage));
    }
    hive_iterator_T& operator++() noexcept
    {
        ++m_index;
        while (true)
        {
            if (is_sentinel_())
            {
                m_index = 0;
                return *this;
            }
            while (m_index < m_block->used && (!m_block->slots[m_index].occupied))
                ++m_index;
            if (m_index < m_block->used)
                return *this;
            m_block = m_block->next;
            m_index = 0;
        }
    }
    hive_iterator_T operator++(int) noexcept
    {
        const hive_iterator_T copy { *this };
        ++(*this);
        return copy;
    }
    hive_iterator_T& operator--() noexcept
    {
        if (is_sentinel_())
        {
            m_block = m_block->prev;
            if (is_sentinel_())
                return *this;
            m_index = m_block->used;
        }
        while (true)
        {
            while (m_index > 0)
            {
                --m_index;
                if (m_block->slots[m_index].occupied)
                    return *this;
            }
            m_block = m_block->prev;
            if (is_sentinel_())
                return *this;
            m_index = m_block->used;
        }
    }
    hive_iterator_T operator--(int) noexcept
    {
        const hive_iterator_T copy { *this };
        --(*this);
        return copy;
    }
    friend bool operator==(
        const hive_iterator_T& lhs,
        const hive_iterator_T& rhs
    ) noexcept
    {
        return lhs.m_block == rhs.m_block && lhs.m_index == rhs.m_index;
    }
    friend std::strong_ordering operator<=>(
        const hive_iterator_T& lhs,
        const hive_iterator_T& rhs
    ) noexcept
    {
        if (lhs.m_block == rhs.m_block)
            return lhs.m_index <=> rhs.m_index;
        return lhs.m_block->order <=> rhs.m_block->order;
    }
private:
    bool is_sentinel_() const noexcept { return m_block->slots == nullptr; }
    auto slot_pointer_() const noexcept
    {
        if constexpr (Const)
            return static_cast<const slot_type*>(m_block->slots) + m_index;
        else
            return m_block->slots + m_index;
    }
    template <typename, typename, bool> friend class hive_iterator_T;
    template <typename, size_t, typename> friend class hive_T;
};

// MARK: hive_T
template <typename T, size_t FirstBlockCapacity, typename Allocator>
class hive_T final
{
    static_assert(
        !std::is_const_v<T>,
        "unennhexium::hive requires a non-const element type"
    );
    static_assert(
        !std::is_reference_v<T>,
        "unennhexium::hive requires an object type"
    );
    static_assert(
        FirstBlockCapacity > 0,
        "unennhexium::hive requires a first block capacity greater than 0"
    );
public:
    using value_type = T;
    using allocator_type = Allocator;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using pointer = typename std::allocator_traits<allocator_type>::pointer;
    using const_pointer = typename std::allocator_traits<allocator_type>::const_pointer;
    using reference = value_type&;
    using const_reference = const value_type&;
    using node_type = hive_slot_T<T>;
    using block_type = hive_block_T<T>;
    using iterator = hive_iterator_T<T, Allocator, false>;
    using const_iterator = hive_iterator_T<T, Allocator, true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
private:
    using allocator_traits = std::allocator_traits<allocator_type>;
    static_assert(
        std::is_same_v<typename allocator_traits::value_type, value_type>,
        "unennhexium::hive requires an allocator whose value_type matches the element type"
    );
    static_assert(
        std::is_same_v<pointer, value_type*>,
        "unennhexium::hive requires an allocator whose pointer type is value_type*"
    );
    static_assert(
        std::is_same_v<const_pointer, const value_type*>,
        "unennhexium::hive requires an allocator whose const_pointer type is const value_type*"
    );
    using block_allocator = typename allocator_traits::template rebind_alloc<block_type>;
    using block_allocator_traits = std::allocator_traits<block_allocator>;
    using slot_allocator = typename allocator_traits::template rebind_alloc<node_type>;
    using slot_allocator_traits = std::allocator_traits<slot_allocator>;
    static constexpr size_type s_initial_block_capacity = FirstBlockCapacity;
    static constexpr size_type s_hard_max_block_capacity =
        std::numeric_limits<size_type>::max() / sizeof(node_type);
private:
    [[no_unique_address]] allocator_type m_alloc {};
    block_type m_sentinel {};
    block_type* m_append_block { nullptr };
    node_type* m_free_head { nullptr };
    node_type* m_free_tail { nullptr };
    size_type m_size { 0 };
    size_type m_capacity { 0 };
    size_type m_next_block_order { 0 };
    hive_limits_T m_limits { s_initial_block_capacity, s_hard_max_block_capacity };
public:
    hive_T() noexcept (std::is_nothrow_default_constructible_v<allocator_type>) { reset_(); }
    explicit hive_T(const allocator_type& alloc) noexcept : m_alloc{ alloc } { reset_(); }
    explicit hive_T(const hive_limits_T block_limits) : hive_T{ block_limits, allocator_type{} } {}
    hive_T(const hive_limits_T block_limits, const allocator_type& alloc) : m_alloc{ alloc }
    {
        reset_();
        m_limits = validated_limits_(block_limits);
    }
    explicit hive_T(const size_type count, const allocator_type& alloc = allocator_type()) : m_alloc{ alloc }
    {
        reset_();
        append_defaults_(count);
    }
    hive_T(const size_type count, const hive_limits_T block_limits, const allocator_type& alloc = allocator_type()) :
        m_alloc{ alloc }
    {
        reset_();
        m_limits = validated_limits_(block_limits);
        append_defaults_(count);
    }
    hive_T(const size_type count, const T& value, const allocator_type& alloc = allocator_type()) : m_alloc{ alloc }
    {
        reset_();
        append_copies_(count, value);
    }
    hive_T(
        const size_type count,
        const T& value,
        const hive_limits_T block_limits,
        const allocator_type& alloc = allocator_type()
    ) : m_alloc{ alloc }
    {
        reset_();
        m_limits = validated_limits_(block_limits);
        append_copies_(count, value);
    }
    template <std::input_iterator InputIt>
    hive_T(InputIt first, InputIt last, const allocator_type& alloc = allocator_type()) : m_alloc{ alloc }
    {
        reset_();
        insert_range_(first, last);
    }
    template <std::input_iterator InputIt>
    hive_T(
        InputIt first,
        InputIt last,
        const hive_limits_T block_limits,
        const allocator_type& alloc = allocator_type()
    ) : m_alloc{ alloc }
    {
        reset_();
        m_limits = validated_limits_(block_limits);
        insert_range_(first, last);
    }
#if defined(__cpp_lib_containers_ranges)
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, T>)
    hive_T(std::from_range_t, Range&& range, const allocator_type& alloc = allocator_type()) : m_alloc{ alloc }
    {
        reset_();
        insert_range_values_(std::forward<Range>(range));
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, T>)
    hive_T(
        std::from_range_t,
        Range&& range,
        const hive_limits_T block_limits,
        const allocator_type& alloc = allocator_type()
    ) : m_alloc{ alloc }
    {
        reset_();
        m_limits = validated_limits_(block_limits);
        insert_range_values_(std::forward<Range>(range));
    }
#endif
    hive_T(const hive_T& other) : hive_T{ allocator_traits::select_on_container_copy_construction(other.m_alloc) }
    {
        m_limits = other.m_limits;
        copy_from_(other);
    }
    hive_T(const hive_T& other, const allocator_type& alloc) : hive_T{ alloc }
    {
        m_limits = other.m_limits;
        copy_from_(other);
    }
    hive_T(hive_T&& other) noexcept (std::is_nothrow_move_constructible_v<allocator_type>) : m_alloc{ std::move(other.m_alloc) }
    {
        steal_from_(other);
    }
    hive_T(hive_T&& other, const allocator_type& alloc) : hive_T{ alloc }
    {
        if (m_alloc == other.m_alloc)
        {
            steal_from_(other);
        }
        else
        {
            m_limits = other.m_limits;
            move_from_(other);
        }
    }
    hive_T(std::initializer_list<T> values) { reset_(); insert_range_(values.begin(), values.end()); }
    hive_T(std::initializer_list<T> values, const allocator_type& alloc) : hive_T{ alloc }
    {
        insert_range_(values.begin(), values.end());
    }
    hive_T(
        std::initializer_list<T> values,
        const hive_limits_T block_limits,
        const allocator_type& alloc = allocator_type()
    ) : hive_T{ block_limits, alloc }
    {
        insert_range_(values.begin(), values.end());
    }
    ~hive_T() { release_blocks_(); }
    hive_T& operator=(const hive_T& other)
    {
        if (this == &other)
            return *this;
        if constexpr (allocator_traits::propagate_on_container_copy_assignment::value)
        {
            release_blocks_();
            m_alloc = other.m_alloc;
        }
        else
        {
            clear();
        }
        copy_from_(other);
        return *this;
    }
    hive_T& operator=(hive_T&& other)
    noexcept ((allocator_traits::propagate_on_container_move_assignment::value
        && std::is_nothrow_move_assignable_v<allocator_type>)
        || allocator_traits::is_always_equal::value)
    {
        if (this == &other)
            return *this;
        if constexpr (allocator_traits::propagate_on_container_move_assignment::value)
        {
            release_blocks_();
            m_alloc = std::move(other.m_alloc);
            steal_from_(other);
        }
        else if constexpr (allocator_traits::is_always_equal::value)
        {
            release_blocks_();
            steal_from_(other);
        }
        else
        {
            if (m_alloc == other.m_alloc)
            {
                release_blocks_();
                steal_from_(other);
            }
            else
            {
                clear();
                move_from_(other);
            }
        }
        return *this;
    }
    hive_T& operator=(std::initializer_list<T> values)
    {
        clear();
        insert_range_(values.begin(), values.end());
        return *this;
    }
public:
    allocator_type get_allocator() const noexcept { return m_alloc; }
public:
    iterator begin() noexcept
    {
        block_type* block = m_sentinel.next;
        while (block != &m_sentinel)
        {
            for (size_type index = 0; index < block->used; ++index)
            {
                if (block->slots[index].occupied)
                    return iterator{ block, index };
            }
            block = block->next;
        }
        return end();
    }
    const_iterator begin() const noexcept
    {
        const block_type* block = m_sentinel.next;
        while (block != &m_sentinel)
        {
            for (size_type index = 0; index < block->used; ++index)
            {
                if (block->slots[index].occupied)
                    return const_iterator{ block, index };
            }
            block = block->next;
        }
        return end();
    }
    const_iterator cbegin() const noexcept { return begin(); }
    iterator end() noexcept { return iterator{ &m_sentinel, 0 }; }
    const_iterator end() const noexcept { return const_iterator{ &m_sentinel, 0 }; }
    const_iterator cend() const noexcept { return end(); }
    reverse_iterator rbegin() noexcept { return reverse_iterator{ end() }; }
    const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{ end() }; }
    const_reverse_iterator crbegin() const noexcept { return rbegin(); }
    reverse_iterator rend() noexcept { return reverse_iterator{ begin() }; }
    const_reverse_iterator rend() const noexcept { return const_reverse_iterator{ begin() }; }
    const_reverse_iterator crend() const noexcept { return rend(); }
public:
    bool empty() const noexcept { return m_size == 0; }
    size_type size() const noexcept { return m_size; }
    size_type max_size() const noexcept { return allocator_traits::max_size(m_alloc); }
    size_type capacity() const noexcept { return m_capacity; }
    void reserve(const size_type count)
    {
        if (count <= m_capacity)
            return;
        if (count > max_size())
            throw std::length_error{ "unennhexium::hive::reserve: count exceeds max_size()" };
        while (m_capacity < count)
        {
            block_type* block = create_block_(next_block_capacity_());
            if (is_sentinel_(m_append_block))
                m_append_block = block;
        }
    }
    void shrink_to_fit() { trim_capacity(); }
    void trim_capacity() noexcept
    {
        block_type* block = m_sentinel.next;
        while (block != &m_sentinel)
        {
            block_type* next = block->next;
            if (block->size == 0)
                free_block_(block);
            block = next;
        }
        rebuild_free_list_();
        m_append_block = first_not_full_block_();
    }
    void trim_capacity(const size_type count) noexcept
    {
        if (count >= m_capacity)
            return;
        block_type* block = m_sentinel.prev;
        while (block != &m_sentinel)
        {
            block_type* prev = block->prev;
            if ((block->size == 0) && (m_capacity - block->capacity >= count))
                free_block_(block);
            block = prev;
        }
        rebuild_free_list_();
        m_append_block = first_not_full_block_();
    }
    constexpr hive_limits_T block_capacity_limits() const noexcept { return m_limits; }
    static constexpr hive_limits_T block_capacity_default_limits() noexcept
    {
        return hive_limits_T{ s_initial_block_capacity, s_hard_max_block_capacity };
    }
    static constexpr hive_limits_T block_capacity_hard_limits() noexcept
    {
        return hive_limits_T{ 1, s_hard_max_block_capacity };
    }
    static constexpr bool is_within_hard_limits(const hive_limits_T block_limits) noexcept
    {
        const hive_limits_T hard = block_capacity_hard_limits();
        return (hard.min <= block_limits.min) && (block_limits.min <= block_limits.max)
            && (block_limits.max <= hard.max);
    }
    void reshape(const hive_limits_T block_limits)
    {
        const hive_limits_T limits = validated_limits_(block_limits);
        if ((limits.min == m_limits.min) && (limits.max == m_limits.max))
            return;
        if (blocks_within_limits_(limits))
        {
            m_limits = limits;
            return;
        }
        hive_T temp{ limits, m_alloc };
        for (T& value : *this)
            temp.emplace(std::move(value));
        release_blocks_();
        steal_from_(temp);
    }
public:
    template <typename... Args>
    iterator emplace(Args&&... args)
    {
        return emplace_impl_<true>(std::forward<Args>(args)...);
    }
    template <typename... Args>
    iterator emplace_hint(const_iterator hint, Args&&... args)
    {
        (void)hint;
        return emplace(std::forward<Args>(args)...);
    }
    iterator insert(const T& value) { return emplace(value); }
    iterator insert(T&& value) { return emplace(std::move(value)); }
    iterator insert(const_iterator hint, const T& value)
    {
        (void)hint;
        return emplace(value);
    }
    iterator insert(const_iterator hint, T&& value)
    {
        (void)hint;
        return emplace(std::move(value));
    }
    void insert(std::initializer_list<T> values) { insert_range_(values.begin(), values.end()); }
    void insert(const size_type count, const T& value)
    {
        for (size_type index = 0; index < count; ++index)
            emplace(value);
    }
    template <std::input_iterator InputIt>
    void insert(InputIt first, InputIt last) { insert_range_(first, last); }
    template <std::ranges::input_range Range>
    void insert_range(Range&& range) { insert_range_values_(std::forward<Range>(range)); }
    template <std::input_iterator InputIt>
    void insert_range(InputIt first, InputIt last) { insert_range_(first, last); }
    iterator erase(const_iterator position)
    {
        block_type* block = const_cast<block_type*>(position.m_block);
        const size_type index = position.m_index;
        assert((!is_sentinel_(block)) && (block->slots[index].occupied));
        const_iterator next = position;
        ++next;
        allocator_traits::destroy(m_alloc, element_pointer_(block->slots + index));
        free_node_(block->slots + index, block);
        --block->size;
        --m_size;
        return iterator{ const_cast<block_type*>(next.m_block), next.m_index };
    }
    iterator erase(const_iterator first, const_iterator last)
    {
        const_iterator position = first;
        while (position != last)
            position = erase(position);
        return iterator{ const_cast<block_type*>(last.m_block), last.m_index };
    }
    iterator erase(const pointer element) { return erase(get_iterator(element)); }
    iterator erase(const const_pointer element) { return erase(get_iterator(element)); }
    void swap(hive_T& other)
    noexcept (allocator_traits::is_always_equal::value
        || allocator_traits::propagate_on_container_swap::value)
    {
        if (this == &other)
            return;
        if constexpr (allocator_traits::propagate_on_container_swap::value)
        {
            using std::swap;
            swap(m_alloc, other.m_alloc);
        }
        else
        {
            assert(m_alloc == other.m_alloc);
        }
        swap_blocks_(other);
    }
    void clear() noexcept
    {
        block_type* block = m_sentinel.next;
        while (block != &m_sentinel)
        {
            for (size_type index = 0; index < block->used; ++index)
            {
                node_type& node = block->slots[index];
                if (node.occupied)
                {
                    allocator_traits::destroy(m_alloc, element_pointer_(&node));
                    node.occupied = false;
                }
            }
            block->used = 0;
            block->size = 0;
            block = block->next;
        }
        m_size = 0;
        m_free_head = nullptr;
        m_free_tail = nullptr;
        m_append_block = (m_sentinel.next == &m_sentinel) ? &m_sentinel : m_sentinel.next;
    }
public:
    void assign(const size_type count, const T& value)
    {
        clear();
        append_copies_(count, value);
    }
    template <std::input_iterator InputIt>
    void assign(InputIt first, InputIt last)
    {
        clear();
        insert_range_(first, last);
    }
    void assign(std::initializer_list<T> values)
    {
        clear();
        insert_range_(values.begin(), values.end());
    }
    template <std::ranges::input_range Range>
    void assign_range(Range&& range)
    {
        clear();
        insert_range_values_(std::forward<Range>(range));
    }
public:
    void splice(hive_T& other) { splice_impl_(other); }
    void splice(hive_T&& other) { splice_impl_(other); }
    template <typename BinaryPredicate = std::equal_to<T>>
    size_type unique(BinaryPredicate binary_pred = BinaryPredicate())
    {
        if (empty())
            return 0;
        size_type erased = 0;
        iterator previous = begin();
        iterator position = previous;
        ++position;
        while (position != end())
        {
            if (binary_pred(*position, *previous))
            {
                position = erase(position);
                ++erased;
            }
            else
            {
                previous = position;
                ++position;
            }
        }
        return erased;
    }
    template <typename Compare = std::less<T>>
    void sort(Compare comp = Compare())
    {
        const size_type count = m_size;
        if (count < 2)
            return;
        std::vector<T*> elements;
        elements.reserve(count);
        for (T& value : *this)
            elements.push_back(&value);
        std::vector<size_type> rank(count);
        for (size_type index = 0; index < count; ++index)
            rank[index] = index;
        std::sort(
            rank.begin(),
            rank.end(),
            [&elements, &comp](const size_type lhs, const size_type rhs)
            {
                return comp(*elements[lhs], *elements[rhs]);
            }
        );
        std::vector<size_type> target(count);
        for (size_type index = 0; index < count; ++index)
            target[rank[index]] = index;
        using std::swap;
        for (size_type index = 0; index < count; ++index)
        {
            while (target[index] != index)
            {
                const size_type next = target[index];
                swap(*elements[index], *elements[next]);
                swap(target[index], target[next]);
            }
        }
    }
    iterator get_iterator(const const_pointer element) noexcept
    {
        node_type* node = slot_pointer_of_(element);
        block_type* block = node->owner;
        assert((block != nullptr) && (!is_sentinel_(block)) && (node->occupied));
        return iterator{ block, static_cast<size_type>(node - block->slots) };
    }
    const_iterator get_iterator(const const_pointer element) const noexcept
    {
        node_type* node = slot_pointer_of_(element);
        block_type* block = node->owner;
        assert((block != nullptr) && (!is_sentinel_(block)) && (node->occupied));
        return const_iterator{ block, static_cast<size_type>(node - block->slots) };
    }
public:
    reference front()
    {
        assert(!empty());
        return *begin();
    }
    const_reference front() const
    {
        assert(!empty());
        return *begin();
    }
    reference back()
    {
        assert(!empty());
        iterator position = end();
        --position;
        return *position;
    }
    const_reference back() const
    {
        assert(!empty());
        const_iterator position = end();
        --position;
        return *position;
    }
    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }
    template <typename... Args>
    reference emplace_back(Args&&... args)
    {
        return *emplace_impl_<false>(std::forward<Args>(args)...);
    }
    void pop_back()
    {
        assert(!empty());
        iterator position = end();
        --position;
        erase(position);
    }
private:
    static bool is_sentinel_(const block_type* block) noexcept { return block->slots == nullptr; }
    static T* element_pointer_(node_type* node) noexcept
    {
        return std::launder(reinterpret_cast<T*>(node->storage));
    }
    static const T* element_pointer_(const node_type* node) noexcept
    {
        return std::launder(reinterpret_cast<const T*>(node->storage));
    }
    static bool is_within_limits_(const size_type block_capacity, const hive_limits_T limits) noexcept
    {
        return (limits.min <= block_capacity) && (block_capacity <= limits.max);
    }
    static hive_limits_T validated_limits_(const hive_limits_T block_limits) noexcept
    {
        assert(is_within_hard_limits(block_limits));
        const hive_limits_T hard = block_capacity_hard_limits();
        const size_type minimum = (block_limits.min < hard.min) ? hard.min : block_limits.min;
        size_type maximum = (block_limits.max > hard.max) ? hard.max : block_limits.max;
        if (maximum < minimum)
            maximum = minimum;
        return hive_limits_T{ minimum, maximum };
    }
    static node_type* slot_pointer_of_(const const_pointer element) noexcept
    {
        assert(element != nullptr);
        return std::launder(reinterpret_cast<node_type*>(const_cast<value_type*>(element)));
    }
    void reset_() noexcept
    {
        m_sentinel.next = &m_sentinel;
        m_sentinel.prev = &m_sentinel;
        m_sentinel.slots = nullptr;
        m_sentinel.capacity = 0;
        m_sentinel.used = 0;
        m_sentinel.size = 0;
        m_sentinel.order = std::numeric_limits<size_type>::max();
        m_append_block = &m_sentinel;
        m_free_head = nullptr;
        m_free_tail = nullptr;
        m_size = 0;
        m_capacity = 0;
        m_next_block_order = 0;
    }
    size_type next_block_capacity_() const noexcept
    {
        const size_type growth = (m_capacity == 0) ? s_initial_block_capacity : m_capacity;
        const size_type minimum = m_limits.min;
        const size_type maximum = m_limits.max;
        return std::clamp(growth, minimum, maximum);
    }
    bool blocks_within_limits_(const hive_limits_T limits) const noexcept
    {
        for (const block_type* block = m_sentinel.next; block != &m_sentinel; block = block->next)
        {
            if (!is_within_limits_(block->capacity, limits))
                return false;
        }
        return true;
    }
    block_type* create_block_(const size_type capacity)
    {
        assert(is_within_limits_(capacity, m_limits));
        block_allocator block_alloc { m_alloc };
        block_type* block = block_allocator_traits::allocate(block_alloc, 1);
        std::construct_at(block);
        slot_allocator slot_alloc { m_alloc };
        try
        {
            block->slots = slot_allocator_traits::allocate(slot_alloc, capacity);
        }
        catch (...)
        {
            std::destroy_at(block);
            block_allocator_traits::deallocate(block_alloc, block, 1);
            throw;
        }
        block->capacity = capacity;
        for (size_type index = 0; index < capacity; ++index)
            std::construct_at(block->slots + index);
        block->prev = m_sentinel.prev;
        block->next = &m_sentinel;
        m_sentinel.prev->next = block;
        m_sentinel.prev = block;
        block->order = m_next_block_order;
        ++m_next_block_order;
        m_capacity += capacity;
        return block;
    }
    void free_block_(block_type* block) noexcept
    {
        block->prev->next = block->next;
        block->next->prev = block->prev;
        m_capacity -= block->capacity;
        slot_allocator slot_alloc { m_alloc };
        for (size_type index = 0; index < block->capacity; ++index)
            std::destroy_at(block->slots + index);
        slot_allocator_traits::deallocate(slot_alloc, block->slots, block->capacity);
        block_allocator block_alloc { m_alloc };
        std::destroy_at(block);
        block_allocator_traits::deallocate(block_alloc, block, 1);
    }
    void destroy_elements_(block_type* block) noexcept
    {
        for (size_type index = 0; index < block->used; ++index)
        {
            node_type& node = block->slots[index];
            if (node.occupied)
            {
                allocator_traits::destroy(m_alloc, element_pointer_(&node));
                node.occupied = false;
            }
        }
    }
    void release_blocks_() noexcept
    {
        block_type* block = m_sentinel.next;
        while (block != &m_sentinel)
        {
            block_type* next = block->next;
            destroy_elements_(block);
            free_block_(block);
            block = next;
        }
        reset_();
    }
    void copy_from_(const hive_T& other)
    {
        for (const T& value : other)
            emplace(value);
    }
    void move_from_(hive_T& other)
    {
        for (T& value : other)
            emplace(std::move(value));
        other.clear();
    }
    void steal_from_(hive_T& other) noexcept
    {
        reset_();
        m_limits = other.m_limits;
        m_next_block_order = other.m_next_block_order;
        if (other.m_sentinel.next == &other.m_sentinel)
            return;
        m_sentinel.next = other.m_sentinel.next;
        m_sentinel.prev = other.m_sentinel.prev;
        m_sentinel.next->prev = &m_sentinel;
        m_sentinel.prev->next = &m_sentinel;
        m_size = other.m_size;
        m_capacity = other.m_capacity;
        m_free_head = other.m_free_head;
        m_free_tail = other.m_free_tail;
        m_append_block = is_sentinel_(other.m_append_block) ? &m_sentinel : other.m_append_block;
        other.reset_();
    }
    void swap_blocks_(hive_T& other) noexcept
    {
        const bool this_empty = (m_sentinel.next == &m_sentinel);
        const bool other_empty = (other.m_sentinel.next == &other.m_sentinel);
        block_type* this_first = m_sentinel.next;
        block_type* this_last = m_sentinel.prev;
        block_type* other_first = other.m_sentinel.next;
        block_type* other_last = other.m_sentinel.prev;
        if (other_empty)
        {
            m_sentinel.next = &m_sentinel;
            m_sentinel.prev = &m_sentinel;
        }
        else
        {
            m_sentinel.next = other_first;
            m_sentinel.prev = other_last;
            other_first->prev = &m_sentinel;
            other_last->next = &m_sentinel;
        }
        if (this_empty)
        {
            other.m_sentinel.next = &other.m_sentinel;
            other.m_sentinel.prev = &other.m_sentinel;
        }
        else
        {
            other.m_sentinel.next = this_first;
            other.m_sentinel.prev = this_last;
            this_first->prev = &other.m_sentinel;
            this_last->next = &other.m_sentinel;
        }
        block_type* this_append = m_append_block;
        m_append_block = (other.m_append_block == &other.m_sentinel) ? &m_sentinel : other.m_append_block;
        other.m_append_block = (this_append == &m_sentinel) ? &other.m_sentinel : this_append;
        const size_type size = m_size;
        m_size = other.m_size;
        other.m_size = size;
        const size_type capacity = m_capacity;
        m_capacity = other.m_capacity;
        other.m_capacity = capacity;
        const size_type order = m_next_block_order;
        m_next_block_order = other.m_next_block_order;
        other.m_next_block_order = order;
        const hive_limits_T limits = m_limits;
        m_limits = other.m_limits;
        other.m_limits = limits;
        node_type* free_head = m_free_head;
        m_free_head = other.m_free_head;
        other.m_free_head = free_head;
        node_type* free_tail = m_free_tail;
        m_free_tail = other.m_free_tail;
        other.m_free_tail = free_tail;
    }
    block_type* first_not_full_block_() noexcept
    {
        block_type* block = m_sentinel.next;
        while (block != &m_sentinel)
        {
            if (block->used < block->capacity)
                return block;
            block = block->next;
        }
        return &m_sentinel;
    }
    void rebuild_free_list_() noexcept
    {
        m_free_head = nullptr;
        m_free_tail = nullptr;
        block_type* block = m_sentinel.next;
        while (block != &m_sentinel)
        {
            for (size_type index = 0; index < block->used; ++index)
            {
                node_type& node = block->slots[index];
                if (!node.occupied)
                {
                    node.owner = block;
                    node.next_free = m_free_head;
                    m_free_head = &node;
                    if (m_free_tail == nullptr)
                        m_free_tail = &node;
                }
            }
            block = block->next;
        }
    }
    node_type* append_node_(block_type*& block, size_type& index, bool& created)
    {
        block_type* target = m_append_block;
        while (true)
        {
            if (is_sentinel_(target))
            {
                target = create_block_(next_block_capacity_());
                m_append_block = target;
                created = true;
                break;
            }
            if (target->used < target->capacity)
                break;
            target = target->next;
            m_append_block = target;
        }
        index = target->used;
        ++target->used;
        block = target;
        return target->slots + index;
    }
    template <bool ReuseFree, typename... Args>
    iterator emplace_impl_(Args&&... args)
    {
        block_type* block = nullptr;
        size_type index = 0;
        node_type* node = nullptr;
        bool reused = false;
        bool created = false;
        block_type* previous_append_block = m_append_block;
        if constexpr (ReuseFree)
        {
            reused = (m_free_head != nullptr);
            if (reused)
            {
                node = m_free_head;
                m_free_head = node->next_free;
                if (m_free_head == nullptr)
                    m_free_tail = nullptr;
                block = node->owner;
                index = static_cast<size_type>(node - block->slots);
            }
        }
        if (!reused)
        {
            node = append_node_(block, index, created);
        }
        try
        {
            allocator_traits::construct(m_alloc, element_pointer_(node), std::forward<Args>(args)...);
        }
        catch (...)
        {
            rollback_node_(node, block, index, reused, created, previous_append_block);
            throw;
        }
        node->occupied = true;
        node->owner = block;
        ++block->size;
        ++m_size;
        return iterator{ block, index };
    }
    void rollback_node_(
        node_type* node,
        block_type* block,
        const size_type index,
        const bool reused,
        const bool created,
        block_type* previous_append_block
    ) noexcept
    {
        if (reused)
        {
            node->owner = block;
            node->next_free = m_free_head;
            m_free_head = node;
            if (m_free_tail == nullptr)
                m_free_tail = node;
        }
        else
        {
            (void)index;
            --block->used;
            if (created)
            {
                free_block_(block);
                --m_next_block_order;
            }
            m_append_block = previous_append_block;
        }
    }
    void free_node_(node_type* node, block_type* block) noexcept
    {
        node->occupied = false;
        node->owner = block;
        node->next_free = m_free_head;
        m_free_head = node;
        if (m_free_tail == nullptr)
            m_free_tail = node;
    }
    template <std::input_iterator InputIt>
    void insert_range_(InputIt first, InputIt last)
    {
        for (; first != last; ++first)
            emplace(*first);
    }
    template <std::ranges::input_range Range>
    void insert_range_values_(Range&& range)
    {
        for (auto&& value : range)
            emplace(std::forward<decltype(value)>(value));
    }
    void append_defaults_(const size_type count)
    {
        for (size_type index = 0; index < count; ++index)
            emplace_back();
    }
    void append_copies_(const size_type count, const T& value)
    {
        for (size_type index = 0; index < count; ++index)
            emplace_back(value);
    }
    void splice_impl_(hive_T& other)
    {
        if (this == &other)
            return;
        assert(m_alloc == other.m_alloc);
        for (const block_type* block = other.m_sentinel.next; block != &other.m_sentinel; block = block->next)
        {
            if ((block->size != 0) && (!is_within_limits_(block->capacity, m_limits)))
                throw std::length_error{ "unennhexium::hive::splice: active block capacity is outside the limits" };
        }
        block_type* block = other.m_sentinel.next;
        while (block != &other.m_sentinel)
        {
            block_type* next = block->next;
            if (block->size == 0)
            {
                other.free_block_(block);
            }
            else
            {
                block->prev->next = block->next;
                block->next->prev = block->prev;
                other.m_capacity -= block->capacity;
                block->prev = m_sentinel.prev;
                block->next = &m_sentinel;
                m_sentinel.prev->next = block;
                m_sentinel.prev = block;
                block->order = m_next_block_order;
                ++m_next_block_order;
                m_capacity += block->capacity;
            }
            block = next;
        }
        m_size += other.m_size;
        other.reset_();
        rebuild_free_list_();
        m_append_block = first_not_full_block_();
    }
};

// MARK: deduction guides
template <
    std::input_iterator InputIt,
    typename Allocator = std::allocator<std::iter_value_t<InputIt>>
>
hive_T(InputIt, InputIt, Allocator = Allocator())
    -> hive_T<std::iter_value_t<InputIt>, hive_default_first_block_capacity, Allocator>;

template <
    std::input_iterator InputIt,
    typename Allocator = std::allocator<std::iter_value_t<InputIt>>
>
hive_T(InputIt, InputIt, hive_limits_T, Allocator = Allocator())
    -> hive_T<std::iter_value_t<InputIt>, hive_default_first_block_capacity, Allocator>;

#if defined(__cpp_lib_containers_ranges)
template <
    std::ranges::input_range Range,
    typename Allocator = std::allocator<std::ranges::range_value_t<Range>>
>
hive_T(std::from_range_t, Range&&, Allocator = Allocator())
    -> hive_T<std::ranges::range_value_t<Range>, hive_default_first_block_capacity, Allocator>;

template <
    std::ranges::input_range Range,
    typename Allocator = std::allocator<std::ranges::range_value_t<Range>>
>
hive_T(std::from_range_t, Range&&, hive_limits_T, Allocator = Allocator())
    -> hive_T<std::ranges::range_value_t<Range>, hive_default_first_block_capacity, Allocator>;
#endif

template <typename T, size_t FirstBlockCapacity, typename Allocator>
void swap(
    hive_T<T, FirstBlockCapacity, Allocator>& lhs,
    hive_T<T, FirstBlockCapacity, Allocator>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

template <typename T, size_t FirstBlockCapacity, typename Allocator, typename U = T>
typename hive_T<T, FirstBlockCapacity, Allocator>::size_type erase(
    hive_T<T, FirstBlockCapacity, Allocator>& container,
    const U& value
)
{
    using size_type = typename hive_T<T, FirstBlockCapacity, Allocator>::size_type;
    const size_type old_size = container.size();
    for (auto position = container.begin(); position != container.end();)
    {
        if (*position == value)
            position = container.erase(position);
        else
            ++position;
    }
    return old_size - container.size();
}

template <typename T, size_t FirstBlockCapacity, typename Allocator, typename Predicate>
typename hive_T<T, FirstBlockCapacity, Allocator>::size_type erase_if(
    hive_T<T, FirstBlockCapacity, Allocator>& container,
    Predicate predicate
)
{
    using size_type = typename hive_T<T, FirstBlockCapacity, Allocator>::size_type;
    const size_type old_size = container.size();
    for (auto position = container.begin(); position != container.end();)
    {
        if (predicate(*position))
            position = container.erase(position);
        else
            ++position;
    }
    return old_size - container.size();
}
}

namespace unennhexium
{
using hive_limits = ::unennhexium_internal::hive_limits_T;

using ::unennhexium_internal::erase;
using ::unennhexium_internal::erase_if;

template <
    typename T,
    size_t FirstBlockCapacity = ::unennhexium_internal::hive_default_first_block_capacity,
    typename Allocator = std::allocator<T>
>
using hive = ::unennhexium_internal::hive_T<T, FirstBlockCapacity, Allocator>;
}

#endif
