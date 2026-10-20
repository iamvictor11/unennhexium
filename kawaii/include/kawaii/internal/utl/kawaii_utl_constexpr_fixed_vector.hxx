// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
// MARK: constexpr_fixed_vector_t
template <typename T, size_t Capacity>
class constexpr_fixed_vector_t final
{
    static_assert(Capacity > 0, "constexpr_fixed_vector_t capacity must be greater than 0");
    static_assert(std::destructible<T>, "constexpr_fixed_vector_t requires a destructible element type");
    static_assert(!std::is_const_v<T>, "constexpr_fixed_vector_t requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "constexpr_fixed_vector_t requires an object type");
    static_assert(
        std::default_initializable<T>,
        "constexpr_fixed_vector_t requires a default-initializable element type"
    );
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
    static constexpr bool s_trivial_copy = std::is_trivially_copyable_v<value_type>;
private:
    value_type m_arr[Capacity]{};
    size_type m_size{ 0 };
public:
    constexpr constexpr_fixed_vector_t() = default;
    explicit constexpr constexpr_fixed_vector_t(const size_type count)
    requires (std::default_initializable<value_type>)
    {
        assert(count <= Capacity && "constexpr_fixed_vector_t: count exceeds capacity");
        for (size_type i = 0; i < count; ++i)
            m_arr[i] = value_type{};
        m_size = count;
    }
    constexpr constexpr_fixed_vector_t(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= Capacity && "constexpr_fixed_vector_t: count exceeds capacity");
        const value_type value_copy{ value };
        for (size_type i = 0; i < count; ++i)
            m_arr[i] = value_copy;
        m_size = count;
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr constexpr_fixed_vector_t(InputIt first, InputIt last)
    {
        for (; first != last; ++first)
        {
            assert(m_size < Capacity && "constexpr_fixed_vector_t: range exceeds capacity");
            m_arr[m_size] = *first;
            ++m_size;
        }
    }
    constexpr constexpr_fixed_vector_t(std::initializer_list<value_type> values)
        : constexpr_fixed_vector_t(values.begin(), values.end()) {}
    constexpr constexpr_fixed_vector_t(const constexpr_fixed_vector_t& other)
    requires (std::copy_constructible<value_type>)
    {
        copy_from_(other);
    }
    constexpr constexpr_fixed_vector_t(constexpr_fixed_vector_t&& other)
    noexcept(std::is_nothrow_move_assignable_v<value_type>)
    {
        move_from_(other);
    }
public:
    constexpr constexpr_fixed_vector_t& operator=(const constexpr_fixed_vector_t& other)
    requires (std::copy_constructible<value_type> && std::assignable_from<value_type&, const value_type&>)
    {
        if (this != &other)
        {
            if constexpr (s_trivial_copy)
            {
                if (!std::is_constant_evaluated())
                {
                    if (other.m_size > 0)
                        std::memcpy(data(), other.data(), other.m_size * sizeof(value_type));
                    m_size = other.m_size;
                    return *this;
                }
            }
            for (size_type i = 0; i < other.m_size; ++i)
                m_arr[i] = other.m_arr[i];
            m_size = other.m_size;
        }
        return *this;
    }
    constexpr constexpr_fixed_vector_t& operator=(constexpr_fixed_vector_t&& other)
    noexcept(std::is_nothrow_move_constructible_v<value_type> && std::is_nothrow_move_assignable_v<value_type>)
    {
        if (this != &other)
        {
            if constexpr (s_trivial_copy)
            {
                if (!std::is_constant_evaluated())
                {
                    if (other.m_size > 0)
                        std::memcpy(data(), other.data(), other.m_size * sizeof(value_type));
                    m_size = other.m_size;
                    other.m_size = 0;
                    return *this;
                }
            }
            for (size_type i = 0; i < other.m_size; ++i)
                m_arr[i] = std::move(other.m_arr[i]);
            m_size = other.m_size;
            other.m_size = 0;
        }
        return *this;
    }
    constexpr constexpr_fixed_vector_t& operator=(std::initializer_list<value_type> values)
    requires (std::copy_constructible<value_type>)
    {
        assign(values);
        return *this;
    }
public:
    constexpr void assign(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= Capacity && "constexpr_fixed_vector_t::assign: count exceeds capacity");
        const value_type value_copy{ value };
        for (size_type i = 0; i < count; ++i)
            m_arr[i] = value_copy;
        m_size = count;
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr void assign(InputIt first, InputIt last)
    {
        if constexpr (s_trivial_copy && std::contiguous_iterator<InputIt>
                      && std::same_as<std::iter_value_t<InputIt>, value_type>)
        {
            if (!std::is_constant_evaluated())
            {
                const auto distance = last - first;
                assert(distance >= 0 && "constexpr_fixed_vector_t::assign: invalid range");
                const size_type count = static_cast<size_type>(distance);
                assert(count <= Capacity && "constexpr_fixed_vector_t::assign: range exceeds capacity");
                if (count > 0)
                    std::memmove(data(), std::to_address(first), count * sizeof(value_type));
                m_size = count;
                return;
            }
        }
        constexpr_fixed_vector_t temp{ first, last };
        swap(temp);
    }
    constexpr void assign(std::initializer_list<value_type> values)
    {
        assign(values.begin(), values.end());
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, value_type>)
    constexpr void assign_range(Range&& range)
    {
        assign(std::ranges::begin(range), std::ranges::end(range));
    }
public:
    constexpr reference operator[](const size_type index) noexcept
    {
        return *ptr_at_(index);
    }
    constexpr const_reference operator[](const size_type index) const noexcept
    {
        return *ptr_at_(index);
    }
    constexpr reference at(const size_type index)
    {
        return (*this)[checked_(index)];
    }
    constexpr const_reference at(const size_type index) const
    {
        return (*this)[checked_(index)];
    }
    constexpr reference front() noexcept { return (*this)[0]; }
    constexpr const_reference front() const noexcept { return (*this)[0]; }
    constexpr reference back() noexcept { return (*this)[m_size - 1]; }
    constexpr const_reference back() const noexcept { return (*this)[m_size - 1]; }
    constexpr pointer data() noexcept { return m_arr; }
    constexpr const_pointer data() const noexcept { return m_arr; }
public:
    constexpr iterator begin() noexcept { return data(); }
    constexpr const_iterator begin() const noexcept { return data(); }
    constexpr const_iterator cbegin() const noexcept { return data(); }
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
    constexpr void reserve(const size_type new_capacity)
    {
        assert(new_capacity <= Capacity && "constexpr_fixed_vector_t::reserve: capacity exceeded");
    }
    constexpr void shrink_to_fit() noexcept {}
    constexpr allocator_type get_allocator() const noexcept { return allocator_type{}; }
public:
    constexpr void resize(const size_type count)
    requires (std::default_initializable<value_type>)
    {
        assert(count <= Capacity && "constexpr_fixed_vector_t::resize: count exceeds capacity");
        if (count < m_size)
        {
            m_size = count;
            return;
        }
        for (size_type i = m_size; i < count; ++i)
            m_arr[i] = value_type{};
        m_size = count;
    }
    constexpr void resize(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= Capacity && "constexpr_fixed_vector_t::resize: count exceeds capacity");
        if (count < m_size)
        {
            m_size = count;
            return;
        }
        const value_type value_copy{ value };
        for (size_type i = m_size; i < count; ++i)
            m_arr[i] = value_copy;
        m_size = count;
    }
    constexpr void clear() noexcept
    {
        m_size = 0;
    }
public:
    template <typename... Args>
    constexpr iterator emplace(const_iterator position, Args&&... args)
    {
        const size_type index = position_index_(position);
        assert(index <= m_size && "constexpr_fixed_vector_t::emplace: position out of range");
        assert(m_size < Capacity && "constexpr_fixed_vector_t::emplace: capacity exceeded");
        value_type temp{ std::forward<Args>(args)... };
        for (size_type i = m_size; i > index; --i)
            m_arr[i] = std::move(m_arr[i - 1]);
        m_arr[index] = std::move(temp);
        ++m_size;
        return ptr_at_(index);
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
        const size_type index = position_index_(position);
        assert(index <= m_size && "constexpr_fixed_vector_t::insert: position out of range");
        assert(count <= Capacity - m_size && "constexpr_fixed_vector_t::insert: capacity exceeded");
        if (count == 0)
            return ptr_at_(index);
        const value_type value_copy{ value };
        for (size_type i = m_size; i > index; --i)
            m_arr[i + count - 1] = std::move(m_arr[i - 1]);
        for (size_type i = 0; i < count; ++i)
            m_arr[index + i] = value_copy;
        m_size += count;
        return ptr_at_(index);
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr iterator insert(const_iterator position, InputIt first, InputIt last)
    {
        const size_type index = position_index_(position);
        assert(index <= m_size && "constexpr_fixed_vector_t::insert: position out of range");
        constexpr_fixed_vector_t inserted{ first, last };
        assert(inserted.m_size <= Capacity - m_size && "constexpr_fixed_vector_t::insert: capacity exceeded");
        if (inserted.m_size == 0)
            return ptr_at_(index);
        if constexpr (s_trivial_copy)
        {
            if (!std::is_constant_evaluated())
            {
                if (index < m_size)
                    std::memmove(ptr_at_(index + inserted.m_size), ptr_at_(index),
                        (m_size - index) * sizeof(value_type));
                std::memcpy(ptr_at_(index), inserted.data(), inserted.m_size * sizeof(value_type));
                m_size += inserted.m_size;
                return ptr_at_(index);
            }
        }
        for (size_type i = m_size; i > index; --i)
            m_arr[i + inserted.m_size - 1] = std::move(m_arr[i - 1]);
        for (size_type i = 0; i < inserted.m_size; ++i)
            m_arr[index + i] = std::move(inserted.m_arr[i]);
        m_size += inserted.m_size;
        return ptr_at_(index);
    }
    constexpr iterator insert(const_iterator position, std::initializer_list<value_type> values)
    {
        return insert(position, values.begin(), values.end());
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, value_type>)
    constexpr iterator insert_range(const_iterator position, Range&& range)
    {
        return insert(position, std::ranges::begin(range), std::ranges::end(range));
    }
    constexpr iterator erase(const_iterator position)
    {
        const size_type index = position_index_(position);
        assert(index < m_size && "constexpr_fixed_vector_t::erase: invalid position");
        return erase(position, position + 1);
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        const size_type index = position_index_(first);
        const size_type last_index = position_index_(last);
        assert(
            index <= m_size && last_index <= m_size && index <= last_index &&
            "constexpr_fixed_vector_t::erase: invalid range"
        );
        const size_type count = last_index - index;
        if (count == 0)
            return ptr_at_(index);
        if constexpr (s_trivial_copy)
        {
            if (!std::is_constant_evaluated())
            {
                if (last_index < m_size)
                    std::memmove(ptr_at_(index), ptr_at_(last_index), (m_size - last_index) * sizeof(value_type));
                m_size -= count;
                return ptr_at_(index);
            }
        }
        for (size_type i = index; i + count < m_size; ++i)
            m_arr[i] = std::move(m_arr[i + count]);
        m_size -= count;
        return ptr_at_(index);
    }
public:
    constexpr void push_back(const_reference value)
    {
        assert(m_size < Capacity && "constexpr_fixed_vector_t::push_back: capacity exceeded");
        m_arr[m_size] = value;
        ++m_size;
    }
    constexpr void push_back(value_type&& value)
    {
        assert(m_size < Capacity && "constexpr_fixed_vector_t::push_back: capacity exceeded");
        m_arr[m_size] = std::move(value);
        ++m_size;
    }
    template <typename... Args>
    constexpr reference emplace_back(Args&&... args)
    {
        assert(m_size < Capacity && "constexpr_fixed_vector_t::emplace_back: capacity exceeded");
        m_arr[m_size] = value_type(std::forward<Args>(args)...);
        ++m_size;
        return m_arr[m_size - 1];
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, value_type>)
    constexpr void append_range(Range&& range)
    {
        insert(cend(), std::ranges::begin(range), std::ranges::end(range));
    }
    constexpr void pop_back()
    {
        assert(m_size > 0 && "constexpr_fixed_vector_t::pop_back: empty container");
        --m_size;
    }
public:
    constexpr void swap(constexpr_fixed_vector_t& other)
    noexcept(std::is_nothrow_swappable_v<value_type> && std::is_nothrow_move_assignable_v<value_type>)
    {
        if (this == &other)
            return;
        const size_type common = m_size < other.m_size ? m_size : other.m_size;
        for (size_type i = 0; i < common; ++i)
            std::swap(m_arr[i], other.m_arr[i]);
        if (m_size > other.m_size)
        {
            for (size_type i = common; i < m_size; ++i)
                other.m_arr[i] = std::move(m_arr[i]);
        }
        else
        {
            for (size_type i = common; i < other.m_size; ++i)
                m_arr[i] = std::move(other.m_arr[i]);
        }
        const size_type old_this = m_size;
        m_size = other.m_size;
        other.m_size = old_this;
    }
private:
    constexpr pointer ptr_at_(const size_type index) noexcept { return data() + index; }
    constexpr const_pointer ptr_at_(const size_type index) const noexcept { return data() + index; }
    constexpr size_type position_index_(const_iterator position) const noexcept
    {
        return static_cast<size_type>(position - data());
    }
    constexpr size_type checked_(const size_type index) const
    {
        if (index >= m_size)
            throw std::out_of_range("constexpr_fixed_vector_t::at: index out of range");
        return index;
    }
    constexpr void copy_from_(const constexpr_fixed_vector_t& other)
    {
        if constexpr (s_trivial_copy)
        {
            if (!std::is_constant_evaluated())
            {
                if (other.m_size > 0)
                    std::memcpy(data(), other.data(), other.m_size * sizeof(value_type));
                m_size = other.m_size;
                return;
            }
        }
        for (; m_size < other.m_size; ++m_size)
            m_arr[m_size] = other.m_arr[m_size];
    }
    constexpr void move_from_(constexpr_fixed_vector_t& other)
    {
        if constexpr (s_trivial_copy)
        {
            if (!std::is_constant_evaluated())
            {
                if (other.m_size > 0)
                    std::memcpy(data(), other.data(), other.m_size * sizeof(value_type));
                m_size = other.m_size;
                other.m_size = 0;
                return;
            }
        }
        for (; m_size < other.m_size; ++m_size)
            m_arr[m_size] = std::move(other.m_arr[m_size]);
        other.m_size = 0;
    }
};

template <typename T, size_t Capacity>
constexpr bool operator==(const constexpr_fixed_vector_t<T, Capacity>& lhs, const constexpr_fixed_vector_t<T, Capacity>& rhs)
{
    if (lhs.size() != rhs.size())
        return false;
    for (size_t i = 0; i < lhs.size(); ++i)
    {
        if (!(lhs[i] == rhs[i]))
            return false;
    }
    return true;
}

template <typename T, size_t Capacity>
requires (requires (const T& a, const T& b) { a <=> b; })
constexpr auto operator<=>(const constexpr_fixed_vector_t<T, Capacity>& lhs, const constexpr_fixed_vector_t<T, Capacity>& rhs)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, size_t Capacity>
constexpr void swap(constexpr_fixed_vector_t<T, Capacity>& lhs, constexpr_fixed_vector_t<T, Capacity>& rhs)
    noexcept(noexcept(lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

}

namespace kawaii::utl
{
template <typename T, size_t Capacity>
using constexpr_fixed_vector = ::kawaii_internal::utl::constexpr_fixed_vector_t<T, Capacity>;
}
