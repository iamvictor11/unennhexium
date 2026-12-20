// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_SMALL_VECTOR_HXX
#define UNENNHEXIUM_UNENNHEXIUM_SMALL_VECTOR_HXX
#include "./unennhexium_config.hxx"
#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace unennhexium_internal_small_vector
{
namespace detail
{
template <typename T, size_t N, bool Plain>
struct small_vector_storage_T;

template <typename T, size_t N>
struct small_vector_storage_T<T, N, true> final
{
    T arr[N];
    constexpr auto data() noexcept -> T* { return arr; }
    constexpr auto data() const noexcept -> const T* { return arr; }
};

template <typename T, size_t N>
struct small_vector_storage_T<T, N, false> final
{
    alignas(T) std::byte bytes[sizeof(T) * N];
    constexpr auto data() noexcept -> T* { return reinterpret_cast<T*>(bytes); }
    constexpr auto data() const noexcept -> const T* { return reinterpret_cast<const T*>(bytes); }
};
}

// MARK: small_vector_T
template <typename T, size_t InlineCapacity, typename Allocator = std::allocator<T>>
class small_vector_T final
{
    static_assert(
        InlineCapacity > 0,
        "unennhexium::small_vector inline capacity must be greater than 0"
    );
    static_assert(
        std::destructible<T>,
        "unennhexium::small_vector requires a destructible element type"
    );
    static_assert(
        !std::is_const_v<T>,
        "unennhexium::small_vector requires a non-const element type"
    );
    static_assert(
        !std::is_reference_v<T>,
        "unennhexium::small_vector requires an object type"
    );
public:
    using allocator_type = Allocator;
    using value_type = T;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using pointer = typename std::allocator_traits<allocator_type>::pointer;
    using const_pointer = typename std::allocator_traits<allocator_type>::const_pointer;
    using reference = value_type&;
    using const_reference = const value_type&;
    using iterator = pointer;
    using const_iterator = const_pointer;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
private:
    using allocator_traits = std::allocator_traits<allocator_type>;
    static_assert(
        std::is_same_v<typename allocator_traits::value_type, value_type>,
        "unennhexium::small_vector requires an allocator whose value_type matches the element type"
    );
    static_assert(
        std::is_same_v<pointer, value_type*>,
        "unennhexium::small_vector requires an allocator whose pointer type is value_type*"
    );
    static_assert(
        std::is_same_v<const_pointer, const value_type*>,
        "unennhexium::small_vector requires an allocator whose const_pointer type is const value_type*"
    );
    static constexpr bool s_propagateOnCopyAssignment = allocator_traits::propagate_on_container_copy_assignment::value;
    static constexpr bool s_propagateOnMoveAssignment = allocator_traits::propagate_on_container_move_assignment::value;
    static constexpr bool s_propagateOnSwap = allocator_traits::propagate_on_container_swap::value;
    static constexpr bool s_alwaysEqual = allocator_traits::is_always_equal::value;
    static constexpr bool s_trivialCopy = std::is_trivially_copyable_v<value_type>;
    static constexpr bool s_trivialDtor = std::is_trivially_destructible_v<value_type>;
    static constexpr bool s_plainStorage = s_trivialDtor && std::is_trivially_default_constructible_v<value_type>;
    static constexpr bool s_zeroFill = s_plainStorage && s_trivialCopy;
    static constexpr bool s_relocateByMove = std::is_nothrow_move_constructible_v<value_type> ||
        !std::is_copy_constructible_v<value_type>;
    using storage_type = detail::small_vector_storage_T<value_type, InlineCapacity, s_plainStorage>;
private:
    [[no_unique_address]] allocator_type m_alloc {};
    storage_type m_storage;
    pointer m_heap { nullptr };
    size_type m_size { 0 };
    size_type m_capacity { InlineCapacity };
public:
    constexpr small_vector_T() = default;
    explicit constexpr small_vector_T(const allocator_type& alloc) noexcept : m_alloc{ alloc } {}
    explicit constexpr small_vector_T(const size_type count)
    requires (std::default_initializable<value_type>)
    {
        grow_default_(count);
    }
    constexpr small_vector_T(const size_type count, const allocator_type& alloc)
    requires (std::default_initializable<value_type>) : m_alloc{ alloc }
    {
        grow_default_(count);
    }
    constexpr small_vector_T(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        grow_fill_(count, value);
    }
    constexpr small_vector_T(const size_type count, const_reference value, const allocator_type& alloc)
    requires (std::copy_constructible<value_type>) : m_alloc{ alloc }
    {
        grow_fill_(count, value);
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr small_vector_T(InputIt first, InputIt last)
    {
        push_range_(first, last);
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr small_vector_T(InputIt first, InputIt last, const allocator_type& alloc) :
        m_alloc{ alloc }
    {
        push_range_(first, last);
    }
    constexpr small_vector_T(std::initializer_list<value_type> values) : small_vector_T{ values.begin(), values.end() } {}
    constexpr small_vector_T(std::initializer_list<value_type> values, const allocator_type& alloc) :
        small_vector_T{ values.begin(), values.end(), alloc } {}
    constexpr small_vector_T(const small_vector_T& other)
    requires (std::copy_constructible<value_type>) :
        m_alloc{ allocator_traits::select_on_container_copy_construction(other.m_alloc) }
    {
        copy_from_(other);
    }
    constexpr small_vector_T(const small_vector_T& other, const allocator_type& alloc)
    requires (std::copy_constructible<value_type>) : m_alloc{ alloc }
    {
        copy_from_(other);
    }
    constexpr small_vector_T(small_vector_T&& other)
    noexcept (std::is_nothrow_move_constructible_v<allocator_type> && std::is_nothrow_move_constructible_v<value_type>) :
        m_alloc{ std::move(other.m_alloc) }
    {
        steal_from_(other);
    }
    constexpr small_vector_T(small_vector_T&& other, const allocator_type& alloc) :
        m_alloc{ alloc }
    {
        if constexpr (s_alwaysEqual)
        {
            steal_from_(other);
        }
        else
        {
            if (m_alloc == other.m_alloc)
            {
                steal_from_(other);
                return;
            }
UNENNHEXIUM_TRY
            {
                move_elements_from_(other);
            }
UNENNHEXIUM_CATCH_ALL
            {
                destroy_elements_();
                release_storage_();
UNENNHEXIUM_RETHROW;
            }
        }
    }
    constexpr ~small_vector_T()
    {
        destroy_elements_();
        release_storage_();
    }
public:
    constexpr small_vector_T& operator=(const small_vector_T& other)
    requires (std::copy_constructible<value_type> && std::assignable_from<value_type&, const value_type&>)
    {
        if (this == &other)
            return *this;
        if constexpr (s_propagateOnCopyAssignment)
        {
            if constexpr (!s_alwaysEqual)
            {
                if (m_alloc != other.m_alloc)
                {
                    destroy_elements_();
                    release_storage_();
                }
            }
            m_alloc = other.m_alloc;
        }
        assign_from_(other);
        return *this;
    }
    constexpr small_vector_T& operator=(small_vector_T&& other)
    noexcept ((s_propagateOnMoveAssignment || s_alwaysEqual)
        && std::is_nothrow_move_constructible_v<value_type>
        && (!s_propagateOnMoveAssignment || std::is_nothrow_move_assignable_v<allocator_type>))
    {
        if (this == &other)
            return *this;
        if constexpr (s_propagateOnMoveAssignment)
        {
            destroy_elements_();
            release_storage_();
            m_alloc = std::move(other.m_alloc);
            steal_from_(other);
        }
        else if constexpr (s_alwaysEqual)
        {
            steal_from_(other);
        }
        else
        {
            if (m_alloc == other.m_alloc)
                steal_from_(other);
            else
                move_elements_from_(other);
        }
        return *this;
    }
    constexpr small_vector_T& operator=(std::initializer_list<value_type> values)
    requires (std::copy_constructible<value_type>)
    {
        assign(values);
        return *this;
    }
public:
    constexpr void assign(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        if (count > max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::small_vector::assign: count exceeds max_size" });
        if (count == 0)
        {
            destroy_elements_();
            return;
        }
        if (count > m_capacity)
        {
            const size_type new_capacity = grown_capacity_(count);
            pointer buffer = allocate_(new_capacity);
UNENNHEXIUM_TRY
            {
                fill_into_(buffer, count, value);
            }
UNENNHEXIUM_CATCH_ALL
            {
                deallocate_(buffer, new_capacity);
UNENNHEXIUM_RETHROW;
            }
            destroy_elements_();
            release_storage_();
            m_heap = buffer;
            m_capacity = new_capacity;
            m_size = count;
            return;
        }
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                fill_trivial_(0, count, value);
                m_size = count;
                return;
            }
        }
        const value_type value_copy { value };
        destroy_elements_();
        fill_append_(count, value_copy);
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
                assert(distance >= 0 && "unennhexium::small_vector::assign: invalid range");
                const size_type count = static_cast<size_type>(distance);
                if (count > max_size_())
                    UNENNHEXIUM_THROW(std::length_error{ "unennhexium::small_vector::assign: range exceeds max_size" });
                if (count > m_capacity)
                {
                    const size_type new_capacity = grown_capacity_(count);
                    pointer buffer = allocate_(new_capacity);
                    if (count > 0)
                        std::memcpy(buffer, std::to_address(first), count * sizeof(value_type));
                    destroy_elements_();
                    release_storage_();
                    m_heap = buffer;
                    m_capacity = new_capacity;
                    m_size = count;
                    return;
                }
                if (count > 0)
                    std::memmove(data_(), std::to_address(first), count * sizeof(value_type));
                m_size = count;
                return;
            }
        }
        small_vector_T temp { first, last, m_alloc };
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
    constexpr pointer data() noexcept { return data_(); }
    constexpr const_pointer data() const noexcept { return data_(); }
public:
    constexpr iterator begin() noexcept { return data_(); }
    constexpr const_iterator begin() const noexcept { return data_(); }
    constexpr const_iterator cbegin() const noexcept { return data_(); }
    constexpr iterator end() noexcept { return data_() + m_size; }
    constexpr const_iterator end() const noexcept { return data_() + m_size; }
    constexpr const_iterator cend() const noexcept { return data_() + m_size; }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator(cend()); }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator(cbegin()); }
public:
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr size_type size() const noexcept { return m_size; }
    constexpr size_type capacity() const noexcept { return m_capacity; }
    constexpr size_type max_size() const noexcept { return max_size_(); }
public:
    constexpr void reserve(const size_type new_capacity)
    {
        if (new_capacity <= m_capacity)
            return;
        if (new_capacity > max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::small_vector::reserve: capacity exceeds max_size" });
        reallocate_(new_capacity);
    }
    constexpr void shrink_to_fit()
    {
        if (m_heap == nullptr)
            return;
        if (m_size <= InlineCapacity)
        {
            migrate_to_inline_();
            return;
        }
        if (m_capacity > m_size)
            reallocate_(m_size);
    }
    constexpr allocator_type get_allocator() const noexcept { return m_alloc; }
    constexpr void resize(const size_type count)
    requires (std::default_initializable<value_type>)
    {
        if (count < m_size)
        {
            destroy_range_(count, m_size);
            m_size = count;
            return;
        }
        grow_default_(count);
    }
    constexpr void resize(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        if (count < m_size)
        {
            destroy_range_(count, m_size);
            m_size = count;
            return;
        }
        grow_fill_(count, value);
    }
public:
    constexpr void clear() noexcept
    {
        destroy_elements_();
    }
    template <typename... Args>
    constexpr iterator emplace(const_iterator position, Args&&... args)
    {
        const size_type index = position_index_(position);
        assert(index <= m_size && "unennhexium::small_vector::emplace: position out of range");
        if (m_size == m_capacity)
        {
            const size_type needed = m_size + 1;
            if (needed > max_size_())
                UNENNHEXIUM_THROW(std::length_error{ "unennhexium::small_vector::emplace: size exceeds max_size" });
            if (index == m_size)
                return grow_emplace_back_(grown_capacity_(needed), std::forward<Args>(args) ...);
            value_type value = s_make_value(std::forward<Args>(args) ...);
            ensure_capacity_(needed);
            return emplace_with_value_(index, std::move(value));
        }
        return emplace_with_args_(index, std::forward<Args>(args) ...);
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
        assert(index <= m_size && "unennhexium::small_vector::insert: position out of range");
        if (count == 0)
            return ptr_at_(index);
        if (count > max_size_() - m_size)
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::small_vector::insert: size exceeds max_size" });
        const value_type value_copy { value };
        ensure_capacity_(m_size + count);
        insert_fill_(index, count, value_copy);
        return ptr_at_(index);
    }
    template <typename InputIt>
    requires (std::input_iterator<InputIt>)
    constexpr iterator insert(const_iterator position, InputIt first, InputIt last)
    {
        const size_type index = position_index_(position);
        assert(index <= m_size && "unennhexium::small_vector::insert: position out of range");
        small_vector_T inserted { first, last, m_alloc };
        if (inserted.m_size == 0)
            return ptr_at_(index);
        if (inserted.m_size > max_size_() - m_size)
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::small_vector::insert: size exceeds max_size" });
        ensure_capacity_(m_size + inserted.m_size);
        insert_copy_(index, inserted);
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
        assert(index < m_size && "unennhexium::small_vector::erase: invalid position");
        return erase(cbegin() + index, cbegin() + index + 1);
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        const size_type index = position_index_(first);
        const size_type last_index = position_index_(last);
        assert(
            index <= m_size && last_index <= m_size && index <= last_index &&
            "unennhexium::small_vector::erase: invalid range"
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
        destroy_range_(m_size - count, m_size);
        m_size -= count;
        return ptr_at_(index);
    }
    constexpr void push_back(const_reference value)
    {
        emplace_back(value);
    }
    constexpr void push_back(value_type&& value)
    {
        emplace_back(std::move(value));
    }
    template <typename... Args>
    constexpr reference emplace_back(Args&&... args)
    {
        if (m_size < m_capacity)
        {
            pointer slot = place_at_(m_size, std::forward<Args>(args) ...);
            ++m_size;
            return *slot;
        }
        const size_type needed = m_size + 1;
        if (needed > max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::small_vector::emplace_back: size exceeds max_size" });
        return *grow_emplace_back_(grown_capacity_(needed), std::forward<Args>(args) ...);
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, value_type>)
    constexpr void append_range(Range&& range)
    {
        insert(cend(), std::ranges::begin(range), std::ranges::end(range));
    }
    constexpr void pop_back()
    {
        assert(m_size > 0 && "unennhexium::small_vector::pop_back: empty container");
        drop_at_(m_size - 1);
        --m_size;
    }
    constexpr void swap(small_vector_T& other)
    noexcept ((!s_propagateOnSwap || std::is_nothrow_swappable_v<allocator_type>)
        && std::is_nothrow_move_constructible_v<value_type>
        && std::is_nothrow_move_assignable_v<value_type>)
    {
        if (this == &other)
            return;
        if constexpr (s_propagateOnSwap)
        {
            using std::swap;
            swap(m_alloc, other.m_alloc);
        }
        else if constexpr (!s_alwaysEqual)
        {
            assert(m_alloc == other.m_alloc && "unennhexium::small_vector::swap: unequal allocators without propagation");
        }
        if (m_heap != nullptr && other.m_heap != nullptr)
        {
            using std::swap;
            swap(m_heap, other.m_heap);
            swap(m_size, other.m_size);
            swap(m_capacity, other.m_capacity);
            return;
        }
        if (m_heap == nullptr && other.m_heap == nullptr)
        {
            swap_inline_(other);
            return;
        }
        swap_mixed_(other);
    }
private:
    constexpr pointer data_() noexcept { return m_heap != nullptr ? m_heap : m_storage.data(); }
    constexpr const_pointer data_() const noexcept { return m_heap != nullptr ? m_heap : m_storage.data(); }
    constexpr pointer ptr_at_(const size_type index) noexcept { return data_() + index; }
    constexpr const_pointer ptr_at_(const size_type index) const noexcept { return data_() + index; }
    constexpr size_type position_index_(const_iterator position) const noexcept
    {
        return static_cast<size_type>(position - cbegin());
    }
    constexpr size_type checked_(const size_type index) const
    {
        if (index >= m_size)
            UNENNHEXIUM_THROW(std::out_of_range{ "unennhexium::small_vector::at: index out of range" });
        return index;
    }
    static constexpr size_type s_min_of(const size_type lhs, const size_type rhs) noexcept
    {
        return lhs < rhs ? lhs : rhs;
    }
    constexpr size_type max_size_() const noexcept
    {
        return s_min_of(static_cast<size_type>(std::numeric_limits<difference_type>::max()) / sizeof(value_type),
            allocator_traits::max_size(m_alloc));
    }
    constexpr pointer allocate_(const size_type count)
    {
        return allocator_traits::allocate(m_alloc, count);
    }
    constexpr void deallocate_(pointer buffer, const size_type count) noexcept
    {
        allocator_traits::deallocate(m_alloc, buffer, count);
    }
    template <typename... Args>
    constexpr void construct_at_(pointer location, Args&&... args)
    {
        allocator_traits::construct(m_alloc, location, std::forward<Args>(args) ...);
    }
    constexpr void destroy_at_(pointer location) noexcept
    {
        allocator_traits::destroy(m_alloc, location);
    }
    template <typename... Args>
    static constexpr value_type s_make_value(Args&&... args)
    {
        return value_type(std::forward<Args>(args) ...);
    }
    template <typename... Args>
    constexpr pointer place_at_(const size_type index, Args&&... args)
    {
        pointer slot = ptr_at_(index);
        construct_at_(slot, std::forward<Args>(args) ...);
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
            destroy_at_(ptr_at_(index));
        }
    }
    constexpr void destroy_range_(const size_type first, const size_type last) noexcept
    {
        if constexpr (s_trivialDtor)
        {
            (void)first;
            (void)last;
        }
        else
        {
            for (size_type i = last; i > first; --i)
                destroy_at_(ptr_at_(i - 1));
        }
    }
    constexpr void destroy_elements_() noexcept
    {
        destroy_range_(0, m_size);
        m_size = 0;
    }
    constexpr void release_storage_() noexcept
    {
        if (m_heap == nullptr)
            return;
        deallocate_(m_heap, m_capacity);
        m_heap = nullptr;
        m_capacity = InlineCapacity;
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
    constexpr void fill_into_(pointer dest, const size_type count, const_reference value)
    {
        if (count == 0)
            return;
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                std::memcpy(dest, std::addressof(value), sizeof(value_type));
                size_type filled = 1;
                while (filled < count)
                {
                    const size_type step = (count - filled) < filled ? (count - filled) : filled;
                    std::memcpy(dest + filled, dest, step * sizeof(value_type));
                    filled += step;
                }
                return;
            }
        }
        size_type built = 0;
UNENNHEXIUM_TRY
        {
            for (; built < count; ++built)
                construct_at_(dest + built, value);
        }
UNENNHEXIUM_CATCH_ALL
        {
            for (size_type i = built; i > 0; --i)
                destroy_at_(dest + i - 1);
UNENNHEXIUM_RETHROW;
        }
    }
    constexpr void relocate_into_(pointer dest, pointer src, const size_type count)
    {
        if (count == 0)
            return;
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                std::memcpy(dest, src, count * sizeof(value_type));
                return;
            }
        }
        if constexpr (s_relocateByMove && std::is_nothrow_move_constructible_v<value_type>)
        {
            for (size_type i = 0; i < count; ++i)
                construct_at_(dest + i, std::move(src[i]));
        }
        else
        {
            size_type built = 0;
UNENNHEXIUM_TRY
            {
                for (; built < count; ++built)
                {
                    if constexpr (s_relocateByMove)
                        construct_at_(dest + built, std::move(src[built]));
                    else
                        construct_at_(dest + built, src[built]);
                }
            }
UNENNHEXIUM_CATCH_ALL
            {
                for (size_type i = built; i > 0; --i)
                    destroy_at_(dest + i - 1);
UNENNHEXIUM_RETHROW;
            }
        }
    }
    constexpr void copy_into_(pointer dest, const_pointer src, const size_type count)
    {
        if (count == 0)
            return;
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                std::memcpy(dest, src, count * sizeof(value_type));
                return;
            }
        }
        if constexpr (std::is_nothrow_copy_constructible_v<value_type>)
        {
            for (size_type i = 0; i < count; ++i)
                construct_at_(dest + i, src[i]);
        }
        else
        {
            size_type built = 0;
UNENNHEXIUM_TRY
            {
                for (; built < count; ++built)
                    construct_at_(dest + built, src[built]);
            }
UNENNHEXIUM_CATCH_ALL
            {
                for (size_type i = built; i > 0; --i)
                    destroy_at_(dest + i - 1);
UNENNHEXIUM_RETHROW;
            }
        }
    }
    constexpr size_type grown_capacity_(const size_type needed) const noexcept
    {
        const size_type limit = max_size_();
        size_type grown = m_capacity;
        if (grown > limit - grown / 2)
            grown = limit;
        else
            grown += grown / 2;
        if (grown <= m_capacity)
            grown = m_capacity < limit ? m_capacity + 1 : limit;
        return grown < needed ? needed : grown;
    }
    constexpr void reallocate_(const size_type new_capacity)
    {
        assert(new_capacity > InlineCapacity && "unennhexium::small_vector: a reallocation must use the heap");
        assert(new_capacity >= m_size && "unennhexium::small_vector: a reallocation below the current size");
        pointer buffer = allocate_(new_capacity);
UNENNHEXIUM_TRY
        {
            relocate_into_(buffer, data_(), m_size);
        }
UNENNHEXIUM_CATCH_ALL
        {
            deallocate_(buffer, new_capacity);
UNENNHEXIUM_RETHROW;
        }
        const size_type count = m_size;
        destroy_range_(0, count);
        release_storage_();
        m_heap = buffer;
        m_capacity = new_capacity;
    }
    constexpr void migrate_to_inline_()
    {
        assert(m_heap != nullptr && "unennhexium::small_vector: no heap storage to release");
        assert(m_size <= InlineCapacity && "unennhexium::small_vector: the elements do not fit into the inline storage");
        pointer inline_buffer = m_storage.data();
        relocate_into_(inline_buffer, m_heap, m_size);
        const size_type count = m_size;
        destroy_range_(0, count);
        deallocate_(m_heap, m_capacity);
        m_heap = nullptr;
        m_capacity = InlineCapacity;
    }
    constexpr void ensure_capacity_(const size_type needed)
    {
        if (needed <= m_capacity)
            return;
        if (needed > max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::small_vector: requested size exceeds max_size" });
        reallocate_(grown_capacity_(needed));
    }
    constexpr void fill_append_(const size_type count, const_reference value)
    {
        if (count <= m_size)
            return;
        assert(count <= m_capacity && "unennhexium::small_vector::fill_append_: capacity exceeded");
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                fill_trivial_(m_size, count - m_size, value);
                m_size = count;
                return;
            }
        }
        const size_type old_size = m_size;
        if constexpr (std::is_nothrow_copy_constructible_v<value_type>)
        {
            for (; m_size < count; ++m_size)
                place_at_(m_size, value);
        }
        else
        {
UNENNHEXIUM_TRY
            {
                for (; m_size < count; ++m_size)
                    place_at_(m_size, value);
            }
UNENNHEXIUM_CATCH_ALL
            {
                destroy_range_(old_size, m_size);
                m_size = old_size;
UNENNHEXIUM_RETHROW;
            }
        }
    }
    constexpr void grow_default_(const size_type count)
    {
        if (count <= m_size)
            return;
        ensure_capacity_(count);
        if constexpr (s_zeroFill)
        {
            if (!std::is_constant_evaluated())
            {
                std::memset(ptr_at_(m_size), 0, (count - m_size) * sizeof(value_type));
                m_size = count;
                return;
            }
        }
        const size_type old_size = m_size;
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
                destroy_range_(old_size, m_size);
                m_size = old_size;
UNENNHEXIUM_RETHROW;
            }
        }
    }
    constexpr void grow_fill_(const size_type count, const_reference value)
    {
        if (count <= m_size)
            return;
        if (count > m_capacity)
        {
            const value_type value_copy { value };
            ensure_capacity_(count);
            fill_append_(count, value_copy);
            return;
        }
        fill_append_(count, value);
    }
    template <typename... Args>
    constexpr iterator emplace_with_args_(const size_type index, Args&&... args)
    {
        if (index == m_size)
        {
            place_at_(m_size, std::forward<Args>(args) ...);
            ++m_size;
            return ptr_at_(index);
        }
        value_type value = s_make_value(std::forward<Args>(args) ...);
        return emplace_with_value_(index, std::move(value));
    }
    constexpr iterator emplace_with_value_(const size_type index, value_type&& value)
    {
        if (index == m_size)
        {
            place_at_(m_size, std::move(value));
            ++m_size;
            return ptr_at_(index);
        }
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                std::memmove(ptr_at_(index + 1), ptr_at_(index), (m_size - index) * sizeof(value_type));
                std::memcpy(ptr_at_(index), std::addressof(value), sizeof(value_type));
                ++m_size;
                return ptr_at_(index);
            }
        }
        place_at_(m_size, std::move((*this)[m_size - 1]));
        ++m_size;
        for (size_type i = m_size - 2; i > index; --i)
            (*this)[i] = std::move((*this)[i - 1]);
        (*this)[index] = std::move(value);
        return ptr_at_(index);
    }
    template <typename... Args>
    constexpr pointer grow_emplace_back_(const size_type new_capacity, Args&&... args)
    {
        pointer buffer = allocate_(new_capacity);
UNENNHEXIUM_TRY
        {
            construct_at_(buffer + m_size, std::forward<Args>(args) ...);
        }
UNENNHEXIUM_CATCH_ALL
        {
            deallocate_(buffer, new_capacity);
UNENNHEXIUM_RETHROW;
        }
        const size_type count = m_size;
UNENNHEXIUM_TRY
        {
            relocate_into_(buffer, data_(), count);
        }
UNENNHEXIUM_CATCH_ALL
        {
            destroy_at_(buffer + count);
            deallocate_(buffer, new_capacity);
UNENNHEXIUM_RETHROW;
        }
        destroy_range_(0, count);
        release_storage_();
        m_heap = buffer;
        m_capacity = new_capacity;
        m_size = count + 1;
        return buffer + count;
    }
    constexpr void insert_fill_(const size_type index, const size_type count, const_reference value)
    {
        assert(index <= m_size && "unennhexium::small_vector::insert: position out of range");
        assert(count <= m_capacity - m_size && "unennhexium::small_vector::insert: capacity exceeded");
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                if (index < m_size)
                    std::memmove(ptr_at_(index + count), ptr_at_(index), (m_size - index) * sizeof(value_type));
                fill_trivial_(index, count, value);
                m_size += count;
                return;
            }
        }
        const size_type old_size = m_size;
        const size_type total = old_size + count;
        size_type position = total;
UNENNHEXIUM_TRY
        {
            while (position > index)
            {
                --position;
                if (position >= index + count)
                {
                    const size_type source = position - count;
                    if (position >= old_size)
                        construct_at_(ptr_at_(position), std::move(*ptr_at_(source)));
                    else
                        (*this)[position] = std::move((*this)[source]);
                }
                else if (position >= old_size)
                {
                    construct_at_(ptr_at_(position), value);
                }
                else
                {
                    (*this)[position] = value;
                }
            }
        }
UNENNHEXIUM_CATCH_ALL
        {
            const size_type first_constructed = position + 1 > old_size ? position + 1 : old_size;
            destroy_range_(first_constructed, total);
UNENNHEXIUM_RETHROW;
        }
        m_size = total;
    }
    constexpr void insert_copy_(const size_type index, const small_vector_T& inserted)
    {
        assert(inserted.m_size > 0 && "unennhexium::small_vector::insert: nothing to insert");
        assert(index <= m_size && "unennhexium::small_vector::insert: position out of range");
        assert(inserted.m_size <= m_capacity - m_size && "unennhexium::small_vector::insert: capacity exceeded");
        const size_type count = inserted.m_size;
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                if (index < m_size)
                    std::memmove(ptr_at_(index + count), ptr_at_(index), (m_size - index) * sizeof(value_type));
                std::memcpy(ptr_at_(index), inserted.data_(), count * sizeof(value_type));
                m_size += count;
                return;
            }
        }
        const size_type old_size = m_size;
        const size_type total = old_size + count;
        const_pointer source = inserted.data_();
        size_type position = total;
UNENNHEXIUM_TRY
        {
            while (position > index)
            {
                --position;
                if (position >= index + count)
                {
                    const size_type from = position - count;
                    if (position >= old_size)
                        construct_at_(ptr_at_(position), std::move(*ptr_at_(from)));
                    else
                        (*this)[position] = std::move((*this)[from]);
                }
                else if (position >= old_size)
                {
                    construct_at_(ptr_at_(position), source[position - index]);
                }
                else
                {
                    (*this)[position] = source[position - index];
                }
            }
        }
UNENNHEXIUM_CATCH_ALL
        {
            const size_type first_constructed = position + 1 > old_size ? position + 1 : old_size;
            destroy_range_(first_constructed, total);
UNENNHEXIUM_RETHROW;
        }
        m_size = total;
    }
    constexpr void swap_inline_(small_vector_T& other)
    {
        if constexpr (s_trivialCopy)
        {
            if (!std::is_constant_evaluated())
            {
                const size_type this_size = m_size;
                const size_type other_size = other.m_size;
                const size_type common = s_min_of(this_size, other_size);
                alignas(value_type) unsigned char buffer[sizeof(value_type)];
                for (size_type i = 0; i < common; ++i)
                {
                    std::memcpy(buffer, ptr_at_(i), sizeof(value_type));
                    std::memcpy(ptr_at_(i), other.ptr_at_(i), sizeof(value_type));
                    std::memcpy(other.ptr_at_(i), buffer, sizeof(value_type));
                }
                if (this_size > other_size)
                    std::memcpy(other.ptr_at_(common), ptr_at_(common), (this_size - common) * sizeof(value_type));
                else if (other_size > this_size)
                    std::memcpy(ptr_at_(common), other.ptr_at_(common), (other_size - common) * sizeof(value_type));
                m_size = other_size;
                other.m_size = this_size;
                return;
            }
        }
        const size_type this_size = m_size;
        const size_type other_size = other.m_size;
        const size_type common = s_min_of(this_size, other_size);
        for (size_type i = 0; i < common; ++i)
            std::swap((*this)[i], other[i]);
        if (this_size > other_size)
        {
            for (size_type i = common; i < this_size; ++i)
            {
                other.place_at_(i, std::move(*ptr_at_(i)));
                ++other.m_size;
            }
            destroy_range_(common, this_size);
            m_size = other_size;
        }
        else if (other_size > this_size)
        {
            for (size_type i = common; i < other_size; ++i)
            {
                place_at_(i, std::move(*other.ptr_at_(i)));
                ++m_size;
            }
            other.destroy_range_(common, other_size);
            other.m_size = this_size;
        }
    }
    constexpr void swap_mixed_(small_vector_T& other)
    {
        small_vector_T& heap_side = m_heap != nullptr ? *this : other;
        small_vector_T& inline_side = m_heap != nullptr ? other : *this;
        const size_type inline_count = inline_side.m_size;
        const size_type heap_count = heap_side.m_size;
        heap_side.relocate_into_(heap_side.m_storage.data(), inline_side.data_(), inline_count);
        inline_side.destroy_range_(0, inline_count);
        pointer heap_buffer = heap_side.m_heap;
        const size_type heap_capacity = heap_side.m_capacity;
        heap_side.m_heap = nullptr;
        heap_side.m_capacity = InlineCapacity;
        heap_side.m_size = inline_count;
        inline_side.m_heap = heap_buffer;
        inline_side.m_capacity = heap_capacity;
        inline_side.m_size = heap_count;
    }
    constexpr void steal_from_(small_vector_T& other) noexcept (std::is_nothrow_move_constructible_v<value_type>)
    {
        destroy_elements_();
        release_storage_();
        if (other.m_heap != nullptr)
        {
            m_heap = other.m_heap;
            m_capacity = other.m_capacity;
            m_size = other.m_size;
            other.m_heap = nullptr;
            other.m_capacity = InlineCapacity;
            other.m_size = 0;
            return;
        }
        const size_type count = other.m_size;
        if (count > 0)
        {
            relocate_into_(data_(), other.data_(), count);
            m_size = count;
            other.destroy_elements_();
        }
    }
    constexpr void move_elements_from_(small_vector_T& other)
    {
        const size_type count = other.m_size;
        destroy_elements_();
        ensure_capacity_(count);
        relocate_into_(data_(), other.data_(), count);
        m_size = count;
        other.destroy_elements_();
    }
    template <typename InputIt>
    constexpr void push_range_(InputIt first, InputIt last)
    {
        if constexpr (s_trivialCopy && std::contiguous_iterator<InputIt>
                      && std::same_as<std::iter_value_t<InputIt>, value_type>)
        {
            if (!std::is_constant_evaluated())
            {
                const auto distance = last - first;
                assert(distance >= 0 && "unennhexium::small_vector: invalid range");
                const size_type count = static_cast<size_type>(distance);
                if (count > max_size_())
                    UNENNHEXIUM_THROW(std::length_error{ "unennhexium::small_vector: range exceeds max_size" });
                if (count > InlineCapacity)
                {
                    pointer buffer = allocate_(count);
                    m_heap = buffer;
                    m_capacity = count;
                }
                if (count > 0)
                    std::memcpy(data_(), std::to_address(first), count * sizeof(value_type));
                m_size = count;
                return;
            }
        }
UNENNHEXIUM_TRY
        {
            for (; first != last; ++first)
                emplace_back(*first);
        }
UNENNHEXIUM_CATCH_ALL
        {
            destroy_elements_();
            release_storage_();
UNENNHEXIUM_RETHROW;
        }
    }
    constexpr void copy_from_(const small_vector_T& other)
    {
        const size_type count = other.m_size;
        if (count > InlineCapacity)
        {
            pointer buffer = allocate_(count);
UNENNHEXIUM_TRY
            {
                copy_into_(buffer, other.data_(), count);
            }
UNENNHEXIUM_CATCH_ALL
            {
                deallocate_(buffer, count);
UNENNHEXIUM_RETHROW;
            }
            m_heap = buffer;
            m_capacity = count;
            m_size = count;
            return;
        }
        copy_into_(m_storage.data(), other.data_(), count);
        m_size = count;
    }
    constexpr void assign_from_(const small_vector_T& other)
    {
        const size_type count = other.m_size;
        if (count > m_capacity)
        {
            const size_type new_capacity = grown_capacity_(count);
            pointer buffer = allocate_(new_capacity);
UNENNHEXIUM_TRY
            {
                copy_into_(buffer, other.data_(), count);
            }
UNENNHEXIUM_CATCH_ALL
            {
                deallocate_(buffer, new_capacity);
UNENNHEXIUM_RETHROW;
            }
            destroy_elements_();
            release_storage_();
            m_heap = buffer;
            m_capacity = new_capacity;
            m_size = count;
            return;
        }
        const size_type common = s_min_of(count, m_size);
        for (size_type i = 0; i < common; ++i)
            (*this)[i] = other[i];
        if (count > m_size)
        {
            copy_into_(ptr_at_(m_size), other.data_() + common, count - common);
            m_size = count;
            return;
        }
        destroy_range_(count, m_size);
        m_size = count;
    }
};

template <typename T, size_t InlineCapacity1, size_t InlineCapacity2, typename Allocator>
constexpr bool operator==(
    const small_vector_T<T, InlineCapacity1, Allocator>& lhs,
    const small_vector_T<T, InlineCapacity2, Allocator>& rhs
)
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

template <typename T, size_t InlineCapacity1, size_t InlineCapacity2, typename Allocator>
requires (requires (const T& a, const T& b) { a <=> b; })
constexpr auto operator<=>(
    const small_vector_T<T, InlineCapacity1, Allocator>& lhs,
    const small_vector_T<T, InlineCapacity2, Allocator>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, size_t InlineCapacity, typename Allocator>
constexpr void swap(
    small_vector_T<T, InlineCapacity, Allocator>& lhs,
    small_vector_T<T, InlineCapacity, Allocator>& rhs
)
noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace unennhexium
{
template <typename T, size_t InlineCapacity, typename Allocator = std::allocator<T>>
using small_vector = ::unennhexium_internal_small_vector::small_vector_T<T, InlineCapacity, Allocator>;
}

#endif
