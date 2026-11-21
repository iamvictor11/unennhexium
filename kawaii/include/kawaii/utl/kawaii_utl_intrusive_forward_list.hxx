// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_INTRUSIVE_FORWARD_LIST_HXX
#define KAWAII_UTL_KAWAII_UTL_INTRUSIVE_FORWARD_LIST_HXX
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
class intrusive_forward_list_node_T;

template <typename T, typename Node = intrusive_forward_list_node_T>
class intrusive_forward_list_T;

// MARK: detail
namespace intrusive_forward_list_detail
{
template <typename T, typename Node, bool Const>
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
    using node_type = Node;
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
private:
    node_pointer m_node { nullptr };
public:
    constexpr iterator_T() noexcept = default;
    explicit constexpr iterator_T(node_pointer node) noexcept : m_node{ node } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr iterator_T(const iterator_T<T, Node, OtherConst>& other) noexcept : m_node{ other.node() } {}
public:
    constexpr reference operator*() const noexcept { return static_cast<reference>(*m_node); }
    constexpr pointer operator->() const noexcept { return static_cast<pointer>(m_node); }
    constexpr iterator_T& operator++() noexcept
    {
        m_node = static_cast<node_pointer>(m_node->m_intrusiveForwardListNext);
        return *this;
    }
    constexpr iterator_T operator++(int) noexcept
    {
        iterator_T temp = *this;
        ++(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
};

template <typename T, typename Node, bool LhsConst, bool RhsConst>
constexpr bool operator==(
    const iterator_T<T, Node, LhsConst>& lhs,
    const iterator_T<T, Node, RhsConst>& rhs
) noexcept
{
    return lhs.node() == rhs.node();
}
}

// MARK: intrusive_forward_list_node_T
class intrusive_forward_list_node_T
{
    template <typename, typename, bool> friend class intrusive_forward_list_detail::iterator_T;
    template <typename, typename> friend class intrusive_forward_list_T;
private:
    intrusive_forward_list_node_T* m_intrusiveForwardListNext { nullptr };
public:
    constexpr intrusive_forward_list_node_T() noexcept = default;
};

// MARK: intrusive_forward_list_T
template <typename T, typename Node>
class intrusive_forward_list_T final
{
    static_assert(std::derived_from<T, Node>, "intrusive_forward_list: T must publicly derive from Node");
    static_assert(
        std::derived_from<Node, intrusive_forward_list_node_T>,
        "intrusive_forward_list: Node must derive from intrusive_forward_list_node_T"
    );
    static_assert(!std::is_const_v<T>, "intrusive_forward_list requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "intrusive_forward_list requires an object type");
public:
    using value_type = T;
    using node_type = Node;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = intrusive_forward_list_detail::iterator_T<value_type, node_type, false>;
    using const_iterator = intrusive_forward_list_detail::iterator_T<value_type, node_type, true>;
private:
    node_type m_head {};
    size_type m_size { 0 };
public:
    constexpr intrusive_forward_list_T() noexcept { init_(); }
    template <std::input_iterator InputIt>
    constexpr intrusive_forward_list_T(InputIt first, InputIt last)
    {
        init_();
        node_type* tail = &m_head;
        for (; first != last; ++first)
            tail = link_after_(tail, node_of_(*first));
    }
    intrusive_forward_list_T(const intrusive_forward_list_T&) = delete;
    intrusive_forward_list_T& operator=(const intrusive_forward_list_T&) = delete;
    intrusive_forward_list_T(intrusive_forward_list_T&&) = delete;
    intrusive_forward_list_T& operator=(intrusive_forward_list_T&&) = delete;
public:
    constexpr reference front() noexcept
    {
        assert(m_size > 0 && "intrusive_forward_list::front: empty container");
        return *begin();
    }
    constexpr const_reference front() const noexcept
    {
        assert(m_size > 0 && "intrusive_forward_list::front: empty container");
        return *begin();
    }
public:
    constexpr iterator before_begin() noexcept { return iterator{ &m_head }; }
    constexpr const_iterator before_begin() const noexcept { return const_iterator{ &m_head }; }
    constexpr const_iterator cbefore_begin() const noexcept { return const_iterator{ &m_head }; }
    constexpr iterator begin() noexcept { return iterator{ next_of_(&m_head) }; }
    constexpr const_iterator begin() const noexcept { return const_iterator{ next_of_(&m_head) }; }
    constexpr const_iterator cbegin() const noexcept { return const_iterator{ next_of_(&m_head) }; }
    constexpr iterator end() noexcept { return iterator{ nullptr }; }
    constexpr const_iterator end() const noexcept { return const_iterator{ nullptr }; }
    constexpr const_iterator cend() const noexcept { return const_iterator{ nullptr }; }
public:
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr size_type size() const noexcept { return m_size; }
    constexpr size_type max_size() const noexcept { return std::numeric_limits<size_type>::max(); }
public:
    constexpr void clear() noexcept
    {
        node_type* node = next_of_(&m_head);
        while (node != nullptr)
        {
            node_type* next = next_of_(node);
            node->m_intrusiveForwardListNext = nullptr;
            node = next;
        }
        m_head.m_intrusiveForwardListNext = nullptr;
        m_size = 0;
    }
    constexpr void push_front(reference value) noexcept
    {
        insert_after(before_begin(), value);
    }
    constexpr void pop_front() noexcept
    {
        assert(m_size > 0 && "intrusive_forward_list::pop_front: empty container");
        remove_after_(&m_head);
    }
    constexpr iterator insert_after(const_iterator position, reference value) noexcept
    {
        return iterator{ link_after_(node_of_(position), node_of_(value)) };
    }
    template <std::input_iterator InputIt>
    constexpr iterator insert_after(const_iterator position, InputIt first, InputIt last)
    {
        node_type* tail = node_of_(position);
        for (; first != last; ++first)
            tail = link_after_(tail, node_of_(*first));
        return iterator{ tail };
    }
    constexpr iterator insert_after(const_iterator position, std::initializer_list<value_type*> values)
    {
        node_type* tail = node_of_(position);
        for (value_type* value : values)
            tail = link_after_(tail, node_of_(*value));
        return iterator{ tail };
    }
    constexpr iterator erase_after(const_iterator position) noexcept
    {
        node_type* previous = node_of_(position);
        assert(previous != nullptr && "intrusive_forward_list::erase_after: invalid position");
        return iterator{ remove_after_(previous) };
    }
    constexpr iterator erase_after(const_iterator first, const_iterator last) noexcept
    {
        node_type* previous = node_of_(first);
        node_type* stop = node_of_(last);
        assert(previous != nullptr && "intrusive_forward_list::erase_after: invalid position");
        while (next_of_(previous) != stop)
            remove_after_(previous);
        return iterator{ stop };
    }
    constexpr void swap(intrusive_forward_list_T& other) noexcept
    {
        if (this == &other)
            return;
        node_type* temp = next_of_(&m_head);
        m_head.m_intrusiveForwardListNext = other.m_head.m_intrusiveForwardListNext;
        other.m_head.m_intrusiveForwardListNext = temp;
        const size_type temp_size = m_size;
        m_size = other.m_size;
        other.m_size = temp_size;
    }
public:
    constexpr void reverse() noexcept
    {
        node_type* prev = nullptr;
        node_type* node = next_of_(&m_head);
        while (node != nullptr)
        {
            node_type* next = next_of_(node);
            node->m_intrusiveForwardListNext = prev;
            prev = node;
            node = next;
        }
        m_head.m_intrusiveForwardListNext = prev;
    }
    constexpr void remove(reference value) noexcept
    {
        node_type* target = node_of_(value);
        node_type* previous = &m_head;
        node_type* node = next_of_(&m_head);
        while (node != nullptr)
        {
            if (node == target)
            {
                remove_after_(previous);
                return;
            }
            previous = node;
            node = next_of_(node);
        }
    }
    template <typename Predicate>
    constexpr void remove_if(Predicate pred)
    {
        node_type* previous = &m_head;
        node_type* node = next_of_(&m_head);
        while (node != nullptr)
        {
            if (pred(value_of_(node)))
                node = remove_after_(previous);
            else
            {
                previous = node;
                node = next_of_(node);
            }
        }
    }
    constexpr void unique()
    {
        unique([](const_reference lhs, const_reference rhs) { return lhs == rhs; });
    }
    template <typename Predicate>
    constexpr void unique(Predicate pred)
    {
        node_type* node = next_of_(&m_head);
        while (node != nullptr)
        {
            node_type* next = next_of_(node);
            while (next != nullptr && pred(value_of_(node), value_of_(next)))
                next = remove_after_(node);
            node = next;
        }
    }
    constexpr void sort() { sort_by_(std::less<value_type>{}); }
    template <typename Compare>
    constexpr void sort(Compare cmp) { sort_by_(cmp); }
public:
    constexpr void splice_after(const_iterator position, intrusive_forward_list_T& other) noexcept
    {
        if (this == &other || other.m_size == 0)
            return;
        node_type* pos_node = node_of_(position);
        assert(pos_node != nullptr && "intrusive_forward_list::splice_after: invalid position");
        node_type* first = next_of_(&other.m_head);
        node_type* last = first;
        while (next_of_(last) != nullptr)
            last = next_of_(last);
        last->m_intrusiveForwardListNext = next_of_(pos_node);
        pos_node->m_intrusiveForwardListNext = first;
        m_size += other.m_size;
        other.m_head.m_intrusiveForwardListNext = nullptr;
        other.m_size = 0;
    }
    constexpr void splice_after(const_iterator position, intrusive_forward_list_T& other, const_iterator it) noexcept
    {
        node_type* previous = node_of_(it);
        node_type* pos_node = node_of_(position);
        assert(previous != nullptr && "intrusive_forward_list::splice_after: invalid iterator");
        assert(pos_node != nullptr && "intrusive_forward_list::splice_after: invalid position");
        node_type* node = next_of_(previous);
        if (node == nullptr || pos_node == previous || pos_node == node)
            return;
        previous->m_intrusiveForwardListNext = next_of_(node);
        node->m_intrusiveForwardListNext = next_of_(pos_node);
        pos_node->m_intrusiveForwardListNext = node;
        if (this != &other)
        {
            --other.m_size;
            ++m_size;
        }
    }
    constexpr void splice_after(
        const_iterator position,
        intrusive_forward_list_T& other,
        const_iterator first,
        const_iterator last
    ) noexcept
    {
        if (first == last)
            return;
        node_type* before_first = node_of_(first);
        node_type* stop = node_of_(last);
        node_type* pos_node = node_of_(position);
        assert(before_first != nullptr && "intrusive_forward_list::splice_after: invalid range");
        assert(pos_node != nullptr && "intrusive_forward_list::splice_after: invalid position");
        node_type* node = next_of_(before_first);
        if (node == nullptr || node == stop)
            return;
        if (pos_node == before_first || pos_node == stop)
            return;
        node_type* tail = node;
        size_type count = 1;
        while (next_of_(tail) != stop)
        {
            tail = next_of_(tail);
            assert(tail != pos_node && "intrusive_forward_list::splice_after: position inside the spliced range");
            ++count;
        }
        before_first->m_intrusiveForwardListNext = stop;
        tail->m_intrusiveForwardListNext = next_of_(pos_node);
        pos_node->m_intrusiveForwardListNext = node;
        if (this != &other)
        {
            m_size += count;
            other.m_size -= count;
        }
    }
    constexpr void merge(intrusive_forward_list_T& other) noexcept
    {
        merge(other, std::less<value_type>{});
    }
    template <typename Compare>
    constexpr void merge(intrusive_forward_list_T& other, Compare cmp)
    noexcept (std::is_nothrow_invocable_v<Compare&, reference, reference>)
    {
        if (this == &other || other.m_size == 0)
            return;
        node_type* left_previous = &m_head;
        node_type* left = next_of_(&m_head);
        while (left != nullptr && other.m_size != 0)
        {
            node_type* right = next_of_(&other.m_head);
            if (cmp(value_of_(right), value_of_(left)))
            {
                other.m_head.m_intrusiveForwardListNext = next_of_(right);
                right->m_intrusiveForwardListNext = left;
                left_previous->m_intrusiveForwardListNext = right;
                left_previous = right;
                --other.m_size;
                ++m_size;
            }
            else
            {
                left_previous = left;
                left = next_of_(left);
            }
        }
        if (other.m_size != 0)
        {
            left_previous->m_intrusiveForwardListNext = next_of_(&other.m_head);
            m_size += other.m_size;
            other.m_head.m_intrusiveForwardListNext = nullptr;
            other.m_size = 0;
        }
    }
private:
    constexpr void init_() noexcept
    {
        m_head.m_intrusiveForwardListNext = nullptr;
        m_size = 0;
    }
    static constexpr node_type* next_of_(node_type* node) noexcept
    {
        return static_cast<node_type*>(node->m_intrusiveForwardListNext);
    }
    static constexpr const node_type* next_of_(const node_type* node) noexcept
    {
        return static_cast<const node_type*>(node->m_intrusiveForwardListNext);
    }
    static constexpr node_type* node_of_(const_iterator position) noexcept
    {
        return const_cast<node_type*>(position.node());
    }
    static constexpr node_type* node_of_(reference value) noexcept
    {
        return static_cast<node_type*>(std::addressof(value));
    }
    static constexpr reference value_of_(node_type* node) noexcept
    {
        return static_cast<reference>(*node);
    }
    constexpr node_type* link_after_(node_type* previous, node_type* node) noexcept
    {
        assert(previous != nullptr && "intrusive_forward_list: invalid position");
        node->m_intrusiveForwardListNext = previous->m_intrusiveForwardListNext;
        previous->m_intrusiveForwardListNext = node;
        ++m_size;
        return node;
    }
    constexpr node_type* remove_after_(node_type* previous) noexcept
    {
        node_type* node = next_of_(previous);
        assert(node != nullptr && "intrusive_forward_list::remove_after_: invalid position");
        previous->m_intrusiveForwardListNext = node->m_intrusiveForwardListNext;
        node->m_intrusiveForwardListNext = nullptr;
        --m_size;
        return next_of_(previous);
    }
    template <typename Compare>
    constexpr void sort_by_(Compare cmp)
    {
        if (m_size < 2)
            return;
        node_type* list = next_of_(&m_head);
        node_type* p = nullptr;
        node_type* q = nullptr;
        node_type* tail = nullptr;
        try
        {
            size_type run = 1;
            while (true)
            {
                p = list;
                list = nullptr;
                tail = nullptr;
                size_type nmerges = 0;
                while (p != nullptr)
                {
                    ++nmerges;
                    q = p;
                    size_type psize = 0;
                    for (size_type i = 0; i < run && q != nullptr; ++i)
                    {
                        ++psize;
                        q = next_of_(q);
                    }
                    size_type qsize = run;
                    while (psize > 0 || (qsize > 0 && q != nullptr))
                    {
                        node_type* e = nullptr;
                        if (psize == 0)
                        {
                            e = q;
                            q = next_of_(q);
                            --qsize;
                        }
                        else if (qsize == 0 || q == nullptr)
                        {
                            e = p;
                            p = next_of_(p);
                            --psize;
                        }
                        else if (cmp(value_of_(q), value_of_(p)))
                        {
                            e = q;
                            q = next_of_(q);
                            --qsize;
                        }
                        else
                        {
                            e = p;
                            p = next_of_(p);
                            --psize;
                        }
                        if (tail != nullptr)
                            tail->m_intrusiveForwardListNext = e;
                        else
                            list = e;
                        tail = e;
                    }
                    p = q;
                }
                tail->m_intrusiveForwardListNext = nullptr;
                if (nmerges <= 1)
                    break;
                run *= 2;
            }
            m_head.m_intrusiveForwardListNext = list;
        }
        catch (...)
        {
            node_type* rest = p != nullptr ? p : q;
            if (tail != nullptr)
                tail->m_intrusiveForwardListNext = rest;
            else
                list = rest;
            m_head.m_intrusiveForwardListNext = list;
            throw;
        }
    }
};

template <typename T, typename Node>
constexpr bool operator==(
    const intrusive_forward_list_T<T, Node>& lhs,
    const intrusive_forward_list_T<T, Node>& rhs
) noexcept
{
    if (lhs.size() != rhs.size())
        return false;
    auto lit = lhs.begin();
    auto rit = rhs.begin();
    while (lit != lhs.end())
    {
        if (std::addressof(*lit) != std::addressof(*rit))
            return false;
        ++lit;
        ++rit;
    }
    return true;
}

template <typename T, typename Node>
constexpr bool operator!=(
    const intrusive_forward_list_T<T, Node>& lhs,
    const intrusive_forward_list_T<T, Node>& rhs
) noexcept
{
    return !(lhs == rhs);
}

template <typename T, typename Node>
constexpr void swap(intrusive_forward_list_T<T, Node>& lhs, intrusive_forward_list_T<T, Node>& rhs) noexcept
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
using intrusive_forward_list_node = ::kawaii_internal::utl::intrusive_forward_list_node_T;
template <typename T, typename Node = ::kawaii_internal::utl::intrusive_forward_list_node_T>
using intrusive_forward_list = ::kawaii_internal::utl::intrusive_forward_list_T<T, Node>;
}

#endif
