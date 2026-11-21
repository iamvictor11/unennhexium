// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_INTRUSIVE_LIST_HXX
#define KAWAII_UTL_KAWAII_UTL_INTRUSIVE_LIST_HXX
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
class intrusive_list_node_T;

template <typename T, typename Node = intrusive_list_node_T>
class intrusive_list_T;

// MARK: detail
namespace intrusive_list_detail
{
template <typename T, typename Node, bool Const>
class iterator_T final
{
public:
    using iterator_concept = std::bidirectional_iterator_tag;
    using iterator_category = std::bidirectional_iterator_tag;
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
        m_node = static_cast<node_pointer>(m_node->m_intrusiveListNext);
        return *this;
    }
    constexpr iterator_T operator++(int) noexcept
    {
        iterator_T temp = *this;
        ++(*this);
        return temp;
    }
    constexpr iterator_T& operator--() noexcept
    {
        m_node = static_cast<node_pointer>(m_node->m_intrusiveListPrev);
        return *this;
    }
    constexpr iterator_T operator--(int) noexcept
    {
        iterator_T temp = *this;
        --(*this);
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

// MARK: intrusive_list_node_T
class intrusive_list_node_T
{
    template <typename, typename, bool> friend class intrusive_list_detail::iterator_T;
    template <typename, typename> friend class intrusive_list_T;
private:
    intrusive_list_node_T* m_intrusiveListPrev { nullptr };
    intrusive_list_node_T* m_intrusiveListNext { nullptr };
public:
    constexpr intrusive_list_node_T() noexcept = default;
};

// MARK: intrusive_list_T
template <typename T, typename Node>
class intrusive_list_T final
{
    static_assert(std::derived_from<T, Node>, "intrusive_list: T must publicly derive from Node");
    static_assert(std::derived_from<Node, intrusive_list_node_T>, "intrusive_list: Node must derive from intrusive_list_node_T");
    static_assert(!std::is_const_v<T>, "intrusive_list requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "intrusive_list requires an object type");
public:
    using value_type = T;
    using node_type = Node;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = intrusive_list_detail::iterator_T<value_type, node_type, false>;
    using const_iterator = intrusive_list_detail::iterator_T<value_type, node_type, true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
private:
    node_type m_head {};
    size_type m_size { 0 };
public:
    constexpr intrusive_list_T() noexcept { init_(); }
    template <std::input_iterator InputIt>
    constexpr intrusive_list_T(InputIt first, InputIt last)
    {
        init_();
        for (; first != last; ++first)
            push_back(*first);
    }
    intrusive_list_T(const intrusive_list_T&) = delete;
    intrusive_list_T& operator=(const intrusive_list_T&) = delete;
    intrusive_list_T(intrusive_list_T&&) = delete;
    intrusive_list_T& operator=(intrusive_list_T&&) = delete;
public:
    constexpr reference front() noexcept
    {
        assert(m_size > 0 && "intrusive_list::front: empty container");
        return *begin();
    }
    constexpr const_reference front() const noexcept
    {
        assert(m_size > 0 && "intrusive_list::front: empty container");
        return *begin();
    }
    constexpr reference back() noexcept
    {
        assert(m_size > 0 && "intrusive_list::back: empty container");
        iterator it = end();
        --it;
        return *it;
    }
    constexpr const_reference back() const noexcept
    {
        assert(m_size > 0 && "intrusive_list::back: empty container");
        const_iterator it = end();
        --it;
        return *it;
    }
public:
    constexpr iterator begin() noexcept { return iterator{ static_cast<node_type*>(m_head.m_intrusiveListNext) }; }
    constexpr const_iterator begin() const noexcept { return const_iterator{ static_cast<const node_type*>(m_head.m_intrusiveListNext) }; }
    constexpr const_iterator cbegin() const noexcept { return const_iterator{ static_cast<const node_type*>(m_head.m_intrusiveListNext) }; }
    constexpr iterator end() noexcept { return iterator{ &m_head }; }
    constexpr const_iterator end() const noexcept { return const_iterator{ &m_head }; }
    constexpr const_iterator cend() const noexcept { return const_iterator{ &m_head }; }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator{ end() }; }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{ end() }; }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator{ cend() }; }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator{ cbegin() }; }
public:
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr size_type size() const noexcept { return m_size; }
    constexpr size_type max_size() const noexcept { return std::numeric_limits<size_type>::max(); }
public:
    constexpr void clear() noexcept
    {
        node_type* node = next_of_(&m_head);
        while (node != &m_head)
        {
            node_type* next = next_of_(node);
            node->m_intrusiveListPrev = nullptr;
            node->m_intrusiveListNext = nullptr;
            node = next;
        }
        m_head.m_intrusiveListNext = &m_head;
        m_head.m_intrusiveListPrev = &m_head;
        m_size = 0;
    }
    constexpr void push_front(reference value) noexcept { insert(cbegin(), value); }
    constexpr void push_back(reference value) noexcept { insert(cend(), value); }
    constexpr void pop_front() noexcept
    {
        assert(m_size > 0 && "intrusive_list::pop_front: empty container");
        unlink_(next_of_(&m_head));
        --m_size;
    }
    constexpr void pop_back() noexcept
    {
        assert(m_size > 0 && "intrusive_list::pop_back: empty container");
        unlink_(prev_of_(&m_head));
        --m_size;
    }
    constexpr iterator insert(const_iterator position, reference value) noexcept
    {
        node_type* node = node_of_(value);
        assert(is_free_(node) && "intrusive_list::insert: element is already linked");
        link_before_(node_of_(position), node);
        ++m_size;
        return iterator{ node };
    }
    constexpr iterator erase(const_iterator position) noexcept
    {
        node_type* node = node_of_(position);
        assert(node != &m_head && "intrusive_list::erase: invalid position");
        node_type* next = next_of_(node);
        unlink_(node);
        --m_size;
        return iterator{ next };
    }
    constexpr iterator erase(const_iterator first, const_iterator last) noexcept
    {
        node_type* stop = node_of_(last);
        node_type* node = node_of_(first);
        while (node != stop)
        {
            node_type* next = next_of_(node);
            unlink_(node);
            --m_size;
            node = next;
        }
        return iterator{ stop };
    }
    constexpr void swap(intrusive_list_T& other) noexcept
    {
        if (this == &other)
            return;
        const size_type temp_size = m_size;
        m_size = other.m_size;
        other.m_size = temp_size;
        node_type* lhs_first = next_of_(&m_head);
        node_type* lhs_last = prev_of_(&m_head);
        node_type* rhs_first = next_of_(&other.m_head);
        node_type* rhs_last = prev_of_(&other.m_head);
        if (lhs_first == &m_head)
        {
            if (rhs_first != &other.m_head)
            {
                m_head.m_intrusiveListNext = rhs_first;
                m_head.m_intrusiveListPrev = rhs_last;
                rhs_first->m_intrusiveListPrev = &m_head;
                rhs_last->m_intrusiveListNext = &m_head;
                other.m_head.m_intrusiveListNext = &other.m_head;
                other.m_head.m_intrusiveListPrev = &other.m_head;
            }
            return;
        }
        if (rhs_first == &other.m_head)
        {
            other.m_head.m_intrusiveListNext = lhs_first;
            other.m_head.m_intrusiveListPrev = lhs_last;
            lhs_first->m_intrusiveListPrev = &other.m_head;
            lhs_last->m_intrusiveListNext = &other.m_head;
            m_head.m_intrusiveListNext = &m_head;
            m_head.m_intrusiveListPrev = &m_head;
            return;
        }
        m_head.m_intrusiveListNext = rhs_first;
        m_head.m_intrusiveListPrev = rhs_last;
        rhs_first->m_intrusiveListPrev = &m_head;
        rhs_last->m_intrusiveListNext = &m_head;
        other.m_head.m_intrusiveListNext = lhs_first;
        other.m_head.m_intrusiveListPrev = lhs_last;
        lhs_first->m_intrusiveListPrev = &other.m_head;
        lhs_last->m_intrusiveListNext = &other.m_head;
    }
public:
    constexpr void reverse() noexcept
    {
        node_type* node = &m_head;
        do
        {
            node_type* next = next_of_(node);
            std::swap(node->m_intrusiveListPrev, node->m_intrusiveListNext);
            node = next;
        } while (node != &m_head);
    }
    constexpr void remove(reference value) noexcept
    {
        node_type* node = node_of_(value);
        if (node->m_intrusiveListPrev == nullptr || node->m_intrusiveListNext == nullptr)
            return;
        unlink_(node);
        --m_size;
    }
    template <typename Predicate>
    constexpr void remove_if(Predicate pred)
    {
        iterator it = begin();
        while (it != end())
        {
            if (pred(*it))
                it = erase(it);
            else
                ++it;
        }
    }
    constexpr void unique()
    {
        unique([](const_reference lhs, const_reference rhs) { return lhs == rhs; });
    }
    template <typename Predicate>
    constexpr void unique(Predicate pred)
    {
        if (m_size < 2)
            return;
        iterator it = begin();
        while (it != end())
        {
            iterator next = it;
            ++next;
            while (next != end() && pred(*it, *next))
                next = erase(next);
            it = next;
        }
    }
    constexpr void sort() { sort_by_(std::less<value_type>{}); }
    template <typename Compare>
    constexpr void sort(Compare cmp) { sort_by_(cmp); }
public:
    constexpr void splice(const_iterator position, intrusive_list_T& other) noexcept
    {
        if (this == &other || other.m_size == 0)
            return;
        node_type* pos_node = node_of_(position);
        node_type* first = next_of_(&other.m_head);
        node_type* last = prev_of_(&other.m_head);
        node_type* before = prev_of_(pos_node);
        before->m_intrusiveListNext = first;
        first->m_intrusiveListPrev = before;
        last->m_intrusiveListNext = pos_node;
        pos_node->m_intrusiveListPrev = last;
        m_size += other.m_size;
        other.m_size = 0;
        other.init_();
    }
    constexpr void splice(const_iterator position, intrusive_list_T& other, const_iterator it) noexcept
    {
        node_type* node = node_of_(it);
        node_type* pos_node = node_of_(position);
        if (node == pos_node || next_of_(node) == pos_node)
            return;
        unlink_(node);
        --other.m_size;
        link_before_(pos_node, node);
        ++m_size;
    }
    constexpr void splice(
        const_iterator position,
        intrusive_list_T& other,
        const_iterator first,
        const_iterator last
    ) noexcept
    {
        if (first == last)
            return;
        node_type* first_node = node_of_(first);
        node_type* last_node = node_of_(last);
        node_type* pos_node = node_of_(position);
        if (pos_node == first_node || pos_node == last_node)
            return;
        size_type count = 0;
        for (node_type* node = first_node; node != last_node; node = next_of_(node))
        {
            assert(node != &other.m_head && "intrusive_list::splice: invalid range");
            assert(node != pos_node && "intrusive_list::splice: position inside the spliced range");
            ++count;
        }
        node_type* tail = prev_of_(last_node);
        node_type* before_first = prev_of_(first_node);
        before_first->m_intrusiveListNext = last_node;
        last_node->m_intrusiveListPrev = before_first;
        node_type* before_pos = prev_of_(pos_node);
        before_pos->m_intrusiveListNext = first_node;
        first_node->m_intrusiveListPrev = before_pos;
        tail->m_intrusiveListNext = pos_node;
        pos_node->m_intrusiveListPrev = tail;
        m_size += count;
        other.m_size -= count;
    }
    constexpr void merge(intrusive_list_T& other) noexcept
    {
        merge(other, std::less<value_type>{});
    }
    template <typename Compare>
    constexpr void merge(intrusive_list_T& other, Compare cmp)
    noexcept (std::is_nothrow_invocable_v<Compare&, reference, reference>)
    {
        if (this == &other || other.m_size == 0)
            return;
        node_type* left = next_of_(&m_head);
        node_type* left_prev = &m_head;
        while (left != &m_head && other.m_size != 0)
        {
            node_type* right = next_of_(&other.m_head);
            if (cmp(value_of_(right), value_of_(left)))
            {
                node_type* next_right = next_of_(right);
                other.m_head.m_intrusiveListNext = next_right;
                next_right->m_intrusiveListPrev = &other.m_head;
                --other.m_size;
                right->m_intrusiveListPrev = left_prev;
                left_prev->m_intrusiveListNext = right;
                right->m_intrusiveListNext = left;
                left->m_intrusiveListPrev = right;
                left_prev = right;
                ++m_size;
            }
            else
            {
                left_prev = left;
                left = next_of_(left);
            }
        }
        if (other.m_size != 0)
        {
            node_type* first = next_of_(&other.m_head);
            node_type* last = prev_of_(&other.m_head);
            left_prev->m_intrusiveListNext = first;
            first->m_intrusiveListPrev = left_prev;
            last->m_intrusiveListNext = &m_head;
            m_head.m_intrusiveListPrev = last;
            m_size += other.m_size;
            other.m_size = 0;
            other.init_();
        }
    }
private:
    constexpr void init_() noexcept
    {
        m_head.m_intrusiveListNext = &m_head;
        m_head.m_intrusiveListPrev = &m_head;
        m_size = 0;
    }
    static constexpr node_type* next_of_(node_type* node) noexcept
    {
        return static_cast<node_type*>(node->m_intrusiveListNext);
    }
    static constexpr node_type* prev_of_(node_type* node) noexcept
    {
        return static_cast<node_type*>(node->m_intrusiveListPrev);
    }
    static constexpr node_type* node_of_(const_iterator position) noexcept
    {
        return const_cast<node_type*>(position.node());
    }
    static constexpr node_type* node_of_(reference value) noexcept
    {
        return static_cast<node_type*>(std::addressof(value));
    }
    static constexpr bool is_free_(const node_type* node) noexcept
    {
        return node->m_intrusiveListPrev == nullptr && node->m_intrusiveListNext == nullptr;
    }
    static constexpr reference value_of_(node_type* node) noexcept
    {
        return static_cast<reference>(*node);
    }
    static constexpr void link_before_(node_type* position, node_type* node) noexcept
    {
        node->m_intrusiveListPrev = position->m_intrusiveListPrev;
        node->m_intrusiveListNext = position;
        position->m_intrusiveListPrev->m_intrusiveListNext = node;
        position->m_intrusiveListPrev = node;
    }
    static constexpr void unlink_(node_type* node) noexcept
    {
        node->m_intrusiveListPrev->m_intrusiveListNext = node->m_intrusiveListNext;
        node->m_intrusiveListNext->m_intrusiveListPrev = node->m_intrusiveListPrev;
        node->m_intrusiveListPrev = nullptr;
        node->m_intrusiveListNext = nullptr;
    }
    constexpr void reattach_(node_type* list) noexcept
    {
        node_type* prev = &m_head;
        node_type* node = list;
        while (node != nullptr)
        {
            node->m_intrusiveListPrev = prev;
            prev->m_intrusiveListNext = node;
            prev = node;
            node = next_of_(node);
        }
        prev->m_intrusiveListNext = &m_head;
        m_head.m_intrusiveListPrev = prev;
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
            prev_of_(&m_head)->m_intrusiveListNext = nullptr;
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
                            tail->m_intrusiveListNext = e;
                        else
                            list = e;
                        tail = e;
                    }
                    p = q;
                }
                tail->m_intrusiveListNext = nullptr;
                if (nmerges <= 1)
                    break;
                run *= 2;
            }
            reattach_(list);
        }
        catch (...)
        {
            node_type* rest = p != nullptr ? p : q;
            if (tail != nullptr)
                tail->m_intrusiveListNext = rest;
            else
                list = rest;
            reattach_(list);
            throw;
        }
    }
};

template <typename T, typename Node>
constexpr bool operator==(const intrusive_list_T<T, Node>& lhs, const intrusive_list_T<T, Node>& rhs) noexcept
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
constexpr bool operator!=(const intrusive_list_T<T, Node>& lhs, const intrusive_list_T<T, Node>& rhs) noexcept
{
    return !(lhs == rhs);
}

template <typename T, typename Node>
constexpr void swap(intrusive_list_T<T, Node>& lhs, intrusive_list_T<T, Node>& rhs) noexcept
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
using intrusive_list_node = ::kawaii_internal::utl::intrusive_list_node_T;
template <typename T, typename Node = ::kawaii_internal::utl::intrusive_list_node_T>
using intrusive_list = ::kawaii_internal::utl::intrusive_list_T<T, Node>;
}

#endif
