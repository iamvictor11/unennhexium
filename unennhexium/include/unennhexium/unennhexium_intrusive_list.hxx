// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_INTRUSIVE_LIST_HXX
#define UNENNHEXIUM_UNENNHEXIUM_INTRUSIVE_LIST_HXX
#include <algorithm>
#include <cassert>
#include <compare>
#include <cstddef>
#include <functional>
#include <iterator>
#include <limits>
#include <type_traits>
#include <utility>

namespace unennhexium_internal_intrusive_list
{
template <typename Tag>
class intrusive_list_node_T;

template <typename T, typename Tag>
class intrusive_list_T;

template <typename T, typename Tag, bool Const>
class intrusive_list_iterator_T;

// MARK: intrusive_list_node_T
template <typename Tag>
class intrusive_list_node_T
{
private:
    intrusive_list_node_T* m_prev { nullptr };
    intrusive_list_node_T* m_next { nullptr };
public:
    constexpr bool is_linked() const noexcept { return m_next != nullptr; }
private:
    template <typename, typename> friend class intrusive_list_T;
    template <typename, typename, bool> friend class intrusive_list_iterator_T;
};

// MARK: intrusive_list_iterator_T
template <typename T, typename Tag, bool Const>
class intrusive_list_iterator_T
{
public:
    using node_type = intrusive_list_node_T<Tag>;
private:
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
    node_pointer m_node { nullptr };
    constexpr explicit intrusive_list_iterator_T(node_pointer node) noexcept : m_node{ node } {}
public:
    using iterator_concept = std::bidirectional_iterator_tag;
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using reference = std::conditional_t<Const, const T&, T&>;
    using pointer = std::conditional_t<Const, const T*, T*>;

    constexpr intrusive_list_iterator_T() noexcept = default;
    template <bool OtherConst>
    requires (Const && (!OtherConst))
    constexpr intrusive_list_iterator_T(const intrusive_list_iterator_T<T, Tag, OtherConst>& other) noexcept :
        m_node{ other.m_node } {}
    constexpr reference operator*() const noexcept { return static_cast<reference>(*m_node); }
    constexpr pointer operator->() const noexcept { return static_cast<pointer>(m_node); }
    constexpr intrusive_list_iterator_T& operator++() noexcept
    {
        m_node = m_node->m_next;
        return *this;
    }
    constexpr intrusive_list_iterator_T operator++(int) noexcept
    {
        const intrusive_list_iterator_T copy { *this };
        m_node = m_node->m_next;
        return copy;
    }
    constexpr intrusive_list_iterator_T& operator--() noexcept
    {
        m_node = m_node->m_prev;
        return *this;
    }
    constexpr intrusive_list_iterator_T operator--(int) noexcept
    {
        const intrusive_list_iterator_T copy { *this };
        m_node = m_node->m_prev;
        return copy;
    }
    friend constexpr bool operator==(
        const intrusive_list_iterator_T& lhs,
        const intrusive_list_iterator_T& rhs
    ) noexcept
    {
        return lhs.m_node == rhs.m_node;
    }
private:
    template <typename, typename, bool> friend class intrusive_list_iterator_T;
    template <typename, typename> friend class intrusive_list_T;
};

// MARK: intrusive_list_T
template <typename T, typename Tag>
class intrusive_list_T final
{
    static_assert(
        std::is_base_of_v<intrusive_list_node_T<Tag>, T>,
        "unennhexium::intrusive_list: T must derive from intrusive_list_node<Tag>"
    );
    static_assert(
        requires (intrusive_list_node_T<Tag>* node) { static_cast<T*>(node); },
        "unennhexium::intrusive_list: intrusive_list_node<Tag> must be a public, non-virtual base of T"
    );
public:
    using value_type = T;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using node_type = intrusive_list_node_T<Tag>;
    using iterator = intrusive_list_iterator_T<T, Tag, false>;
    using const_iterator = intrusive_list_iterator_T<T, Tag, true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
private:
    node_type m_sentinel {};
    size_type m_size { 0 };
public:
    constexpr intrusive_list_T() noexcept { reset_(); }
    constexpr ~intrusive_list_T() = default;
    intrusive_list_T(const intrusive_list_T&) = delete;
    intrusive_list_T(intrusive_list_T&&) = delete;
    intrusive_list_T& operator=(const intrusive_list_T&) = delete;
    intrusive_list_T& operator=(intrusive_list_T&&) = delete;
public:
    constexpr iterator begin() noexcept { return iterator{ m_sentinel.m_next }; }
    constexpr const_iterator begin() const noexcept { return const_iterator{ m_sentinel.m_next }; }
    constexpr const_iterator cbegin() const noexcept { return begin(); }
    constexpr iterator end() noexcept { return iterator{ &m_sentinel }; }
    constexpr const_iterator end() const noexcept { return const_iterator{ &m_sentinel }; }
    constexpr const_iterator cend() const noexcept { return end(); }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator{ end() }; }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{ end() }; }
    constexpr const_reverse_iterator crbegin() const noexcept { return rbegin(); }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator crend() const noexcept { return rend(); }
public:
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr size_type size() const noexcept { return m_size; }
    constexpr size_type max_size() const noexcept { return std::numeric_limits<size_type>::max() / sizeof(node_type); }
    constexpr reference front() noexcept
    {
        assert(!empty());
        return static_cast<reference>(*m_sentinel.m_next);
    }
    constexpr const_reference front() const noexcept
    {
        assert(!empty());
        return static_cast<const_reference>(*m_sentinel.m_next);
    }
    constexpr reference back() noexcept
    {
        assert(!empty());
        return static_cast<reference>(*m_sentinel.m_prev);
    }
    constexpr const_reference back() const noexcept
    {
        assert(!empty());
        return static_cast<const_reference>(*m_sentinel.m_prev);
    }
public:
    constexpr void clear() noexcept
    {
        node_type* node = m_sentinel.m_next;
        while (node != &m_sentinel)
        {
            node_type* next = node->m_next;
            node->m_next = nullptr;
            node->m_prev = nullptr;
            node = next;
        }
        reset_();
    }
    constexpr iterator insert(const_iterator pos, reference value) noexcept
    {
        return insert_before_(pos.m_node, static_cast<node_type&>(value));
    }
    constexpr void push_front(reference value) noexcept { insert(cbegin(), value); }
    constexpr void push_back(reference value) noexcept { insert(cend(), value); }
    constexpr void pop_front() noexcept
    {
        assert(!empty());
        erase(cbegin());
    }
    constexpr void pop_back() noexcept
    {
        assert(!empty());
        const_iterator position = cend();
        --position;
        erase(position);
    }
    constexpr iterator erase(const_iterator pos) noexcept
    {
        node_type* node = const_cast<node_type*>(pos.m_node);
        assert(node != &m_sentinel);
        const node_type* next = node->m_next;
        unlink_(*node);
        return iterator{ const_cast<node_type*>(next) };
    }
    constexpr iterator erase(const_iterator first, const_iterator last) noexcept
    {
        const node_type* last_node = last.m_node;
        const_iterator position = first;
        while (position.m_node != last_node)
            position = erase(position);
        return iterator{ const_cast<node_type*>(last_node) };
    }
    template <typename Predicate>
    constexpr size_type remove_if(Predicate pred)
    {
        size_type removed = 0;
        node_type* node = m_sentinel.m_next;
        while (node != &m_sentinel)
        {
            node_type* next = node->m_next;
            if (pred(static_cast<reference>(*node)))
            {
                unlink_(*node);
                ++removed;
            }
            node = next;
        }
        return removed;
    }
    constexpr size_type remove(const_reference value) { return remove_if([&value](const_reference element) { return element == value; }); }
    constexpr size_type unique() { return unique(std::equal_to<value_type>{}); }
    template <typename BinaryPredicate>
    constexpr size_type unique(BinaryPredicate pred)
    {
        if (m_size < 2)
            return 0;
        size_type removed = 0;
        node_type* node = m_sentinel.m_next;
        while (node->m_next != &m_sentinel)
        {
            node_type* next = node->m_next;
            if (pred(static_cast<reference>(*node), static_cast<reference>(*next)))
            {
                unlink_(*next);
                ++removed;
            }
            else
            {
                node = next;
            }
        }
        return removed;
    }
    constexpr void splice(const_iterator pos, intrusive_list_T& other) noexcept
    {
        if (this == &other || other.empty())
            return;
        node_type* position = const_cast<node_type*>(pos.m_node);
        node_type* first = other.m_sentinel.m_next;
        node_type* last = other.m_sentinel.m_prev;
        s_link_chain(position, first, last);
        m_size += other.m_size;
        other.reset_();
    }
    constexpr void splice(const_iterator pos, intrusive_list_T& other, const_iterator it) noexcept
    {
        node_type* node = const_cast<node_type*>(it.m_node);
        if (node == pos.m_node || node->m_next == pos.m_node)
            return;
        s_detach(*node);
        if (this != &other)
        {
            --other.m_size;
            ++m_size;
        }
        s_link_chain(const_cast<node_type*>(pos.m_node), node, node);
    }
    constexpr void splice(
        const_iterator pos, intrusive_list_T& other,
        const_iterator first, const_iterator last
    ) noexcept
    {
        node_type* first_node = const_cast<node_type*>(first.m_node);
        node_type* last_node = const_cast<node_type*>(last.m_node);
        if (first_node == last_node)
            return;
        node_type* position = const_cast<node_type*>(pos.m_node);
        if (position == last_node || position == first_node)
            return;
        node_type* tail = last_node->m_prev;
        if (this != &other)
        {
            const size_type count = s_count_nodes(first_node, last_node);
            other.m_size -= count;
            m_size += count;
        }
        s_detach_chain(first_node, last_node);
        s_link_chain(position, first_node, tail);
    }
    constexpr void reverse() noexcept
    {
        node_type* node = &m_sentinel;
        do
        {
            node_type* next = node->m_next;
            node->m_next = node->m_prev;
            node->m_prev = next;
            node = next;
        } while (node != &m_sentinel);
    }
    constexpr void sort() { sort(std::less<value_type>{}); }
    template <typename Compare>
    constexpr void sort(Compare comp)
    {
        if (m_size < 2)
            return;
        node_type* head = m_sentinel.m_next;
        m_sentinel.m_prev->m_next = nullptr;
        head = s_merge_sort(head, comp);
        rebuild_(head);
    }
    constexpr void merge(intrusive_list_T& other) { merge(other, std::less<value_type>{}); }
    template <typename Compare>
    constexpr void merge(intrusive_list_T& other, Compare comp)
    {
        if (this == &other || other.empty())
            return;
        if (empty())
        {
            node_type* first = other.m_sentinel.m_next;
            node_type* last = other.m_sentinel.m_prev;
            s_link_chain(&m_sentinel, first, last);
            m_size = other.m_size;
            other.reset_();
            return;
        }
        node_type* lhs = m_sentinel.m_next;
        m_sentinel.m_prev->m_next = nullptr;
        node_type* rhs = other.m_sentinel.m_next;
        other.m_sentinel.m_prev->m_next = nullptr;
        node_type* merged = s_merge_chains(lhs, rhs, comp);
        m_size += other.m_size;
        other.reset_();
        rebuild_(merged);
    }
    constexpr void swap(intrusive_list_T& other) noexcept
    {
        if (this == &other)
            return;
        const bool this_empty = empty();
        const bool other_empty = other.empty();
        node_type* this_first = m_sentinel.m_next;
        node_type* this_last = m_sentinel.m_prev;
        node_type* other_first = other.m_sentinel.m_next;
        node_type* other_last = other.m_sentinel.m_prev;
        m_sentinel.m_next = other_empty ? &m_sentinel : other_first;
        m_sentinel.m_prev = other_empty ? &m_sentinel : other_last;
        other.m_sentinel.m_next = this_empty ? &other.m_sentinel : this_first;
        other.m_sentinel.m_prev = this_empty ? &other.m_sentinel : this_last;
        if (!other_empty)
        {
            m_sentinel.m_next->m_prev = &m_sentinel;
            m_sentinel.m_prev->m_next = &m_sentinel;
        }
        if (!this_empty)
        {
            other.m_sentinel.m_next->m_prev = &other.m_sentinel;
            other.m_sentinel.m_prev->m_next = &other.m_sentinel;
        }
        const size_type size = m_size;
        m_size = other.m_size;
        other.m_size = size;
    }
public:
    static constexpr iterator iterator_to(reference value) noexcept
    {
        return iterator{ &static_cast<node_type&>(value) };
    }
    static constexpr const_iterator iterator_to(const_reference value) noexcept
    {
        return const_iterator{ &static_cast<const node_type&>(value) };
    }
private:
    constexpr void reset_() noexcept
    {
        m_sentinel.m_next = &m_sentinel;
        m_sentinel.m_prev = &m_sentinel;
        m_size = 0;
    }
    constexpr void unlink_(node_type& node) noexcept
    {
        node.m_prev->m_next = node.m_next;
        node.m_next->m_prev = node.m_prev;
        node.m_next = nullptr;
        node.m_prev = nullptr;
        --m_size;
    }
    static constexpr void s_detach(node_type& node) noexcept
    {
        node.m_prev->m_next = node.m_next;
        node.m_next->m_prev = node.m_prev;
        node.m_next = nullptr;
        node.m_prev = nullptr;
    }
    static constexpr void s_detach_chain(node_type* first, node_type* last) noexcept
    {
        first->m_prev->m_next = last;
        last->m_prev = first->m_prev;
    }
    constexpr iterator insert_before_(const node_type* pos, node_type& node) noexcept
    {
        assert(!node.is_linked());
        node_type* position = const_cast<node_type*>(pos);
        node.m_next = position;
        node.m_prev = position->m_prev;
        position->m_prev->m_next = &node;
        position->m_prev = &node;
        ++m_size;
        return iterator{ &node };
    }
    static constexpr void s_link_chain(node_type* pos, node_type* first, node_type* last) noexcept
    {
        node_type* before = pos->m_prev;
        before->m_next = first;
        first->m_prev = before;
        last->m_next = pos;
        pos->m_prev = last;
    }
    static constexpr size_type s_count_nodes(const node_type* first, const node_type* last) noexcept
    {
        size_type count = 0;
        for (const node_type* node = first; node != last; node = node->m_next)
            ++count;
        return count;
    }
    constexpr void rebuild_(node_type* head) noexcept
    {
        node_type* previous = &m_sentinel;
        for (node_type* node = head; node != nullptr; node = node->m_next)
        {
            node->m_prev = previous;
            previous = node;
        }
        previous->m_next = &m_sentinel;
        m_sentinel.m_prev = previous;
        m_sentinel.m_next = head;
        head->m_prev = &m_sentinel;
    }
    template <typename Compare>
    static constexpr node_type* s_merge_sort(node_type* head, Compare& comp)
    {
        if (head == nullptr || head->m_next == nullptr)
            return head;
        node_type* slow = head;
        node_type* fast = head->m_next;
        while (fast != nullptr && fast->m_next != nullptr)
        {
            slow = slow->m_next;
            fast = fast->m_next->m_next;
        }
        node_type* second = slow->m_next;
        slow->m_next = nullptr;
        head = s_merge_sort(head, comp);
        second = s_merge_sort(second, comp);
        return s_merge_chains(head, second, comp);
    }
    template <typename Compare>
    static constexpr node_type* s_merge_chains(node_type* lhs, node_type* rhs, Compare& comp)
    {
        node_type* result = nullptr;
        node_type** tail = &result;
        while (lhs != nullptr && rhs != nullptr)
        {
            if (comp(static_cast<const_reference>(*rhs), static_cast<const_reference>(*lhs)))
            {
                *tail = rhs;
                rhs = rhs->m_next;
            }
            else
            {
                *tail = lhs;
                lhs = lhs->m_next;
            }
            tail = &((*tail)->m_next);
        }
        *tail = (lhs != nullptr) ? lhs : rhs;
        return result;
    }
};

template <typename T, typename Tag>
constexpr void swap(intrusive_list_T<T, Tag>& lhs, intrusive_list_T<T, Tag>& rhs) noexcept
{
    lhs.swap(rhs);
}

template <typename T, typename Tag>
requires (requires (const T& lhs_value, const T& rhs_value) { lhs_value == rhs_value; })
constexpr bool operator==(const intrusive_list_T<T, Tag>& lhs, const intrusive_list_T<T, Tag>& rhs)
{
    if (lhs.size() != rhs.size())
        return false;
    auto left = lhs.begin();
    auto right = rhs.begin();
    for (; left != lhs.end(); ++left, ++right)
    {
        if (!(*left == *right))
            return false;
    }
    return true;
}

template <typename T, typename Tag>
requires (requires (const T& lhs_value, const T& rhs_value) { lhs_value <=> rhs_value; })
constexpr auto operator<=>(const intrusive_list_T<T, Tag>& lhs, const intrusive_list_T<T, Tag>& rhs)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}
}

namespace unennhexium
{
template <typename Tag>
using intrusive_list_node = ::unennhexium_internal_intrusive_list::intrusive_list_node_T<Tag>;

template <typename Tag, typename T>
using intrusive_list = ::unennhexium_internal_intrusive_list::intrusive_list_T<T, Tag>;
}

#endif
