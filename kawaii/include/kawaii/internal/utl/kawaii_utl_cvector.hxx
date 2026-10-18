// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <algorithm>
#include <compare>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
template <typename T, size_t Capacity>
class cvector_t final
{
    static_assert(Capacity > 0, "cvector_t capacity must be greater than 0");
    static_assert(std::is_trivial_v<T>, "cvector_t only accepts trivial types (all slots are constructed up front, no lifecycle management)");
public:
    using value_type = T;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = pointer;
    using const_iterator = const_pointer;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    using allocator_type = std::allocator<value_type>;
private:
    value_type m_data[Capacity] {};
    size_type m_size { 0 };
public:
    constexpr cvector_t() noexcept = default;
    explicit constexpr cvector_t(const size_type count) { resize(count); }
    constexpr cvector_t(const size_type count, const_reference value) { assign(count, value); }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr cvector_t(InputIt first, InputIt last) { assign(first, last); }
    constexpr cvector_t(std::initializer_list<value_type> values) { assign(values.begin(), values.end()); }
    constexpr cvector_t(const cvector_t& other) { assign(other.begin(), other.end()); }
    constexpr cvector_t(cvector_t&& other) noexcept { assign(other.begin(), other.end()); other.reset_(); }
    constexpr ~cvector_t() = default;
public:
    constexpr cvector_t& operator=(const cvector_t& other)
    {
        if (this != &other)
            assign(other.begin(), other.end());
        return *this;
    }
    constexpr cvector_t& operator=(cvector_t&& other) noexcept
    {
        if (this == &other) return *this;
        assign(other.begin(), other.end());
        other.reset_();
        return *this;
    }
    constexpr cvector_t& operator=(std::initializer_list<value_type> values)
    {
        assign(values.begin(), values.end());
        return *this;
    }
public:
    constexpr void assign(const size_type count, const_reference value)
    {
        if (count > Capacity)
            throw std::length_error("cvector_t::assign: count exceeds capacity");
        const value_type temp = value;
        for (size_type i = 0; i < count; i++)
            m_data[i] = temp;
        m_size = count;
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr void assign(InputIt first, InputIt last)
    {
        cvector_t temp;
        for (; first != last; ++first)
        {
            if (temp.m_size == Capacity)
                throw std::length_error("cvector_t::assign: range exceeds capacity");
            temp.m_data[temp.m_size++] = *first;
        }
        swap(temp);
    }
    constexpr void assign(std::initializer_list<value_type> values) { assign(values.begin(), values.end()); }
public:
    constexpr reference operator[](const size_type index) noexcept { return m_data[index]; }
    constexpr const_reference operator[](const size_type index) const noexcept { return m_data[index]; }
    constexpr reference at(const size_type index)
    {
        if (index >= m_size)
            throw std::out_of_range("cvector_t::at: index out of range");
        return m_data[index];
    }
    constexpr const_reference at(const size_type index) const
    {
        if (index >= m_size)
            throw std::out_of_range("cvector_t::at: index out of range");
        return m_data[index];
    }
    constexpr reference front() noexcept { return m_data[0]; }
    constexpr const_reference front() const noexcept { return m_data[0]; }
    constexpr reference back() noexcept { return m_data[m_size - 1]; }
    constexpr const_reference back() const noexcept { return m_data[m_size - 1]; }
    constexpr pointer data() noexcept { return m_data; }
    constexpr const_pointer data() const noexcept { return m_data; }
    constexpr iterator begin() noexcept { return m_data; }
    constexpr const_iterator begin() const noexcept { return m_data; }
    constexpr const_iterator cbegin() const noexcept { return m_data; }
    constexpr iterator end() noexcept { return data() + m_size; }
    constexpr const_iterator end() const noexcept { return data() + m_size; }
    constexpr const_iterator cend() const noexcept { return data() + m_size; }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator(cend()); }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator(cbegin()); }
public:
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr size_type size() const noexcept { return m_size; }
    constexpr size_type capacity() const noexcept { return Capacity; }
    constexpr size_type max_size() const noexcept { return Capacity; }
    constexpr void reserve(const size_type new_cap)
    {
        if (new_cap > Capacity)
            throw std::length_error("cvector_t::reserve: capacity exceeded");
    }
    constexpr void shrink_to_fit() noexcept {}
    constexpr allocator_type get_allocator() const noexcept { return allocator_type {}; }
public:
    constexpr void clear() noexcept { reset_(); }
    constexpr iterator insert(const_iterator position, const_reference value)
    {
        const size_type index = position_index_(position);
        insert_guard_(index, 1);
        const value_type temp = value;
        move_tail_(index, 1);
        m_data[index] = temp;
        m_size++;
        return data() + index;
    }
    constexpr iterator insert(const_iterator position, value_type&& value)
    {
        const size_type index = position_index_(position);
        insert_guard_(index, 1);
        value_type temp = std::move(value);
        move_tail_(index, 1);
        m_data[index] = std::move(temp);
        m_size++;
        return data() + index;
    }
    constexpr iterator insert(const_iterator position, const size_type count, const_reference value)
    {
        const size_type index = position_index_(position);
        if (count == 0) return data() + index;
        insert_guard_(index, count);
        const value_type temp = value;
        move_tail_(index, count);
        for (size_type i = 0; i < count; i++)
            m_data[index + i] = temp;
        m_size += count;
        return data() + index;
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr iterator insert(const_iterator position, InputIt first, InputIt last)
    {
        const size_type index = position_index_(position);
        if (index > m_size)
            throw std::out_of_range("cvector_t::insert: position out of range");
        if (first == last) return data() + index;

        cvector_t temp;
        for (; first != last; ++first)
        {
            if (temp.m_size == Capacity)
                throw std::length_error("cvector_t::insert: range exceeds capacity");
            temp.m_data[temp.m_size++] = *first;
        }
        if (temp.m_size > Capacity - m_size)
            throw std::length_error("cvector_t::insert: capacity exceeded");

        move_tail_(index, temp.m_size);
        for (size_type i = 0; i < temp.m_size; ++i)
            m_data[index + i] = temp.m_data[i];
        m_size += temp.m_size;
        return data() + index;
    }
    constexpr iterator insert(const_iterator position, std::initializer_list<value_type> values)
    {
        return insert(position, values.begin(), values.end());
    }
    template <typename... Args>
    constexpr iterator emplace(const_iterator position, Args&&... args)
    {
        const size_type index = position_index_(position);
        insert_guard_(index, 1);
        value_type temp(std::forward<Args>(args)...);
        move_tail_(index, 1);
        m_data[index] = std::move(temp);
        m_size++;
        return data() + index;
    }
    constexpr iterator erase(const_iterator position)
    {
        if (position == cend())
            throw std::out_of_range("cvector_t::erase: end iterator");
        return erase(position, position + 1);
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        const size_type index = position_index_(first);
        const size_type last_index = position_index_(last);
        if (index > m_size || last_index > m_size || index > last_index)
            throw std::out_of_range("cvector_t::erase: invalid range");

        const size_type count = last_index - index;
        if (count == 0) return data() + index;

        const size_type moved = m_size - index - count;
        for (size_type i = 0; i < moved; i++)
            m_data[index + i] = std::move(m_data[index + count + i]);
        m_size -= count;
        return data() + index;
    }
    constexpr void push_back(const_reference value)
    {
        if (full())
            throw std::length_error("cvector_t::push_back: capacity exceeded");
        m_data[m_size++] = value;
    }
    constexpr void push_back(value_type&& value)
    {
        if (full())
            throw std::length_error("cvector_t::push_back: capacity exceeded");
        m_data[m_size++] = std::move(value);
    }
    template <typename... Args>
    constexpr reference emplace_back(Args&&... args)
    {
        if (full())
            throw std::length_error("cvector_t::emplace_back: capacity exceeded");
        m_data[m_size] = value_type(std::forward<Args>(args)...);
        return m_data[m_size++];
    }
    constexpr void pop_back()
    {
        if (m_size == 0)
            throw std::out_of_range("cvector_t::pop_back: empty container");
        --m_size;
    }
    constexpr void resize(const size_type count)
    {
        if (count > Capacity)
            throw std::length_error("cvector_t::resize: count exceeds capacity");
        for (size_type i = m_size; i < count; i++)
            m_data[i] = value_type {};
        m_size = count;
    }
    constexpr void resize(const size_type count, const_reference value)
    {
        if (count > Capacity)
            throw std::length_error("cvector_t::resize: count exceeds capacity");
        if (count > m_size)
        {
            const value_type temp = value;
            for (size_type i = m_size; i < count; i++)
                m_data[i] = temp;
        }
        m_size = count;
    }
    constexpr void swap(cvector_t& other) noexcept
    {
        if (this == &other) return;
        for (size_type i = 0; i < Capacity; ++i)
            std::swap(m_data[i], other.m_data[i]);
        std::swap(m_size, other.m_size);
    }
public:
    constexpr bool full() const noexcept { return m_size == Capacity; }
    constexpr size_type remaining() const noexcept { return Capacity - m_size; }
    constexpr bool try_push_back(const_reference value)
    {
        if (full()) return false;
        m_data[m_size++] = value;
        return true;
    }
    constexpr bool try_push_back(value_type&& value)
    {
        if (full()) return false;
        m_data[m_size++] = std::move(value);
        return true;
    }
    template <typename... Args>
    constexpr pointer try_emplace_back(Args&&... args)
    {
        if (full()) return nullptr;
        m_data[m_size] = value_type(std::forward<Args>(args)...);
        return data() + m_size++;
    }
    constexpr void push_back_evict_front(const_reference value)
    {
        value_type temp = value;
        if (full())
            pop_front();
        push_back(std::move(temp));
    }
    constexpr void push_back_evict_front(value_type&& value)
    {
        value_type temp = std::move(value);
        if (full())
            pop_front();
        push_back(std::move(temp));
    }
    constexpr void pop_front()
    {
        if (m_size == 0)
            throw std::out_of_range("cvector_t::pop_front: empty container");
        erase(cbegin(), cbegin() + 1);
    }
private:
    constexpr size_type position_index_(const_iterator position) const noexcept
    {
        return static_cast<size_type>(position - m_data);
    }
    constexpr void reset_() noexcept { m_size = 0; }
    constexpr void insert_guard_(const size_type index, const size_type count)
    {
        if (index > m_size)
            throw std::out_of_range("cvector_t::insert: position out of range");
        if (count > Capacity - m_size)
            throw std::length_error("cvector_t::insert: capacity exceeded");
    }
    constexpr void move_tail_(const size_type index, const size_type count)
    {
        if (m_size == index) return;
        for (size_type i = m_size; i > index; i--)
            m_data[i + count - 1] = std::move(m_data[i - 1]);
    }
};
template <typename T, size_t Capacity>
constexpr bool operator==(const cvector_t<T, Capacity>& lhs, const cvector_t<T, Capacity>& rhs)
{
    if (lhs.size() != rhs.size()) return false;
    for (size_t i = 0; i < lhs.size(); ++i)
        if (!(lhs[i] == rhs[i])) return false;
    return true;
}

template <typename T, size_t Capacity>
requires (requires(const T& a, const T& b) { a <=> b; })
constexpr auto operator<=>(const cvector_t<T, Capacity>& lhs, const cvector_t<T, Capacity>& rhs)
{
    return std::lexicographical_compare_three_way(
        lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}
template <typename T, size_t Capacity>
constexpr void swap(cvector_t<T, Capacity>& lhs, cvector_t<T, Capacity>& rhs) noexcept
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename T, size_t Capacity>
using cvector = ::kawaii_internal::utl::cvector_t<T, Capacity>;
}
