// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <algorithm>
#include <cassert>
#include <compare>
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
// MARK: fixed_list_detail
namespace fixed_list_detail
{
template <typename T>
struct node_t
{
    node_t* prev{ nullptr };
    node_t* next{ nullptr };
    union value_storage_t
    {
        T value;
        constexpr value_storage_t() {}
        constexpr ~value_storage_t() {}
    } value;
};

template <typename T, bool Const>
class iterator_t final
{
public:
    using iterator_concept = std::bidirectional_iterator_tag;
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<Const, const T*, T*>;
    using reference = std::conditional_t<Const, const T&, T&>;
private:
    using node_type = node_t<T>;
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
private:
    node_pointer m_node{ nullptr };
public:
    constexpr iterator_t() noexcept = default;
    explicit constexpr iterator_t(node_pointer node) noexcept : m_node{ node } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr iterator_t(const iterator_t<T, OtherConst>& other) noexcept : m_node{ other.node() } {}
public:
    constexpr reference operator*() const noexcept { return m_node->value.value; }
    constexpr pointer operator->() const noexcept { return std::addressof(m_node->value.value); }
    constexpr iterator_t& operator++() noexcept
    {
        m_node = m_node->next;
        return *this;
    }
    constexpr iterator_t operator++(int) noexcept
    {
        iterator_t temp = *this;
        ++(*this);
        return temp;
    }
    constexpr iterator_t& operator--() noexcept
    {
        m_node = m_node->prev;
        return *this;
    }
    constexpr iterator_t operator--(int) noexcept
    {
        iterator_t temp = *this;
        --(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
};

template <typename T, bool LhsConst, bool RhsConst>
constexpr bool operator==(const iterator_t<T, LhsConst>& lhs, const iterator_t<T, RhsConst>& rhs) noexcept
{
    return lhs.node() == rhs.node();
}
}

// MARK: fixed_list_t
template <typename T, size_t Capacity>
class fixed_list_t final
{
    static_assert(Capacity > 0, "fixed_list_t capacity must be greater than 0");
    static_assert(std::destructible<T>, "fixed_list_t requires a destructible element type");
    static_assert(!std::is_const_v<T>, "fixed_list_t requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "fixed_list_t requires an object type");
public:
    using value_type = T;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = fixed_list_detail::iterator_t<value_type, false>;
    using const_iterator = fixed_list_detail::iterator_t<value_type, true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    using allocator_type = std::allocator<value_type>;
private:
    using node_type = fixed_list_detail::node_t<value_type>;
    static constexpr bool s_trivialDtor = std::is_trivially_destructible_v<value_type>;
private:
    node_type m_nodes[Capacity];
    node_type m_head;
    size_type m_size{ 0 };
    node_type* m_free{ nullptr };
public:
    constexpr fixed_list_t() noexcept { init_(); }
    explicit constexpr fixed_list_t(const size_type count)
    requires (std::default_initializable<value_type>)
    {
        init_();
        assert(count <= Capacity && "fixed_list_t: count exceeds capacity");
        try
        {
            for (size_type i = 0; i < count; ++i)
                emplace_back();
        }
        catch (...)
        {
            destroy_all_();
            throw;
        }
    }
    constexpr fixed_list_t(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        init_();
        assert(count <= Capacity && "fixed_list_t: count exceeds capacity");
        try
        {
            for (size_type i = 0; i < count; ++i)
                emplace_back(value);
        }
        catch (...)
        {
            destroy_all_();
            throw;
        }
    }
    template <std::input_iterator InputIt>
    constexpr fixed_list_t(InputIt first, InputIt last)
    {
        init_();
        try
        {
            for (; first != last; ++first)
            {
                assert(m_size < Capacity && "fixed_list_t: range exceeds capacity");
                emplace_back(*first);
            }
        }
        catch (...)
        {
            destroy_all_();
            throw;
        }
    }
    constexpr fixed_list_t(std::initializer_list<value_type> values) : fixed_list_t(values.begin(), values.end()) {}
    constexpr fixed_list_t(const fixed_list_t& other)
    requires (std::copy_constructible<value_type>)
    {
        init_();
        try
        {
            copy_from_(other);
        }
        catch (...)
        {
            destroy_all_();
            throw;
        }
    }
    constexpr fixed_list_t(fixed_list_t&& other) noexcept (std::is_nothrow_move_constructible_v<value_type>)
    {
        init_();
        if constexpr (!std::is_nothrow_move_constructible_v<value_type>)
        {
            try
            {
                move_from_(other);
            }
            catch (...)
            {
                destroy_all_();
                throw;
            }
        }
        else
        {
            move_from_(other);
        }
    }
    constexpr ~fixed_list_t()
    {
        if constexpr (!s_trivialDtor)
            destroy_all_();
    }
public:
    constexpr fixed_list_t& operator=(const fixed_list_t& other)
    requires (std::copy_constructible<value_type>)
    {
        if (this != &other)
        {
            clear();
            copy_from_(other);
        }
        return *this;
    }
    constexpr fixed_list_t& operator=(fixed_list_t&& other)
    noexcept (std::is_nothrow_move_constructible_v<value_type>)
    {
        if (this != &other)
        {
            clear();
            move_from_(other);
        }
        return *this;
    }
    constexpr fixed_list_t& operator=(std::initializer_list<value_type> values)
    requires (std::copy_constructible<value_type>)
    {
        assign(values);
        return *this;
    }
public:
    constexpr void assign(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= Capacity && "fixed_list_t::assign: count exceeds capacity");
        clear();
        for (size_type i = 0; i < count; ++i)
            emplace_back(value);
    }
    template <std::input_iterator InputIt>
    constexpr void assign(InputIt first, InputIt last)
    {
        fixed_list_t temp{ first, last };
        swap(temp);
    }
    constexpr void assign(std::initializer_list<value_type> values)
    {
        assign(values.begin(), values.end());
    }
public:
    constexpr reference front() noexcept
    {
        assert(m_size > 0 && "fixed_list_t::front: empty container");
        return m_head.next->value.value;
    }
    constexpr const_reference front() const noexcept
    {
        assert(m_size > 0 && "fixed_list_t::front: empty container");
        return m_head.next->value.value;
    }
    constexpr reference back() noexcept
    {
        assert(m_size > 0 && "fixed_list_t::back: empty container");
        return m_head.prev->value.value;
    }
    constexpr const_reference back() const noexcept
    {
        assert(m_size > 0 && "fixed_list_t::back: empty container");
        return m_head.prev->value.value;
    }
public:
    constexpr iterator begin() noexcept { return iterator{ m_head.next }; }
    constexpr const_iterator begin() const noexcept { return const_iterator{ m_head.next }; }
    constexpr const_iterator cbegin() const noexcept { return const_iterator{ m_head.next }; }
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
    constexpr size_type capacity() const noexcept { return Capacity; }
    constexpr size_type max_size() const noexcept { return Capacity; }
    constexpr allocator_type get_allocator() const noexcept { return allocator_type{}; }
public:
    constexpr void resize(const size_type count)
    requires (std::default_initializable<value_type>)
    {
        assert(count <= Capacity && "fixed_list_t::resize: count exceeds capacity");
        while (m_size > count)
            pop_back();
        while (m_size < count)
            emplace_back();
    }
    constexpr void resize(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= Capacity && "fixed_list_t::resize: count exceeds capacity");
        while (m_size > count)
            pop_back();
        while (m_size < count)
            emplace_back(value);
    }
public:
    constexpr void clear() noexcept
    {
        node_type* node = m_head.next;
        while (node != &m_head)
        {
            node_type* next = node->next;
            destroy_value_(node);
            give_node_(node);
            node = next;
        }
        m_head.next = &m_head;
        m_head.prev = &m_head;
        m_size = 0;
    }
    template <typename... Args>
    constexpr iterator emplace(const_iterator position, Args&&... args)
    {
        assert(m_size < Capacity && "fixed_list_t::emplace: capacity exceeded");
        node_type* pos = node_of_(position);
        node_type* node = take_node_();
        try
        {
            std::construct_at(std::addressof(node->value.value), std::forward<Args>(args)...);
        }
        catch (...)
        {
            give_node_(node);
            throw;
        }
        link_before_(pos, node);
        ++m_size;
        return iterator{ node };
    }
    template <typename... Args>
    constexpr reference emplace_front(Args&&... args)
    {
        return *emplace(cbegin(), std::forward<Args>(args)...);
    }
    template <typename... Args>
    constexpr reference emplace_back(Args&&... args)
    {
        return *emplace(cend(), std::forward<Args>(args)...);
    }
    constexpr void push_front(const_reference value) { emplace(cbegin(), value); }
    constexpr void push_front(value_type&& value) { emplace(cbegin(), std::move(value)); }
    constexpr void push_back(const_reference value) { emplace(cend(), value); }
    constexpr void push_back(value_type&& value) { emplace(cend(), std::move(value)); }
    constexpr void pop_front() noexcept
    {
        assert(m_size > 0 && "fixed_list_t::pop_front: empty container");
        remove_node_(m_head.next);
    }
    constexpr void pop_back() noexcept
    {
        assert(m_size > 0 && "fixed_list_t::pop_back: empty container");
        remove_node_(m_head.prev);
    }
    constexpr iterator insert(const_iterator position, const_reference value)
    {
        return emplace(position, value);
    }
    constexpr iterator insert(const_iterator position, value_type&& value)
    {
        return emplace(position, std::move(value));
    }
    constexpr iterator insert(const_iterator position, const size_type count, const_reference value)
    {
        assert(count <= Capacity - m_size && "fixed_list_t::insert: capacity exceeded");
        iterator result = iterator{ node_of_(position) };
        for (size_type i = 0; i < count; ++i)
        {
            iterator inserted = emplace(position, value);
            if (i == 0)
                result = inserted;
        }
        return result;
    }
    template <std::input_iterator InputIt>
    constexpr iterator insert(const_iterator position, InputIt first, InputIt last)
    {
        iterator result = iterator{ node_of_(position) };
        bool first_element = true;
        for (; first != last; ++first)
        {
            iterator inserted = emplace(position, *first);
            if (first_element)
            {
                result = inserted;
                first_element = false;
            }
        }
        return result;
    }
    constexpr iterator insert(const_iterator position, std::initializer_list<value_type> values)
    {
        return insert(position, values.begin(), values.end());
    }
    constexpr iterator erase(const_iterator position)
    {
        node_type* node = node_of_(position);
        assert(node != &m_head && "fixed_list_t::erase: invalid position");
        node_type* next = node->next;
        remove_node_(node);
        return iterator{ next };
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        node_type* stop = node_of_(last);
        node_type* node = node_of_(first);
        while (node != stop)
        {
            node_type* next = node->next;
            remove_node_(node);
            node = next;
        }
        return iterator{ stop };
    }
    constexpr void swap(fixed_list_t& other)
    noexcept (std::is_nothrow_swappable_v<value_type> && std::is_nothrow_move_constructible_v<value_type>)
    {
        if (this == &other)
            return;
        const size_type common = m_size < other.m_size ? m_size : other.m_size;
        iterator lhs = begin();
        iterator rhs = other.begin();
        for (size_type i = 0; i < common; ++i)
        {
            std::swap(*lhs, *rhs);
            ++lhs;
            ++rhs;
        }
        if (m_size > other.m_size)
        {
            while (m_size > common)
            {
                other.emplace_back(std::move(*lhs));
                lhs = erase(lhs);
            }
        }
        else
        {
            while (other.m_size > common)
            {
                emplace_back(std::move(*rhs));
                rhs = other.erase(rhs);
            }
        }
    }
public:
    constexpr void reverse() noexcept
    {
        node_type* node = &m_head;
        do
        {
            node_type* next = node->next;
            std::swap(node->prev, node->next);
            node = next;
        } while (node != &m_head);
    }
    constexpr void remove(const_reference value)
    {
        iterator it = begin();
        while (it != end())
        {
            if (*it == value)
                it = erase(it);
            else
                ++it;
        }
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
    constexpr void splice(const_iterator position, fixed_list_t& other) noexcept
    {
        const bool same_pool = same_pool_(*this, other);
        (void)position;
        assert(same_pool && "fixed_list_t::splice: containers must share the same node pool");
        if (!same_pool)
            return;
    }
    constexpr void splice(const_iterator position, fixed_list_t& other, const_iterator it) noexcept
    {
        const bool same_pool = same_pool_(*this, other);
        assert(same_pool && "fixed_list_t::splice: containers must share the same node pool");
        if (!same_pool)
            return;
        node_type* node = node_of_(it);
        assert(node != &m_head && "fixed_list_t::splice: invalid iterator");
        node_type* position_node = node_of_(position);
        if (position_node == node || position_node == node->next)
            return;
        unlink_(node);
        link_before_(position_node, node);
    }
    constexpr void splice(const_iterator position, fixed_list_t& other, const_iterator first, const_iterator last) noexcept
    {
        const bool same_pool = same_pool_(*this, other);
        assert(same_pool && "fixed_list_t::splice: containers must share the same node pool");
        if (!same_pool)
            return;
        node_type* first_node = node_of_(first);
        node_type* last_node = node_of_(last);
        if (first_node == last_node)
            return;
        assert(first_node != &m_head && "fixed_list_t::splice: invalid range");
        node_type* position_node = node_of_(position);
        if (position_node == first_node || position_node == last_node)
            return;
        for (node_type* node = first_node; node != last_node; node = node->next)
            assert(node != position_node && "fixed_list_t::splice: position inside the spliced range");
        node_type* tail = last_node->prev;
        first_node->prev->next = last_node;
        last_node->prev = first_node->prev;
        node_type* before = position_node->prev;
        before->next = first_node;
        first_node->prev = before;
        tail->next = position_node;
        position_node->prev = tail;
    }
    constexpr void merge(fixed_list_t& other) noexcept
    {
        merge(other, std::less<value_type>{});
    }
    template <typename Compare>
    constexpr void merge(fixed_list_t& other, Compare cmp)
    noexcept (std::is_nothrow_invocable_v<Compare&, const_reference, const_reference>)
    {
        assert(same_pool_(*this, other) && "fixed_list_t::merge: containers must share the same node pool");
        if (this == &other)
            return;
        iterator first = begin();
        iterator first_other = other.begin();
        while (first != end() && first_other != other.end())
        {
            if (cmp(*first_other, *first))
            {
                iterator next = first_other;
                ++next;
                splice(first, other, first_other);
                first_other = next;
            }
            else
                ++first;
        }
        if (first_other != other.end())
            splice(end(), other, first_other, other.end());
    }
private:
    constexpr void init_() noexcept
    {
        m_free = nullptr;
        for (size_type i = Capacity; i > 0; --i)
        {
            node_type* node = &m_nodes[i - 1];
            node->prev = nullptr;
            node->next = m_free;
            m_free = node;
        }
        m_head.prev = &m_head;
        m_head.next = &m_head;
        m_size = 0;
    }
    constexpr node_type* take_node_() noexcept
    {
        node_type* node = m_free;
        m_free = node->next;
        node->prev = nullptr;
        node->next = nullptr;
        return node;
    }
    constexpr void give_node_(node_type* node) noexcept
    {
        node->prev = nullptr;
        node->next = m_free;
        m_free = node;
    }
    static constexpr void link_before_(node_type* position, node_type* node) noexcept
    {
        node->prev = position->prev;
        node->next = position;
        position->prev->next = node;
        position->prev = node;
    }
    static constexpr void unlink_(node_type* node) noexcept
    {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }
    constexpr void remove_node_(node_type* node) noexcept
    {
        unlink_(node);
        destroy_value_(node);
        give_node_(node);
        --m_size;
    }
    constexpr void destroy_value_(node_type* node) noexcept
    {
        if constexpr (s_trivialDtor)
        {
            (void)node;
        }
        else
        {
            std::destroy_at(std::addressof(node->value.value));
        }
    }
    constexpr void destroy_all_() noexcept
    {
        node_type* node = m_head.next;
        while (node != &m_head)
        {
            destroy_value_(node);
            node = node->next;
        }
        m_size = 0;
    }
    static constexpr node_type* node_of_(const_iterator position) noexcept
    {
        return const_cast<node_type*>(position.node());
    }
    static constexpr bool same_pool_(const fixed_list_t& lhs, const fixed_list_t& rhs) noexcept
    {
        return std::addressof(lhs) == std::addressof(rhs);
    }
    constexpr void copy_from_(const fixed_list_t& other)
    {
        for (const_reference value : other)
            emplace_back(value);
    }
    constexpr void move_from_(fixed_list_t& other)
    {
        for (iterator it = other.begin(); it != other.end(); ++it)
            emplace_back(std::move(*it));
        other.clear();
    }
    constexpr void reattach_(node_type* list) noexcept
    {
        node_type* prev = &m_head;
        node_type* node = list;
        while (node != nullptr)
        {
            node->prev = prev;
            prev->next = node;
            prev = node;
            node = node->next;
        }
        prev->next = &m_head;
        m_head.prev = prev;
    }
    template <typename Compare>
    constexpr void sort_by_(Compare cmp)
    {
        if (m_size < 2)
            return;
        node_type* list = m_head.next;
        node_type* p = nullptr;
        node_type* q = nullptr;
        node_type* tail = nullptr;
        try
        {
            m_head.prev->next = nullptr;
            size_type insize = 1;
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
                    for (size_type i = 0; i < insize && q != nullptr; ++i)
                    {
                        ++psize;
                        q = q->next;
                    }
                    size_type qsize = insize;
                    while (psize > 0 || (qsize > 0 && q != nullptr))
                    {
                        node_type* e = nullptr;
                        if (psize == 0)
                        {
                            e = q;
                            q = q->next;
                            --qsize;
                        }
                        else if (qsize == 0 || q == nullptr)
                        {
                            e = p;
                            p = p->next;
                            --psize;
                        }
                        else if (cmp(q->value.value, p->value.value))
                        {
                            e = q;
                            q = q->next;
                            --qsize;
                        }
                        else
                        {
                            e = p;
                            p = p->next;
                            --psize;
                        }
                        if (tail != nullptr)
                            tail->next = e;
                        else
                            list = e;
                        tail = e;
                    }
                    p = q;
                }
                tail->next = nullptr;
                if (nmerges <= 1)
                    break;
                insize *= 2;
            }
            reattach_(list);
        }
        catch (...)
        {
            node_type* rest = p != nullptr ? p : q;
            if (tail != nullptr)
                tail->next = rest;
            else
                list = rest;
            reattach_(list);
            throw;
        }
    }
};

// MARK: fixed_list compare
template <typename T, size_t Capacity>
constexpr bool operator==(const fixed_list_t<T, Capacity>& lhs, const fixed_list_t<T, Capacity>& rhs)
{
    if (lhs.size() != rhs.size())
        return false;
    auto lit = lhs.begin();
    auto rit = rhs.begin();
    for (; lit != lhs.end(); ++lit, ++rit)
    {
        if (!(*lit == *rit))
            return false;
    }
    return true;
}

template <typename T, size_t Capacity>
requires (requires (const T& a, const T& b) { a <=> b; })
constexpr auto operator<=>(const fixed_list_t<T, Capacity>& lhs, const fixed_list_t<T, Capacity>& rhs)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, size_t Capacity>
constexpr void swap(fixed_list_t<T, Capacity>& lhs, fixed_list_t<T, Capacity>& rhs)
noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename T, size_t Capacity> using fixed_list = ::kawaii_internal::utl::fixed_list_t<T, Capacity>;
}
