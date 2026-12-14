// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_FIXED_VECTOR_HXX
#define UNENNHEXIUM_UNENNHEXIUM_FIXED_VECTOR_HXX
#include "./unennhexium_config.hxx"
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

namespace unennhexium_internal
{
namespace fixed_vector_detail
{
template <typename Position, typename T>
concept element_position = std::same_as<Position, T*> || std::same_as<Position, const T*>;

template <typename T, size_t N, bool Plain>
struct fixed_vector_storage_T;

template <typename T, size_t N>
struct fixed_vector_storage_T<T, N, true> final
{
    T arr[N];
    constexpr auto data() noexcept -> T* { return arr; }
    constexpr auto data() const noexcept -> const T* { return arr; }
};

template <typename T, size_t N>
struct fixed_vector_storage_T<T, N, false> final
{
    alignas(T) std::byte bytes[sizeof(T) * N];
    constexpr auto data() noexcept -> T* { return reinterpret_cast<T*>(bytes); }
    constexpr auto data() const noexcept -> const T* { return reinterpret_cast<const T*>(bytes); }
};
}

// MARK: fixed_vector_T
template <typename T, size_t Capacity>
class fixed_vector_T final
{
    static_assert(
        Capacity > 0,
        "unennhexium::fixed_vector capacity must be greater than 0"
    );
    static_assert(
        std::destructible<T>,
        "unennhexium::fixed_vector requires a destructible element type"
    );
    static_assert(
        !std::is_const_v<T>,
        "unennhexium::fixed_vector requires a non-const element type"
    );
    static_assert(
        !std::is_reference_v<T>,
        "unennhexium::fixed_vector requires an object type"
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
    static constexpr bool s_trivialCopy = std::is_trivially_copyable_v<value_type>;
    static constexpr bool s_plainStorage = std::is_trivially_destructible_v<value_type> &&
        std::is_trivially_default_constructible_v<value_type>;
    static constexpr bool s_trivialDtor = std::is_trivially_destructible_v<value_type>;
    static constexpr bool s_zeroFill = s_plainStorage && s_trivialCopy;
    static constexpr size_type s_swapBufferBytes = sizeof(value_type) > 256 ? sizeof(value_type) : 256;
    static constexpr size_type s_swapStep = s_swapBufferBytes / sizeof(value_type);
    using storage_type = fixed_vector_detail::fixed_vector_storage_T<value_type, Capacity, s_plainStorage>;
private:
    storage_type m_storage;
    size_type m_size { 0 };
public:
    constexpr fixed_vector_T() noexcept = default;
    explicit constexpr fixed_vector_T(const size_type count)
    requires (std::default_initializable<value_type>)
    {
        assert(count <= Capacity && "unennhexium::fixed_vector: count exceeds capacity");
        grow_default_(count);
    }
    constexpr fixed_vector_T(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= Capacity && "unennhexium::fixed_vector: count exceeds capacity");
        grow_fill_(count, value);
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr fixed_vector_T(InputIt first, InputIt last)
    {
        push_range_(first, last);
    }
    constexpr fixed_vector_T(std::initializer_list<value_type> values) : fixed_vector_T{ values.begin(), values.end() } {}
    constexpr fixed_vector_T(const fixed_vector_T& other)
    requires (std::copy_constructible<value_type>)
    {
        copy_from_(other);
    }
    constexpr fixed_vector_T(fixed_vector_T&& other) noexcept (std::is_nothrow_move_constructible_v<value_type>)
    {
        move_from_(other);
    }
    constexpr ~fixed_vector_T()
    {
        if constexpr (!s_trivialDtor)
            destroy_all_();
    }
public:
    constexpr fixed_vector_T& operator=(const fixed_vector_T& other)
    requires (std::copy_constructible<value_type> && std::assignable_from<value_type&, const value_type&>)
    {
        if (this != &other)
            assign_from_(other);
        return *this;
    }
    constexpr fixed_vector_T& operator=(fixed_vector_T&& other)
    noexcept (std::is_nothrow_move_constructible_v<value_type> && std::is_nothrow_move_assignable_v<value_type>)
    {
        if (this != &other)
            move_assign_from_(other);
        return *this;
    }
    constexpr fixed_vector_T& operator=(std::initializer_list<value_type> values)
    requires (std::copy_constructible<value_type>)
    {
        assign(values);
        return *this;
    }
public:
    constexpr void assign(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= Capacity && "unennhexium::fixed_vector::assign: count exceeds capacity");
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                fill_trivial_(0, count, value);
                m_size = count;
                return;
            }
        }
        destroy_all_();
        grow_fill_(count, value);
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr void assign(InputIt first, InputIt last)
    {
        if constexpr (s_trivialCopy && std::contiguous_iterator<InputIt>
                      && std::same_as<std::iter_value_t<InputIt>, value_type>)
        {
            if (!std::is_constant_evaluated())
            {
                const auto distance = last - first;
                assert(distance >= 0 && "unennhexium::fixed_vector::assign: invalid range");
                const size_type count = static_cast<size_type>(distance);
                assert(count <= Capacity && "unennhexium::fixed_vector::assign: range exceeds capacity");
                if (count > 0)
                    std::memmove(data(), std::to_address(first), count * sizeof(value_type));
                m_size = count;
                return;
            }
        }
        fixed_vector_T temp { first, last };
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
    constexpr void reserve(const size_type new_capacity)
    {
        assert(new_capacity <= Capacity && "unennhexium::fixed_vector::reserve: capacity exceeded");
    }
    constexpr void shrink_to_fit() noexcept {}
    constexpr allocator_type get_allocator() const noexcept { return allocator_type{}; }
    constexpr void resize(const size_type count)
    requires (std::default_initializable<value_type>)
    {
        assert(count <= Capacity && "unennhexium::fixed_vector::resize: count exceeds capacity");
        if (count < m_size)
        {
            destroy_to_(count);
            return;
        }
        grow_default_(count);
    }
    constexpr void resize(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= Capacity && "unennhexium::fixed_vector::resize: count exceeds capacity");
        if (count < m_size)
        {
            destroy_to_(count);
            return;
        }
        grow_fill_(count, value);
    }
public:
    constexpr void clear() noexcept
    {
        destroy_to_(0);
    }
    template <typename Position, typename... Args>
    requires (fixed_vector_detail::element_position<Position, value_type>)
    constexpr iterator emplace(Position position, Args&&... args)
    {
        const size_type index = position_index_(position);
        assert(index <= m_size && "unennhexium::fixed_vector::emplace: position out of range");
        assert(m_size < Capacity && "unennhexium::fixed_vector::emplace: capacity exceeded");
        if (index == m_size)
        {
            place_at_(m_size, std::forward<Args>(args)...);
            ++m_size;
            return ptr_at_(index);
        }
        value_type temp { std::forward<Args>(args)... };
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                std::memmove(ptr_at_(index + 1), ptr_at_(index), (m_size - index) * sizeof(value_type));
                std::memcpy(ptr_at_(index), std::addressof(temp), sizeof(value_type));
                ++m_size;
                return ptr_at_(index);
            }
        }
        place_at_(m_size, std::move((*this)[m_size - 1]));
        ++m_size;
        for (size_type i = m_size - 2; i > index; --i)
            (*this)[i] = std::move((*this)[i - 1]);
        (*this)[index] = std::move(temp);
        return ptr_at_(index);
    }
    template <typename Position>
    requires (fixed_vector_detail::element_position<Position, value_type>)
    constexpr iterator insert(Position position, const_reference value)
    {
        return emplace(position, value);
    }
    template <typename Position>
    requires (fixed_vector_detail::element_position<Position, value_type>)
    constexpr iterator insert(Position position, value_type&& value)
    {
        return emplace(position, std::move(value));
    }
    template <typename Position>
    requires (fixed_vector_detail::element_position<Position, value_type>)
    constexpr iterator insert(Position position, const size_type count, const_reference value)
    {
        const size_type index = position_index_(position);
        assert(index <= m_size && "unennhexium::fixed_vector::insert: position out of range");
        assert(count <= Capacity - m_size && "unennhexium::fixed_vector::insert: capacity exceeded");
        if (count == 0)
            return ptr_at_(index);
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                const value_type value_copy { value };
                if (index < m_size)
                    std::memmove(ptr_at_(index + count), ptr_at_(index), (m_size - index) * sizeof(value_type));
                fill_trivial_(index, count, value_copy);
                m_size += count;
                return ptr_at_(index);
            }
        }
        fixed_vector_T temp {};
        temp.append_copy_(*this, 0, index);
        for (size_type i = 0; i < count; ++i)
            temp.emplace_back(value);
        temp.append_copy_(*this, index, m_size);
        swap(temp);
        return ptr_at_(index);
    }
    template <typename Position, typename InputIt>
    requires (fixed_vector_detail::element_position<Position, value_type> && std::input_iterator<InputIt>)
    constexpr iterator insert(Position position, InputIt first, InputIt last)
    {
        const size_type index = position_index_(position);
        assert(index <= m_size && "unennhexium::fixed_vector::insert: position out of range");
        fixed_vector_T inserted { first, last };
        assert(inserted.m_size <= Capacity - m_size && "unennhexium::fixed_vector::insert: capacity exceeded");
        if (inserted.empty())
            return ptr_at_(index);
        if constexpr (s_trivialCopy)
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
        fixed_vector_T temp {};
        temp.append_copy_(*this, 0, index);
        temp.append_copy_(inserted, 0, inserted.m_size);
        temp.append_copy_(*this, index, m_size);
        swap(temp);
        return ptr_at_(index);
    }
    template <typename Position>
    requires (fixed_vector_detail::element_position<Position, value_type>)
    constexpr iterator insert(Position position, std::initializer_list<value_type> values)
    {
        return insert(position, values.begin(), values.end());
    }
    template <typename Position, std::ranges::input_range Range>
    requires (fixed_vector_detail::element_position<Position, value_type> && std::convertible_to<std::ranges::range_reference_t<Range>, value_type>)
    constexpr iterator insert_range(Position position, Range&& range)
    {
        return insert(position, std::ranges::begin(range), std::ranges::end(range));
    }
    template <typename Position>
    requires (fixed_vector_detail::element_position<Position, value_type>)
    constexpr iterator erase(Position position)
    {
        const size_type index = position_index_(position);
        assert(index < m_size && "unennhexium::fixed_vector::erase: invalid position");
        return erase(cbegin() + index, cbegin() + index + 1);
    }
    template <typename First, typename Last>
    requires (fixed_vector_detail::element_position<First, value_type> && fixed_vector_detail::element_position<Last, value_type>)
    constexpr iterator erase(First first, Last last)
    {
        size_type index = position_index_(first);
        size_type last_index = position_index_(last);
        assert(
            index <= m_size && last_index <= m_size && index <= last_index &&
            "unennhexium::fixed_vector::erase: invalid range"
        );
        const size_type count = last_index - index;
        if (count == 0)
            return ptr_at_(index);
        if constexpr (s_trivialCopy)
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
            (*this)[i] = std::move((*this)[i + count]);
        destroy_to_(m_size - count);
        return ptr_at_(index);
    }
    constexpr void push_back(const_reference value)
    {
        assert(m_size < Capacity && "unennhexium::fixed_vector::push_back: capacity exceeded");
        place_at_(m_size, value);
        ++m_size;
    }
    constexpr void push_back(value_type&& value)
    {
        assert(m_size < Capacity && "unennhexium::fixed_vector::push_back: capacity exceeded");
        place_at_(m_size, std::move(value));
        ++m_size;
    }
    template <typename... Args>
    constexpr reference emplace_back(Args&&... args)
    {
        assert(m_size < Capacity && "unennhexium::fixed_vector::emplace_back: capacity exceeded");
        pointer slot = place_at_(m_size, std::forward<Args>(args)...);
        ++m_size;
        return *slot;
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, value_type>)
    constexpr void append_range(Range&& range)
    {
        insert(cend(), std::ranges::begin(range), std::ranges::end(range));
    }
    constexpr void pop_back()
    {
        assert(m_size > 0 && "unennhexium::fixed_vector::pop_back: empty container");
        destroy_to_(m_size - 1);
    }
    constexpr void swap(fixed_vector_T& other)
    noexcept (std::is_nothrow_swappable_v<value_type> && std::is_nothrow_move_constructible_v<value_type>)
    {
        if (this == &other)
            return;
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                const size_type common = m_size < other.m_size ? m_size : other.m_size;
                const size_type old_this = m_size;
                const size_type old_other = other.m_size;
                if constexpr (Capacity * sizeof(value_type) <= 64)
                {
                    alignas(value_type) unsigned char buffer[sizeof(value_type)];
                    for (size_type i = 0; i < common; ++i)
                    {
                        std::memcpy(buffer, ptr_at_(i), sizeof(value_type));
                        std::memcpy(ptr_at_(i), other.ptr_at_(i), sizeof(value_type));
                        std::memcpy(other.ptr_at_(i), buffer, sizeof(value_type));
                    }
                }
                else
                {
                    alignas(value_type) unsigned char buffer[s_swapBufferBytes];
                    for (size_type i = 0; i < common;)
                    {
                        const size_type remaining = common - i;
                        const size_type step = remaining < s_swapStep ? remaining : s_swapStep;
                        std::memcpy(buffer, ptr_at_(i), step * sizeof(value_type));
                        std::memcpy(ptr_at_(i), other.ptr_at_(i), step * sizeof(value_type));
                        std::memcpy(other.ptr_at_(i), buffer, step * sizeof(value_type));
                        i += step;
                    }
                }
                if (old_this > old_other)
                    std::memcpy(other.ptr_at_(common), ptr_at_(common), (old_this - common) * sizeof(value_type));
                else if (old_other > old_this)
                    std::memcpy(ptr_at_(common), other.ptr_at_(common), (old_other - common) * sizeof(value_type));
                m_size = old_other;
                other.m_size = old_this;
                return;
            }
        }
        swap_slow_(other);
    }
private:
    constexpr pointer ptr_at_(const size_type index) noexcept { return data() + index; }
    constexpr const_pointer ptr_at_(const size_type index) const noexcept { return data() + index; }
    constexpr size_type position_index_(const_iterator position) const noexcept
    {
        return static_cast<size_type>(position - cbegin());
    }
    constexpr size_type checked_(const size_type index) const
    {
        if (index >= m_size)
            UNENNHEXIUM_THROW(std::out_of_range{ "unennhexium::fixed_vector::at: index out of range" });
        return index;
    }
    constexpr void destroy_to_(const size_type count) noexcept
    {
        if constexpr (!s_trivialDtor)
        {
            for (size_type i = m_size; i > count; --i)
                drop_at_(i - 1);
        }
        m_size = count;
    }
    template <typename... Args>
    constexpr pointer place_at_(const size_type index, Args&&... args)
    noexcept (std::is_nothrow_constructible_v<value_type, Args...>)
    {
        pointer slot = ptr_at_(index);
        std::construct_at(slot, std::forward<Args>(args)...);
        return slot;
    }
    constexpr void drop_at_(const size_type index) noexcept
    {
        if constexpr (s_trivialDtor)
        {
            (void)index;
        }
        else
        {
            std::destroy_at(ptr_at_(index));
        }
    }
    constexpr void destroy_all_() noexcept
    {
        destroy_to_(0);
    }
    constexpr void fill_trivial_(const size_type index, const size_type count, const_reference value) noexcept
    {
        if (count == 0)
            return;
        std::memmove(ptr_at_(index), std::addressof(value), sizeof(value_type));
        size_type filled = 1;
        while (filled < count)
        {
            const size_type step = (count - filled) < filled ? (count - filled) : filled;
            std::memcpy(ptr_at_(index + filled), ptr_at_(index), step * sizeof(value_type));
            filled += step;
        }
    }
    constexpr void grow_default_(const size_type count)
    {
        if (count <= m_size)
            return;
        if constexpr (s_zeroFill)
        {
            if (!std::is_constant_evaluated())
            {
                std::memset(ptr_at_(m_size), 0, (count - m_size) * sizeof(value_type));
                m_size = count;
                return;
            }
        }
        if constexpr (std::is_nothrow_default_constructible_v<value_type>)
        {
            for (; m_size < count; ++m_size)
                place_at_(m_size);
        }
        else
        {
UNENNHEXIUM_TRY
            {
                for (; m_size < count; ++m_size)
                    place_at_(m_size);
            }
UNENNHEXIUM_CATCH_ALL
            {
                destroy_all_();
UNENNHEXIUM_RETHROW;
            }
        }
    }
    constexpr void grow_fill_(const size_type count, const_reference value)
    {
        if (count <= m_size)
            return;
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                fill_trivial_(m_size, count - m_size, value);
                m_size = count;
                return;
            }
        }
        const value_type value_copy { value };
        if constexpr (std::is_nothrow_copy_constructible_v<value_type>)
        {
            for (; m_size < count; ++m_size)
                place_at_(m_size, value_copy);
        }
        else
        {
UNENNHEXIUM_TRY
            {
                for (; m_size < count; ++m_size)
                    place_at_(m_size, value_copy);
            }
UNENNHEXIUM_CATCH_ALL
            {
                destroy_all_();
UNENNHEXIUM_RETHROW;
            }
        }
    }
    constexpr void copy_from_(const fixed_vector_T& other)
    {
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                if (other.m_size > 0)
                    std::memcpy(data(), other.data(), other.m_size * sizeof(value_type));
                m_size = other.m_size;
                return;
            }
        }
        if constexpr (std::is_nothrow_copy_constructible_v<value_type>)
        {
            for (; m_size < other.m_size; ++m_size)
                place_at_(m_size, other[m_size]);
        }
        else
        {
UNENNHEXIUM_TRY
            {
                for (; m_size < other.m_size; ++m_size)
                    place_at_(m_size, other[m_size]);
            }
UNENNHEXIUM_CATCH_ALL
            {
                destroy_all_();
UNENNHEXIUM_RETHROW;
            }
        }
    }
    constexpr void move_from_(fixed_vector_T& other)
    {
        if constexpr (s_trivialCopy)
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
        if constexpr (std::is_nothrow_move_constructible_v<value_type>)
        {
            for (; m_size < other.m_size; ++m_size)
                place_at_(m_size, std::move(other[m_size]));
        }
        else
        {
UNENNHEXIUM_TRY
            {
                for (; m_size < other.m_size; ++m_size)
                    place_at_(m_size, std::move(other[m_size]));
            }
UNENNHEXIUM_CATCH_ALL
            {
                destroy_all_();
UNENNHEXIUM_RETHROW;
            }
        }
        other.destroy_all_();
    }
    constexpr void assign_from_(const fixed_vector_T& other)
    {
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                if (other.m_size > 0)
                    std::memcpy(data(), other.data(), other.m_size * sizeof(value_type));
                m_size = other.m_size;
                return;
            }
        }
        const size_type common = m_size < other.m_size ? m_size : other.m_size;
        for (size_type i = 0; i < common; ++i)
            (*this)[i] = other[i];
        for (size_type i = common; i < other.m_size; ++i)
        {
            place_at_(i, other[i]);
            m_size = i + 1;
        }
        destroy_to_(other.m_size);
    }
    constexpr void move_assign_from_(fixed_vector_T& other)
    {
        if constexpr (s_trivialCopy)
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
        const size_type common = m_size < other.m_size ? m_size : other.m_size;
        for (size_type i = 0; i < common; ++i)
            (*this)[i] = std::move(other[i]);
        for (size_type i = common; i < other.m_size; ++i)
        {
            place_at_(i, std::move(other[i]));
            m_size = i + 1;
        }
        destroy_to_(other.m_size);
        other.destroy_all_();
    }
    template <typename InputIt>
    constexpr void push_range_(InputIt first, InputIt last)
    {
        if constexpr (s_trivialCopy && std::contiguous_iterator<InputIt> && std::same_as<std::iter_value_t<InputIt>, value_type>)
        {
            if (!std::is_constant_evaluated())
            {
                const auto distance = last - first;
                assert(distance >= 0 && "unennhexium::fixed_vector: invalid range");
                const size_type count = static_cast<size_type>(distance);
                assert(count <= Capacity && "unennhexium::fixed_vector: range exceeds capacity");
                if (count > 0)
                    std::memcpy(data(), std::to_address(first), count * sizeof(value_type));
                m_size = count;
                return;
            }
        }
        if constexpr (std::is_pointer_v<InputIt> && std::is_nothrow_constructible_v<value_type, std::iter_reference_t<InputIt>>)
        {
            for (; first != last; ++first)
            {
                assert(m_size < Capacity && "unennhexium::fixed_vector: range exceeds capacity");
                place_at_(m_size, *first);
                ++m_size;
            }
        }
        else
        {
UNENNHEXIUM_TRY
            {
                for (; first != last; ++first)
                {
                    assert(m_size < Capacity && "unennhexium::fixed_vector: range exceeds capacity");
                    place_at_(m_size, *first);
                    ++m_size;
                }
            }
UNENNHEXIUM_CATCH_ALL
            {
                destroy_all_();
UNENNHEXIUM_RETHROW;
            }
        }
    }
    constexpr void append_copy_(const fixed_vector_T& source, const size_type first, const size_type last)
    {
        if (first >= last)
            return;
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                std::memcpy(ptr_at_(m_size), source.ptr_at_(first), (last - first) * sizeof(value_type));
                m_size += last - first;
                return;
            }
        }
        if constexpr (std::is_nothrow_copy_constructible_v<value_type>)
        {
            for (size_type i = first; i < last; ++i)
            {
                place_at_(m_size, source[i]);
                ++m_size;
            }
        }
        else
        {
UNENNHEXIUM_TRY
            {
                for (size_type i = first; i < last; ++i)
                {
                    place_at_(m_size, source[i]);
                    ++m_size;
                }
            }
UNENNHEXIUM_CATCH_ALL
            {
                destroy_all_();
UNENNHEXIUM_RETHROW;
            }
        }
    }
    constexpr void swap_slow_(fixed_vector_T& other)
    {
        const size_type common = m_size < other.m_size ? m_size : other.m_size;
        for (size_type i = 0; i < common; ++i)
            std::swap((*this)[i], other[i]);
        if (m_size > other.m_size)
        {
            const size_type tail = m_size;
            for (size_type i = common; i < tail; ++i)
            {
                other.place_at_(i, std::move((*this)[i]));
                ++other.m_size;
            }
            destroy_to_(common);
        }
        else
        {
            const size_type tail = other.m_size;
            for (size_type i = common; i < tail; ++i)
            {
                place_at_(i, std::move(other[i]));
                ++m_size;
            }
            other.destroy_to_(common);
        }
    }
};

template <typename T, size_t Capacity>
constexpr bool operator==(const fixed_vector_T<T, Capacity>& lhs, const fixed_vector_T<T, Capacity>& rhs)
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
constexpr auto operator<=>(const fixed_vector_T<T, Capacity>& lhs, const fixed_vector_T<T, Capacity>& rhs)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, size_t Capacity>
constexpr void swap(fixed_vector_T<T, Capacity>& lhs, fixed_vector_T<T, Capacity>& rhs)
noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace unennhexium
{
template <typename T, size_t Capacity>
using fixed_vector = ::unennhexium_internal::fixed_vector_T<T, Capacity>;
}

#endif
