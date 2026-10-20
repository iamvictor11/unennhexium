// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <algorithm>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
namespace fixed_vector_detail
{
template <typename T, size_t N, bool Trivial>
struct fixed_vector_storage;

template <typename T, size_t N>
struct fixed_vector_storage<T, N, true>
{
    T m_arr[N]{};
    constexpr T* data() noexcept { return m_arr; }
    constexpr const T* data() const noexcept { return m_arr; }
};
template <typename T, size_t N>
struct fixed_vector_storage<T, N, false>
{
    alignas(T) std::byte m_bytes[sizeof(T) * N];
    constexpr T* data() noexcept { return static_cast<T*>(static_cast<void*>(m_bytes)); }
    constexpr const T* data() const noexcept { return static_cast<const T*>(static_cast<const void*>(m_bytes)); }
};
}

template <typename T, size_t Capacity>
class fixed_vector_t final
{
    static_assert(Capacity > 0, "fixed_vector_t capacity must be greater than 0");
    static_assert(std::destructible<T>, "fixed_vector_t requires a destructible element type");
    static_assert(!std::is_const_v<T>, "fixed_vector_t requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "fixed_vector_t requires an object type");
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
    static constexpr bool s_is_trivial = std::is_trivial_v<value_type>;
    static constexpr bool s_is_trivial_copy = std::is_trivially_copyable_v<value_type>;
    static constexpr bool s_is_trivial_dtor = std::is_trivially_destructible_v<value_type>;
    using storage_type = fixed_vector_detail::fixed_vector_storage<value_type, Capacity, s_is_trivial>;
private:
    storage_type m_storage;
    size_type m_size{ 0 };
public:
    constexpr fixed_vector_t() noexcept = default;
    explicit constexpr fixed_vector_t(const size_type count)
    {
        if (count > Capacity)
            throw std::length_error("fixed_vector_t: count exceeds capacity");
        try
        {
            for (; m_size < count; ++m_size)
                std::construct_at(ptr_at_(m_size));
        }
        catch (...)
        {
            clear();
            throw;
        }
    }
    constexpr fixed_vector_t(const size_type count, const_reference value)
    {
        if (count > Capacity)
            throw std::length_error("fixed_vector_t: count exceeds capacity");
        try
        {
            for (; m_size < count; ++m_size)
                std::construct_at(ptr_at_(m_size), value);
        }
        catch (...)
        {
            clear();
            throw;
        }
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr fixed_vector_t(InputIt first, InputIt last)
    {
        if constexpr (s_is_trivial_copy && std::contiguous_iterator<InputIt>
                      && std::same_as<std::iter_value_t<InputIt>, value_type>)
        {
            if (!std::is_constant_evaluated())
            {
                const auto distance = last - first;
                if (distance < 0)
                    throw std::invalid_argument("fixed_vector_t: invalid range");
                const size_type count = static_cast<size_type>(distance);
                if (count > Capacity)
                    throw std::length_error("fixed_vector_t: range exceeds capacity");
                if (count > 0)
                    std::memcpy(data(), std::to_address(first), count * sizeof(value_type));
                m_size = count;
                return;
            }
        }
        try
        {
            for (; first != last; ++first)
            {
                if (m_size == Capacity)
                    throw std::length_error("fixed_vector_t: range exceeds capacity");
                std::construct_at(ptr_at_(m_size), *first);
                ++m_size;
            }
        }
        catch (...)
        {
            clear();
            throw;
        }
    }
    constexpr fixed_vector_t(std::initializer_list<value_type> values)
        : fixed_vector_t(values.begin(), values.end()) {}

    constexpr fixed_vector_t(const fixed_vector_t& other)
    {
        try
        {
            for (; m_size < other.m_size; ++m_size)
                std::construct_at(ptr_at_(m_size), other[m_size]);
        }
        catch (...)
        {
            clear();
            throw;
        }
    }
    constexpr fixed_vector_t(fixed_vector_t&& other) noexcept(std::is_nothrow_move_constructible_v<value_type>)
    {
        try
        {
            for (; m_size < other.m_size; ++m_size)
                std::construct_at(ptr_at_(m_size), std::move(other[m_size]));
        }
        catch (...)
        {
            clear();
            throw;
        }
        other.clear();
    }
    constexpr ~fixed_vector_t()
    {
        clear();
    }
public:
    constexpr fixed_vector_t& operator=(const fixed_vector_t& other)
    {
        if (this != &other)
        {
            fixed_vector_t temp{ other };
            swap(temp);
        }
        return *this;
    }
    constexpr fixed_vector_t& operator=(fixed_vector_t&& other) noexcept(std::is_nothrow_move_constructible_v<value_type>)
    {
        if (this == &other)
            return *this;
        clear();
        try
        {
            for (; m_size < other.m_size; ++m_size)
                std::construct_at(ptr_at_(m_size), std::move(other[m_size]));
        }
        catch (...)
        {
            clear();
            throw;
        }
        other.clear();
        return *this;
    }
    constexpr fixed_vector_t& operator=(std::initializer_list<value_type> values)
    {
        assign(values);
        return *this;
    }
public:
    constexpr void assign(const size_type count, const_reference value)
    {
        if (count > Capacity)
            throw std::length_error("fixed_vector_t::assign: count exceeds capacity");
        if constexpr (s_is_trivial_copy)
        {
            if (!std::is_constant_evaluated())
            {
                const value_type value_copy{ value };
                clear();
                for (size_type i = 0; i < count; ++i)
                    std::memcpy(ptr_at_(i), std::addressof(value_copy), sizeof(value_type));
                m_size = count;
                return;
            }
        }
        fixed_vector_t temp{ count, value };
        swap(temp);
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr void assign(InputIt first, InputIt last)
    {
        fixed_vector_t temp{ first, last };
        swap(temp);
    }
    constexpr void assign(std::initializer_list<value_type> values)
    {
        assign(values.begin(), values.end());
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
    constexpr pointer data() noexcept { return m_storage.data(); }
    constexpr const_pointer data() const noexcept { return m_storage.data(); }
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
public:
    constexpr void reserve(size_type new_cap)
    {
        if (new_cap > Capacity)
            throw std::length_error("fixed_vector_t::reserve: capacity exceeded");
    }
    constexpr void shrink_to_fit() noexcept {}
    constexpr allocator_type get_allocator() const noexcept { return allocator_type{}; }
public:
    constexpr void clear() noexcept
    {
        if constexpr (!s_is_trivial_dtor)
        {
            while (m_size > 0)
            {
                --m_size;
                std::destroy_at(ptr_at_(m_size));
            }
        }
        else
        {
            m_size = 0;
        }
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
        if (index > m_size)
            throw std::out_of_range("fixed_vector_t::insert: position out of range");
        if (count > Capacity - m_size)
            throw std::length_error("fixed_vector_t::insert: capacity exceeded");
        if (count == 0)
            return ptr_at_(index);

        if constexpr (s_is_trivial_copy)
        {
            if (!std::is_constant_evaluated())
            {
                const value_type value_copy{ value };
                const size_type tail = m_size - index;
                if (tail > 0)
                    std::memmove(data() + index + count, data() + index, tail * sizeof(value_type));
                for (size_type i = 0; i < count; ++i)
                    std::memcpy(data() + index + i, std::addressof(value_copy), sizeof(value_type));
                m_size += count;
                return ptr_at_(index);
            }
        }

        fixed_vector_t temp{};
        for (size_type i = 0; i < index; ++i)
            temp.push_back((*this)[i]);
        for (size_type i = 0; i < count; ++i)
            temp.push_back(value);
        for (size_type i = index; i < m_size; ++i)
            temp.push_back((*this)[i]);
        swap(temp);
        return ptr_at_(index);
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr iterator insert(const_iterator position, InputIt first, InputIt last)
    {
        const size_type index = position_index_(position);
        if (index > m_size)
            throw std::out_of_range("fixed_vector_t::insert: position out of range");

        fixed_vector_t inserted{ first, last };
        if (inserted.m_size > Capacity - m_size)
            throw std::length_error("fixed_vector_t::insert: capacity exceeded");
        if (inserted.empty())
            return ptr_at_(index);

        if constexpr (s_is_trivial_copy)
        {
            if (!std::is_constant_evaluated())
            {
                const size_type count = inserted.m_size;
                const size_type tail = m_size - index;
                if (tail > 0)
                    std::memmove(data() + index + count, data() + index, tail * sizeof(value_type));
                std::memcpy(data() + index, inserted.data(), count * sizeof(value_type));
                m_size += count;
                return ptr_at_(index);
            }
        }

        fixed_vector_t temp{};
        for (size_type i = 0; i < index; ++i)
            temp.push_back((*this)[i]);
        for (size_type i = 0; i < inserted.m_size; ++i)
            temp.push_back(inserted[i]);
        for (size_type i = index; i < m_size; ++i)
            temp.push_back((*this)[i]);
        swap(temp);
        return ptr_at_(index);
    }
    constexpr iterator insert(const_iterator position, std::initializer_list<value_type> values)
    {
        return insert(position, values.begin(), values.end());
    }
    template <typename... Args>
    constexpr iterator emplace(const_iterator position, Args&&... args)
    {
        const size_type index = position_index_(position);
        if (index > m_size)
            throw std::out_of_range("fixed_vector_t::emplace: position out of range");
        if (m_size == Capacity)
            throw std::length_error("fixed_vector_t::emplace: capacity exceeded");

        if (index == m_size)
        {
            std::construct_at(ptr_at_(m_size), std::forward<Args>(args)...);
            ++m_size;
            return ptr_at_(index);
        }

        value_type temp{ std::forward<Args>(args)... };

        if constexpr (s_is_trivial_copy)
        {
            if (!std::is_constant_evaluated())
            {
                const size_type tail = m_size - index;
                if (tail > 0)
                    std::memmove(data() + index + 1, data() + index, tail * sizeof(value_type));
                std::memcpy(data() + index, std::addressof(temp), sizeof(value_type));
                ++m_size;
                return ptr_at_(index);
            }
        }

        const size_type old_size = m_size;
        std::construct_at(ptr_at_(old_size), std::move((*this)[old_size - 1]));
        ++m_size;
        for (size_type i = old_size - 1; i > index; --i)
            (*this)[i] = std::move((*this)[i - 1]);
        (*this)[index] = std::move(temp);
        return ptr_at_(index);
    }
    constexpr iterator erase(const_iterator position)
    {
        const size_type index = position_index_(position);
        if (index >= m_size)
            throw std::out_of_range("fixed_vector_t::erase: invalid position");
        return erase(position, position + 1);
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        const size_type index = position_index_(first);
        const size_type last_index = position_index_(last);
        if (index > m_size || last_index > m_size || index > last_index)
            throw std::out_of_range("fixed_vector_t::erase: invalid range");

        const size_type count = last_index - index;
        if (count == 0)
            return ptr_at_(index);

        if constexpr (s_is_trivial_copy)
        {
            if (!std::is_constant_evaluated())
            {
                const size_type tail = m_size - last_index;
                if (tail > 0)
                    std::memmove(data() + index, data() + last_index, tail * sizeof(value_type));
                m_size -= count;
                return ptr_at_(index);
            }
        }

        for (size_type i = index; i + count < m_size; ++i)
            (*this)[i] = std::move((*this)[i + count]);
        for (size_type i = 0; i < count; ++i)
        {
            --m_size;
            if constexpr (!s_is_trivial_dtor)
                std::destroy_at(ptr_at_(m_size));
        }
        return ptr_at_(index);
    }
    constexpr void push_back(const_reference value)
    {
        if (!try_push_back(value))
            throw std::length_error("fixed_vector_t::push_back: capacity exceeded");
    }
    constexpr void push_back(value_type&& value)
    {
        if (!try_push_back(std::move(value)))
            throw std::length_error("fixed_vector_t::push_back: capacity exceeded");
    }
    template <typename... Args>
    constexpr reference emplace_back(Args&&... args)
    {
        pointer slot = try_emplace_back(std::forward<Args>(args)...);
        if (slot == nullptr)
            throw std::length_error("fixed_vector_t::emplace_back: capacity exceeded");
        return *slot;
    }
    constexpr void pop_back()
    {
        if (m_size == 0)
            throw std::out_of_range("fixed_vector_t::pop_back: empty container");
        --m_size;
        if constexpr (!s_is_trivial_dtor)
            std::destroy_at(ptr_at_(m_size));
    }
    constexpr void resize(const size_type count)
    {
        if (count > Capacity)
            throw std::length_error("fixed_vector_t::resize: count exceeds capacity");

        if (count < m_size)
        {
            if constexpr (!s_is_trivial_dtor)
            {
                while (m_size > count)
                {
                    --m_size;
                    std::destroy_at(ptr_at_(m_size));
                }
            }
            else
            {
                m_size = count;
            }
            return;
        }
        for (; m_size < count; ++m_size)
            std::construct_at(ptr_at_(m_size));
    }
    constexpr void resize(const size_type count, const_reference value)
    {
        if (count > Capacity)
            throw std::length_error("fixed_vector_t::resize: count exceeds capacity");

        if (count < m_size)
        {
            if constexpr (!s_is_trivial_dtor)
            {
                while (m_size > count)
                {
                    --m_size;
                    std::destroy_at(ptr_at_(m_size));
                }
            }
            else
            {
                m_size = count;
            }
            return;
        }

        if constexpr (s_is_trivial_copy)
        {
            if (!std::is_constant_evaluated())
            {
                const value_type value_copy{ value };
                for (; m_size < count; ++m_size)
                    std::memcpy(ptr_at_(m_size), std::addressof(value_copy), sizeof(value_type));
                return;
            }
        }

        for (; m_size < count; ++m_size)
            std::construct_at(ptr_at_(m_size), value);
    }

    constexpr void swap(fixed_vector_t& other)
        noexcept(std::is_nothrow_swappable_v<value_type> && std::is_nothrow_move_constructible_v<value_type>)
    {
        if (this == &other)
            return;

        const size_type common = m_size < other.m_size ? m_size : other.m_size;

        if constexpr (s_is_trivial_copy)
        {
            if (!std::is_constant_evaluated())
            {
                alignas(value_type) std::byte temp[sizeof(value_type)];
                for (size_type i = 0; i < common; ++i)
                {
                    std::memcpy(temp, data() + i, sizeof(value_type));
                    std::memcpy(data() + i, other.data() + i, sizeof(value_type));
                    std::memcpy(other.data() + i, temp, sizeof(value_type));
                }
                if (m_size > other.m_size)
                    std::memcpy(other.data() + common, data() + common, (m_size - common) * sizeof(value_type));
                else if (other.m_size > m_size)
                    std::memcpy(data() + common, other.data() + common, (other.m_size - common) * sizeof(value_type));
                std::swap(m_size, other.m_size);
                return;
            }
        }

        for (size_type i = 0; i < common; ++i)
            std::swap((*this)[i], other[i]);
        if (m_size > other.m_size)
        {
            const size_type old_size = m_size;
            for (size_type i = common; i < old_size; ++i)
            {
                std::construct_at(other.ptr_at_(i), std::move((*this)[i]));
                ++other.m_size;
            }
            for (size_type i = common; i < old_size; ++i)
                std::destroy_at(ptr_at_(i));
            m_size = common;
        }
        else if (other.m_size > m_size)
        {
            const size_type old_size = other.m_size;
            for (size_type i = common; i < old_size; ++i)
            {
                std::construct_at(ptr_at_(i), std::move(other[i]));
                ++m_size;
            }
            for (size_type i = common; i < old_size; ++i)
                std::destroy_at(other.ptr_at_(i));
            other.m_size = common;
        }
    }
public:
    constexpr bool full() const noexcept { return m_size == Capacity; }
    constexpr size_type remaining() const noexcept { return Capacity - m_size; }

    constexpr bool try_push_back(const_reference value)
    {
        if (full())
            return false;
        std::construct_at(ptr_at_(m_size), value);
        ++m_size;
        return true;
    }
    constexpr bool try_push_back(value_type&& value)
    {
        if (full())
            return false;
        std::construct_at(ptr_at_(m_size), std::move(value));
        ++m_size;
        return true;
    }

    template <typename... Args>
    constexpr pointer try_emplace_back(Args&&... args)
    {
        if (full())
            return nullptr;
        pointer p = std::construct_at(ptr_at_(m_size), std::forward<Args>(args)...);
        ++m_size;
        return p;
    }

    constexpr void push_back_evict_front(const_reference value)
    {
        value_type temp{ value };
        if (full())
            pop_front();
        push_back(std::move(temp));
    }
    constexpr void push_back_evict_front(value_type&& value)
    {
        value_type temp{ std::move(value) };
        if (full())
            pop_front();
        push_back(std::move(temp));
    }

    constexpr void pop_front()
    {
        if (m_size == 0)
            throw std::out_of_range("fixed_vector_t::pop_front: empty container");
        erase(cbegin(), cbegin() + 1);
    }
private:
    constexpr pointer ptr_at_(const size_type index) noexcept
    {
        return data() + index;
    }
    constexpr const_pointer ptr_at_(const size_type index) const noexcept
    {
        return data() + index;
    }
    constexpr size_type position_index_(const_iterator position) const noexcept
    {
        return static_cast<size_type>(position - cbegin());
    }
    constexpr size_type checked_(const size_type index) const
    {
        if (index >= m_size)
            throw std::out_of_range("fixed_vector_t::at: index out of range");
        return index;
    }
};

template <typename T, size_t Capacity>
constexpr bool operator==(const fixed_vector_t<T, Capacity>& lhs, const fixed_vector_t<T, Capacity>& rhs)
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
requires (requires(const T& a, const T& b) { a <=> b; })
constexpr auto operator<=>(const fixed_vector_t<T, Capacity>& lhs, const fixed_vector_t<T, Capacity>& rhs)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, size_t Capacity>
constexpr void swap(fixed_vector_t<T, Capacity>& lhs, fixed_vector_t<T, Capacity>& rhs)
    noexcept(noexcept(lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

}

namespace kawaii::utl
{
template <typename T, size_t Capacity>
using fixed_vector = ::kawaii_internal::utl::fixed_vector_t<T, Capacity>;
}
