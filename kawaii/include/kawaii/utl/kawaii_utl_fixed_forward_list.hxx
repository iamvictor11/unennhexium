// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_FIXED_FORWARD_LIST_HXX
#define KAWAII_UTL_KAWAII_UTL_FIXED_FORWARD_LIST_HXX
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
// MARK: detail
namespace fixed_forward_list_detail
{
template <typename T>
struct node_T
{
    node_T* next { nullptr };
    union value_storage_T
    {
        T value;
        constexpr value_storage_T() {}
        constexpr ~value_storage_T() {}
    } value;
};

template <typename T, bool Const>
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
private:
    node_pointer m_node { nullptr };
public:
    constexpr iterator_T() noexcept = default;
    explicit constexpr iterator_T(node_pointer node) noexcept : m_node{ node } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr iterator_T(const iterator_T<T, OtherConst>& other) noexcept : m_node{ other.node() } {}
public:
    constexpr reference operator*() const noexcept { return m_node->value.value; }
    constexpr pointer operator->() const noexcept { return std::addressof(m_node->value.value); }
    constexpr iterator_T& operator++() noexcept
    {
        m_node = m_node->next;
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

template <typename T, bool LhsConst, bool RhsConst>
constexpr bool operator==(const iterator_T<T, LhsConst>& lhs, const iterator_T<T, RhsConst>& rhs) noexcept
{
    return lhs.node() == rhs.node();
}
}

// MARK: fixed_forward_list_T
template <typename T, size_t Capacity>
class fixed_forward_list_T final
{
    static_assert(Capacity > 0, "fixed_forward_list capacity must be greater than 0");
    static_assert(std::destructible<T>, "fixed_forward_list requires a destructible element type");
    static_assert(!std::is_const_v<T>, "fixed_forward_list requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "fixed_forward_list requires an object type");
public:
    using value_type = T;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = fixed_forward_list_detail::iterator_T<value_type, false>;
    using const_iterator = fixed_forward_list_detail::iterator_T<value_type, true>;
    using allocator_type = std::allocator<value_type>;
private:
    using node_type = fixed_forward_list_detail::node_T<value_type>;
    static constexpr bool s_trivialDtor = std::is_trivially_destructible_v<value_type>;
private:
    node_type m_nodes[Capacity];
    node_type m_head;
    size_type m_size { 0 };
    node_type* m_free { nullptr };
public:
    constexpr fixed_forward_list_T() noexcept { init_(); }
    explicit constexpr fixed_forward_list_T(const size_type count)
    requires (std::default_initializable<value_type>)
    {
        init_();
        assert(count <= Capacity && "fixed_forward_list: count exceeds capacity");
        node_type* tail = &m_head;
        try
        {
            for (size_type i = 0; i < count; ++i)
                tail = make_after_(tail);
        }
        catch (...)
        {
            destroy_all_();
            throw;
        }
    }
    constexpr fixed_forward_list_T(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        init_();
        assert(count <= Capacity && "fixed_forward_list: count exceeds capacity");
        node_type* tail = &m_head;
        try
        {
            for (size_type i = 0; i < count; ++i)
                tail = make_after_(tail, value);
        }
        catch (...)
        {
            destroy_all_();
            throw;
        }
    }
    template <std::input_iterator InputIt>
    constexpr fixed_forward_list_T(InputIt first, InputIt last)
    {
        init_();
        node_type* tail = &m_head;
        try
        {
            for (; first != last; ++first)
            {
                assert(m_size < Capacity && "fixed_forward_list: range exceeds capacity");
                tail = make_after_(tail, *first);
            }
        }
        catch (...)
        {
            destroy_all_();
            throw;
        }
    }
    constexpr fixed_forward_list_T(std::initializer_list<value_type> values) : fixed_forward_list_T(values.begin(), values.end()) {}
    constexpr fixed_forward_list_T(const fixed_forward_list_T& other)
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
    constexpr fixed_forward_list_T(fixed_forward_list_T&& other) noexcept (std::is_nothrow_move_constructible_v<value_type>)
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
    constexpr ~fixed_forward_list_T()
    {
        if constexpr (!s_trivialDtor)
            destroy_all_();
    }
public:
    constexpr fixed_forward_list_T& operator=(const fixed_forward_list_T& other)
    requires (std::copy_constructible<value_type>)
    {
        if (this != &other)
        {
            clear();
            copy_from_(other);
        }
        return *this;
    }
    constexpr fixed_forward_list_T& operator=(fixed_forward_list_T&& other)
    noexcept (std::is_nothrow_move_constructible_v<value_type>)
    {
        if (this != &other)
        {
            clear();
            move_from_(other);
        }
        return *this;
    }
    constexpr fixed_forward_list_T& operator=(std::initializer_list<value_type> values)
    requires (std::copy_constructible<value_type>)
    {
        assign(values);
        return *this;
    }
public:
    constexpr void assign(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= Capacity && "fixed_forward_list::assign: count exceeds capacity");
        clear();
        node_type* tail = &m_head;
        for (size_type i = 0; i < count; ++i)
            tail = make_after_(tail, value);
    }
    template <std::input_iterator InputIt>
    constexpr void assign(InputIt first, InputIt last)
    {
        fixed_forward_list_T temp{ first, last };
        swap(temp);
    }
    constexpr void assign(std::initializer_list<value_type> values)
    {
        assign(values.begin(), values.end());
    }
public:
    constexpr reference front() noexcept
    {
        assert(m_size > 0 && "fixed_forward_list::front: empty container");
        return m_head.next->value.value;
    }
    constexpr const_reference front() const noexcept
    {
        assert(m_size > 0 && "fixed_forward_list::front: empty container");
        return m_head.next->value.value;
    }
public:
    constexpr iterator before_begin() noexcept { return iterator{ &m_head }; }
    constexpr const_iterator before_begin() const noexcept { return const_iterator{ &m_head }; }
    constexpr const_iterator cbefore_begin() const noexcept { return const_iterator{ &m_head }; }
    constexpr iterator begin() noexcept { return iterator{ m_head.next }; }
    constexpr const_iterator begin() const noexcept { return const_iterator{ m_head.next }; }
    constexpr const_iterator cbegin() const noexcept { return const_iterator{ m_head.next }; }
    constexpr iterator end() noexcept { return iterator{ nullptr }; }
    constexpr const_iterator end() const noexcept { return const_iterator{ nullptr }; }
    constexpr const_iterator cend() const noexcept { return const_iterator{ nullptr }; }
public:
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr auto size() const noexcept -> size_type { return m_size; }
    constexpr size_type capacity() const noexcept { return Capacity; }
    constexpr size_type max_size() const noexcept { return Capacity; }
    constexpr allocator_type get_allocator() const noexcept { return allocator_type{}; }
public:
    constexpr void resize(const size_type count)
    requires (std::default_initializable<value_type>)
    {
        assert(count <= Capacity && "fixed_forward_list::resize: count exceeds capacity");
        if (count < m_size)
        {
            truncate_after_(advance_node_(&m_head, count));
            return;
        }
        node_type* tail = advance_node_(&m_head, m_size);
        while (m_size < count)
            tail = make_after_(tail);
    }
    constexpr void resize(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= Capacity && "fixed_forward_list::resize: count exceeds capacity");
        if (count < m_size)
        {
            truncate_after_(advance_node_(&m_head, count));
            return;
        }
        node_type* tail = advance_node_(&m_head, m_size);
        while (m_size < count)
            tail = make_after_(tail, value);
    }
public:
    constexpr void clear() noexcept
    {
        truncate_after_(&m_head);
    }
    template <typename... Args>
    constexpr iterator emplace_after(const_iterator position, Args&&... args)
    {
        return iterator{ make_after_(node_of_(position), std::forward<Args>(args)...) };
    }
    template <typename... Args>
    constexpr reference emplace_front(Args&&... args)
    {
        return *emplace_after(cbefore_begin(), std::forward<Args>(args)...);
    }
    constexpr void push_front(const_reference value) { emplace_after(cbefore_begin(), value); }
    constexpr void push_front(value_type&& value) { emplace_after(cbefore_begin(), std::move(value)); }
    constexpr void pop_front() noexcept
    {
        assert(m_size > 0 && "fixed_forward_list::pop_front: empty container");
        remove_after_(&m_head);
    }
    constexpr iterator insert_after(const_iterator position, const_reference value)
    {
        return emplace_after(position, value);
    }
    constexpr iterator insert_after(const_iterator position, value_type&& value)
    {
        return emplace_after(position, std::move(value));
    }
    constexpr iterator insert_after(const_iterator position, const size_type count, const_reference value)
    {
        assert(count <= Capacity - m_size && "fixed_forward_list::insert_after: capacity exceeded");
        iterator result = iterator{ node_of_(position) };
        for (size_type i = 0; i < count; ++i)
            result = emplace_after(result, value);
        return result;
    }
    template <std::input_iterator InputIt>
    constexpr iterator insert_after(const_iterator position, InputIt first, InputIt last)
    {
        iterator result = iterator{ node_of_(position) };
        for (; first != last; ++first)
            result = emplace_after(result, *first);
        return result;
    }
    constexpr iterator insert_after(const_iterator position, std::initializer_list<value_type> values)
    {
        return insert_after(position, values.begin(), values.end());
    }
    constexpr iterator erase_after(const_iterator position)
    {
        return iterator{ remove_after_(node_of_(position)) };
    }
    constexpr iterator erase_after(const_iterator first, const_iterator last)
    {
        node_type* prev = node_of_(first);
        node_type* stop = node_of_(last);
        while (prev->next != stop)
            remove_after_(prev);
        return iterator{ stop };
    }
    constexpr void swap(fixed_forward_list_T& other)
    noexcept (std::is_nothrow_swappable_v<value_type> && std::is_nothrow_move_constructible_v<value_type>)
    {
        if (this == &other)
            return;
        const size_type common = m_size < other.m_size ? m_size : other.m_size;
        node_type* lhs = m_head.next;
        node_type* rhs = other.m_head.next;
        for (size_type i = 0; i < common; ++i)
        {
            std::swap(lhs->value.value, rhs->value.value);
            lhs = lhs->next;
            rhs = rhs->next;
        }
        if (m_size > other.m_size)
        {
            node_type* prev = advance_node_(&m_head, common);
            node_type* tail = advance_node_(&other.m_head, other.m_size);
            while (m_size > common)
            {
                tail = other.make_after_(tail, std::move(prev->next->value.value));
                remove_after_(prev);
            }
        }
        else if (other.m_size > m_size)
        {
            node_type* prev = advance_node_(&other.m_head, common);
            node_type* tail = advance_node_(&m_head, m_size);
            while (other.m_size > common)
            {
                tail = make_after_(tail, std::move(prev->next->value.value));
                other.remove_after_(prev);
            }
        }
    }
public:
    constexpr void reverse() noexcept
    {
        if (m_size < 2)
            return;
        node_type* prev = nullptr;
        node_type* node = m_head.next;
        while (node != nullptr)
        {
            node_type* next = node->next;
            node->next = prev;
            prev = node;
            node = next;
        }
        m_head.next = prev;
    }
    constexpr void remove(const_reference value)
    {
        node_type* prev = &m_head;
        node_type* node = m_head.next;
        while (node != nullptr)
        {
            if (node->value.value == value)
            {
                remove_after_(prev);
                node = prev->next;
            }
            else
            {
                prev = node;
                node = node->next;
            }
        }
    }
    template <typename Predicate>
    constexpr void remove_if(Predicate pred)
    {
        node_type* prev = &m_head;
        node_type* node = m_head.next;
        while (node != nullptr)
        {
            if (pred(node->value.value))
            {
                remove_after_(prev);
                node = prev->next;
            }
            else
            {
                prev = node;
                node = node->next;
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
        node_type* node = m_head.next;
        while (node != nullptr)
        {
            node_type* next = node->next;
            while (next != nullptr && pred(node->value.value, next->value.value))
            {
                next = remove_after_(node);
            }
            node = node->next;
        }
    }
    constexpr void sort() { sort_by_(std::less<value_type>{}); }
    template <typename Compare>
    constexpr void sort(Compare cmp) { sort_by_(cmp); }
public:
    constexpr void splice_after(const_iterator position, fixed_forward_list_T& other) noexcept
    {
        const bool same_pool = same_pool_(*this, other);
        (void)position;
        assert(same_pool && "fixed_forward_list::splice_after: containers must share the same node pool");
        if (!same_pool)
            return;
    }
    constexpr void splice_after(const_iterator position, fixed_forward_list_T& other, const_iterator it) noexcept
    {
        const bool same_pool = same_pool_(*this, other);
        assert(same_pool && "fixed_forward_list::splice_after: containers must share the same node pool");
        if (!same_pool)
            return;
        node_type* previous = node_of_(it);
        node_type* position_previous = node_of_(position);
        assert(previous != nullptr && previous->next != nullptr && "fixed_forward_list::splice_after: invalid iterator");
        assert(position_previous != nullptr && "fixed_forward_list::splice_after: invalid position");
        if (previous == nullptr || previous->next == nullptr || position_previous == nullptr)
            return;
        node_type* node = previous->next;
        if (position_previous == previous || position_previous == node)
            return;
        previous->next = node->next;
        node->next = position_previous->next;
        position_previous->next = node;
    }
    constexpr void splice_after(
        const_iterator position,
        fixed_forward_list_T& other,
        const_iterator first,
        const_iterator last
    ) noexcept
    {
        const bool same_pool = same_pool_(*this, other);
        assert(same_pool && "fixed_forward_list::splice_after: containers must share the same node pool");
        if (!same_pool)
            return;
        if (first == last)
            return;
        node_type* before_first = node_of_(first);
        node_type* stop = node_of_(last);
        node_type* position_previous = node_of_(position);
        assert(before_first != nullptr && before_first->next != nullptr && "fixed_forward_list::splice_after: invalid range");
        assert(position_previous != nullptr && "fixed_forward_list::splice_after: invalid position");
        if (before_first == nullptr || before_first->next == nullptr || position_previous == nullptr)
            return;
        if (before_first->next == stop)
            return;
        if (position_previous == before_first || position_previous == stop)
            return;
        for (node_type* node = before_first->next; node != stop; node = node->next)
            assert(node != position_previous && "fixed_forward_list::splice_after: position inside the spliced range");
        node_type* first_node = before_first->next;
        node_type* tail = first_node;
        while (tail->next != stop)
            tail = tail->next;
        before_first->next = stop;
        tail->next = position_previous->next;
        position_previous->next = first_node;
    }
    constexpr void merge(fixed_forward_list_T& other) noexcept
    {
        merge(other, std::less<value_type>{});
    }
    template <typename Compare>
    constexpr void merge(fixed_forward_list_T& other, Compare cmp)
    noexcept (std::is_nothrow_invocable_v<Compare&, const_reference, const_reference>)
    {
        assert(same_pool_(*this, other) && "fixed_forward_list::merge: containers must share the same node pool");
        if (this == &other)
            return;
        node_type* left_previous = &m_head;
        node_type* left = m_head.next;
        node_type* right_previous = &other.m_head;
        node_type* right = other.m_head.next;
        while (left != nullptr && right != nullptr)
        {
            if (cmp(right->value.value, left->value.value))
            {
                node_type* next_right = right->next;
                right_previous->next = next_right;
                right->next = left;
                left_previous->next = right;
                left_previous = right;
                right = next_right;
            }
            else
            {
                left_previous = left;
                left = left->next;
            }
        }
        if (right != nullptr)
            left_previous->next = right;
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
        m_head.next = nullptr;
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
            std::destroy_at(std::addressof(node->value.value));
        }
    }
    constexpr void destroy_all_() noexcept
    {
        node_type* node = m_head.next;
        while (node != nullptr)
        {
            destroy_value_(node);
            node = node->next;
        }
        m_head.next = nullptr;
        m_size = 0;
    }
    static constexpr node_type* node_of_(const_iterator position) noexcept
    {
        return const_cast<node_type*>(position.node());
    }
    static constexpr bool same_pool_(const fixed_forward_list_T& lhs, const fixed_forward_list_T& rhs) noexcept
    {
        return std::addressof(lhs) == std::addressof(rhs);
    }
    static constexpr node_type* advance_node_(node_type* node, const size_type steps) noexcept
    {
        for (size_type i = 0; i < steps; ++i)
            node = node->next;
        return node;
    }
    template <typename... Args>
    constexpr node_type* make_after_(node_type* prev, Args&&... args)
    {
        assert(m_size < Capacity && "fixed_forward_list: capacity exceeded");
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
        node->next = prev->next;
        prev->next = node;
        ++m_size;
        return node;
    }
    constexpr node_type* remove_after_(node_type* prev) noexcept
    {
        node_type* node = prev->next;
        assert(node != nullptr && "fixed_forward_list: invalid position");
        prev->next = node->next;
        destroy_value_(node);
        give_node_(node);
        --m_size;
        return prev->next;
    }
    constexpr void truncate_after_(node_type* prev) noexcept
    {
        node_type* node = prev->next;
        prev->next = nullptr;
        while (node != nullptr)
        {
            node_type* next = node->next;
            destroy_value_(node);
            give_node_(node);
            --m_size;
            node = next;
        }
    }
    constexpr void copy_from_(const fixed_forward_list_T& other)
    {
        node_type* tail = &m_head;
        for (const node_type* node = other.m_head.next; node != nullptr; node = node->next)
            tail = make_after_(tail, node->value.value);
    }
    constexpr void move_from_(fixed_forward_list_T& other)
    {
        node_type* tail = &m_head;
        for (node_type* node = other.m_head.next; node != nullptr; node = node->next)
            tail = make_after_(tail, std::move(node->value.value));
        other.clear();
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
            m_head.next = list;
        }
        catch (...)
        {
            node_type* rest = p != nullptr ? p : q;
            if (tail != nullptr)
                tail->next = rest;
            else
                list = rest;
            m_head.next = list;
            throw;
        }
    }
};

template <typename T, size_t Capacity>
constexpr bool operator==(
    const fixed_forward_list_T<T, Capacity>& lhs,
    const fixed_forward_list_T<T, Capacity>& rhs
)
{
    auto lit = lhs.begin();
    auto rit = rhs.begin();
    while (true)
    {
        if (lit == lhs.end())
            return rit == rhs.end();
        if (rit == rhs.end())
            return false;
        if (!(*lit == *rit))
            return false;
        ++lit;
        ++rit;
    }
}

template <typename T, size_t Capacity>
requires (requires (const T& a, const T& b) { a <=> b; })
constexpr auto operator<=>(
    const fixed_forward_list_T<T, Capacity>& lhs,
    const fixed_forward_list_T<T, Capacity>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, size_t Capacity>
constexpr void swap(fixed_forward_list_T<T, Capacity>& lhs, fixed_forward_list_T<T, Capacity>& rhs)
noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename T, size_t Capacity>
using fixed_forward_list = ::kawaii_internal::utl::fixed_forward_list_T<T, Capacity>;
}

#endif
