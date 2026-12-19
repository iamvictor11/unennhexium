// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_SMALL_STRING_HXX
#define UNENNHEXIUM_UNENNHEXIUM_SMALL_STRING_HXX
#include "./unennhexium_config.hxx"
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

namespace unennhexium_internal
{
namespace small_string_detail
{
template <typename Position, typename CharT>
concept char_position = std::same_as<Position, CharT*> || std::same_as<Position, const CharT*>;
}

// MARK: basic_small_string_T
template <typename CharT, size_t InlineCapacity, typename Traits = std::char_traits<CharT>, typename Allocator = std::allocator<CharT>>
class basic_small_string_T final
{
    static_assert(
        InlineCapacity > 0,
        "unennhexium::basic_small_string inline capacity must be greater than 0"
    );
    static_assert(
        std::is_same_v<typename Traits::char_type, CharT>,
        "unennhexium::basic_small_string requires Traits::char_type to be CharT"
    );
    static_assert(
        std::is_trivially_copyable_v<CharT>,
        "unennhexium::basic_small_string requires a trivially copyable character type"
    );
public:
    using traits_type = Traits;
    using value_type = CharT;
    using allocator_type = Allocator;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = typename std::allocator_traits<allocator_type>::pointer;
    using const_pointer = typename std::allocator_traits<allocator_type>::const_pointer;
    using iterator = pointer;
    using const_iterator = const_pointer;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    using string_view_type = std::basic_string_view<CharT, Traits>;
public:
    static constexpr size_type npos = static_cast<size_type>(-1);
private:
    using allocator_traits = std::allocator_traits<allocator_type>;
    static_assert(
        std::is_same_v<typename allocator_traits::value_type, value_type>,
        "unennhexium::basic_small_string requires an allocator whose value_type matches the character type"
    );
    static_assert(
        std::is_same_v<pointer, value_type*>,
        "unennhexium::basic_small_string requires an allocator whose pointer type is value_type*"
    );
    static_assert(
        std::is_same_v<const_pointer, const value_type*>,
        "unennhexium::basic_small_string requires an allocator whose const_pointer type is const value_type*"
    );
    static constexpr bool s_propagateOnCopyAssignment = allocator_traits::propagate_on_container_copy_assignment::value;
    static constexpr bool s_propagateOnMoveAssignment = allocator_traits::propagate_on_container_move_assignment::value;
    static constexpr bool s_propagateOnSwap = allocator_traits::propagate_on_container_swap::value;
    static constexpr bool s_alwaysEqual = allocator_traits::is_always_equal::value;
private:
    [[no_unique_address]] allocator_type m_alloc {};
    value_type m_inline[InlineCapacity + 1] {};
    pointer m_heap { nullptr };
    size_type m_size { 0 };
    size_type m_capacity { InlineCapacity };
public:
    constexpr basic_small_string_T() = default;
    explicit constexpr basic_small_string_T(const allocator_type& alloc) noexcept : m_alloc{ alloc } {}
    constexpr basic_small_string_T(const CharT* s) { assign(s); }
    constexpr basic_small_string_T(const CharT* s, const allocator_type& alloc) : m_alloc{ alloc } { assign(s); }
    constexpr basic_small_string_T(const CharT* s, const size_type count) { assign(s, count); }
    constexpr basic_small_string_T(const CharT* s, const size_type count, const allocator_type& alloc) : m_alloc{ alloc }
    {
        assign(s, count);
    }
    constexpr basic_small_string_T(const size_type count, const value_type ch) { assign(count, ch); }
    constexpr basic_small_string_T(const size_type count, const value_type ch, const allocator_type& alloc) : m_alloc{ alloc }
    {
        assign(count, ch);
    }
    constexpr basic_small_string_T(std::initializer_list<value_type> values) { assign(values.begin(), values.end()); }
    constexpr basic_small_string_T(std::initializer_list<value_type> values, const allocator_type& alloc) : m_alloc{ alloc }
    {
        assign(values.begin(), values.end());
    }
    explicit constexpr basic_small_string_T(const string_view_type sv) { assign(sv); }
    explicit constexpr basic_small_string_T(const string_view_type sv, const allocator_type& alloc) : m_alloc{ alloc }
    {
        assign(sv);
    }
    constexpr basic_small_string_T(
        const string_view_type sv, const size_type pos,
        const size_type count = npos, const allocator_type& alloc = allocator_type()
    ) : m_alloc{ alloc }
    {
        assert(pos <= sv.size() && "unennhexium::basic_small_string: position out of range");
        const string_view_type part = sv.substr(pos, count);
        assign_ptr_(part.data(), part.size());
    }
    template <std::input_iterator InputIt>
    constexpr basic_small_string_T(InputIt first, InputIt last) { assign_range_(first, last); }
    template <std::input_iterator InputIt>
    constexpr basic_small_string_T(InputIt first, InputIt last, const allocator_type& alloc) : m_alloc{ alloc }
    {
        assign_range_(first, last);
    }
    constexpr basic_small_string_T(const basic_small_string_T& other) :
        m_alloc{ allocator_traits::select_on_container_copy_construction(other.m_alloc) }
    {
        copy_from_(other);
    }
    constexpr basic_small_string_T(const basic_small_string_T& other, const allocator_type& alloc) : m_alloc{ alloc }
    {
        copy_from_(other);
    }
    constexpr basic_small_string_T(
        const basic_small_string_T& other, const size_type pos,
        const size_type count = npos, const allocator_type& alloc = allocator_type()
    ) : m_alloc{ alloc }
    {
        assert(pos <= other.m_size && "unennhexium::basic_small_string: position out of range");
        assign_ptr_(other.data_() + pos, s_min_of(count, other.m_size - pos));
    }
    constexpr basic_small_string_T(basic_small_string_T&& other)
    noexcept (std::is_nothrow_move_constructible_v<allocator_type>) : m_alloc{ std::move(other.m_alloc) }
    {
        steal_from_(other);
    }
    constexpr basic_small_string_T(basic_small_string_T&& other, const allocator_type& alloc) : m_alloc{ alloc }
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
            copy_from_(other);
            other.clear();
        }
    }
    constexpr ~basic_small_string_T()
    {
        release_storage_();
    }
public:
    constexpr basic_small_string_T& operator=(const basic_small_string_T& other)
    {
        if (this == &other)
            return *this;
        if constexpr (s_propagateOnCopyAssignment)
        {
            if constexpr (!s_alwaysEqual)
            {
                if (m_alloc != other.m_alloc)
                {
                    m_size = 0;
                    release_storage_();
                }
            }
            m_alloc = other.m_alloc;
        }
        assign_from_(other);
        return *this;
    }
    constexpr basic_small_string_T& operator=(basic_small_string_T&& other)
    noexcept ((s_propagateOnMoveAssignment || s_alwaysEqual)
        && (!s_propagateOnMoveAssignment || std::is_nothrow_move_assignable_v<allocator_type>))
    {
        if (this == &other)
            return *this;
        if constexpr (s_propagateOnMoveAssignment)
        {
            m_size = 0;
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
            {
                assign_from_(other);
                other.clear();
            }
        }
        return *this;
    }
    constexpr basic_small_string_T& operator=(const CharT* s) { return assign(s); }
    constexpr basic_small_string_T& operator=(const value_type ch) { return assign(size_type{ 1 }, ch); }
    constexpr basic_small_string_T& operator=(const string_view_type sv) { return assign(sv); }
    constexpr basic_small_string_T& operator=(std::initializer_list<value_type> values)
    {
        return assign(values.begin(), values.end());
    }
public:
    constexpr basic_small_string_T& assign(const size_type count, const value_type ch)
    {
        if (count > max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::assign: count exceeds max_size" });
        ensure_capacity_(count);
        s_assign_chars(data_(), count, ch);
        m_size = count;
        terminate_();
        return *this;
    }
    constexpr basic_small_string_T& assign(const basic_small_string_T& str)
    {
        if (this != &str)
            assign_ptr_(str.data_(), str.m_size);
        return *this;
    }
    constexpr basic_small_string_T& assign(const basic_small_string_T& str, const size_type pos,
        const size_type count = npos)
    {
        assert(pos <= str.m_size && "unennhexium::basic_small_string::assign: position out of range");
        return assign_ptr_(str.data_() + pos, s_min_of(count, str.m_size - pos));
    }
    constexpr basic_small_string_T& assign(const CharT* s, const size_type count)
    {
        return assign_ptr_(s, count);
    }
    constexpr basic_small_string_T& assign(const CharT* s) { return assign_ptr_(s, s_length_of(s)); }
    constexpr basic_small_string_T& assign(const string_view_type sv) { return assign_ptr_(sv.data(), sv.size()); }
    template <std::input_iterator InputIt>
    constexpr basic_small_string_T& assign(InputIt first, InputIt last)
    {
        basic_small_string_T temp { first, last, m_alloc };
        swap(temp);
        return *this;
    }
    constexpr basic_small_string_T& assign(std::initializer_list<value_type> values)
    {
        return assign(values.begin(), values.end());
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, CharT>)
    constexpr basic_small_string_T& assign_range(Range&& range)
    {
        return assign(std::ranges::begin(range), std::ranges::end(range));
    }
public:
    constexpr reference at(const size_type index) { return data_()[checked_(index)]; }
    constexpr const_reference at(const size_type index) const { return data_()[checked_(index)]; }
    constexpr reference operator[](const size_type index) noexcept { return data_()[index]; }
    constexpr const_reference operator[](const size_type index) const noexcept { return data_()[index]; }
    constexpr reference front() noexcept { return data_()[0]; }
    constexpr const_reference front() const noexcept { return data_()[0]; }
    constexpr reference back() noexcept { return data_()[m_size - 1]; }
    constexpr const_reference back() const noexcept { return data_()[m_size - 1]; }
    constexpr pointer data() noexcept { return data_(); }
    constexpr const_pointer data() const noexcept { return data_(); }
    constexpr const_pointer c_str() const noexcept { return data_(); }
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
    constexpr size_type length() const noexcept { return m_size; }
    constexpr size_type capacity() const noexcept { return m_capacity; }
    constexpr size_type max_size() const noexcept { return max_size_(); }
    constexpr void reserve(const size_type new_capacity)
    {
        if (new_capacity <= m_capacity)
            return;
        if (new_capacity > max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::reserve: capacity exceeds max_size" });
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
public:
    constexpr void clear() noexcept
    {
        m_size = 0;
        terminate_();
    }
public:
    constexpr basic_small_string_T& insert(const size_type pos, const string_view_type sv)
    {
        assert(pos <= m_size && "unennhexium::basic_small_string::insert: position out of range");
        return insert_chars_(pos, sv.data(), sv.size());
    }
    constexpr basic_small_string_T& insert(const size_type pos, const basic_small_string_T& str)
    {
        return insert(pos, str.view());
    }
    constexpr basic_small_string_T& insert(
        const size_type pos, const basic_small_string_T& str,
        const size_type pos2, const size_type count = npos
    )
    {
        assert(pos2 <= str.m_size && "unennhexium::basic_small_string::insert: position out of range");
        return insert(pos, str.view().substr(pos2, count));
    }
    constexpr basic_small_string_T& insert(const size_type pos, const CharT* s, const size_type count)
    {
        return insert(pos, string_view_type{ s, count });
    }
    constexpr basic_small_string_T& insert(const size_type pos, const CharT* s)
    {
        return insert(pos, string_view_type{ s });
    }
    constexpr basic_small_string_T& insert(const size_type pos, const size_type count, const value_type ch)
    {
        assert(pos <= m_size && "unennhexium::basic_small_string::insert: position out of range");
        if (count == 0)
            return *this;
        if (count > max_size_() - m_size)
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::insert: size exceeds max_size" });
        if (m_size + count > m_capacity)
        {
            const size_type new_capacity = grown_capacity_(m_size + count);
            pointer buffer = allocate_(new_capacity + 1);
            const size_type size = m_size;
            if (pos > 0)
                s_copy_chars(buffer, data_(), pos);
            s_assign_chars(buffer + pos, count, ch);
            if (size > pos)
                s_copy_chars(buffer + pos + count, data_() + pos, size - pos);
            buffer[size + count] = value_type{};
            release_storage_();
            m_heap = buffer;
            m_capacity = new_capacity;
            m_size = size + count;
            return *this;
        }
        s_shift_chars(data_() + pos + count, data_() + pos, m_size - pos);
        s_assign_chars(data_() + pos, count, ch);
        m_size += count;
        terminate_();
        return *this;
    }
    template <std::input_iterator InputIt>
    constexpr basic_small_string_T& insert(const size_type pos, InputIt first, InputIt last)
    {
        assert(pos <= m_size && "unennhexium::basic_small_string::insert: position out of range");
        const basic_small_string_T temp { first, last, m_alloc };
        return insert(pos, temp.view());
    }
    template <typename Position>
    requires (small_string_detail::char_position<Position, CharT>)
    constexpr iterator insert(Position position, const value_type ch)
    {
        const size_type index = position_index_(static_cast<const_iterator>(position));
        insert(index, size_type{ 1 }, ch);
        return begin() + index;
    }
    template <typename Position>
    requires (small_string_detail::char_position<Position, CharT>)
    constexpr iterator insert(Position position, const size_type count, const value_type ch)
    {
        const size_type index = position_index_(static_cast<const_iterator>(position));
        insert(index, count, ch);
        return begin() + index;
    }
    template <typename Position, std::input_iterator InputIt>
    requires (small_string_detail::char_position<Position, CharT>)
    constexpr iterator insert(Position position, InputIt first, InputIt last)
    {
        const size_type index = position_index_(static_cast<const_iterator>(position));
        insert(index, first, last);
        return begin() + index;
    }
    template <typename Position>
    requires (small_string_detail::char_position<Position, CharT>)
    constexpr iterator insert(Position position, std::initializer_list<value_type> values)
    {
        return insert(position, values.begin(), values.end());
    }
    template <typename Position, std::ranges::input_range Range>
    requires (small_string_detail::char_position<Position, CharT>
              && std::convertible_to<std::ranges::range_reference_t<Range>, CharT>)
    constexpr iterator insert_range(Position position, Range&& range)
    {
        return insert(position, std::ranges::begin(range), std::ranges::end(range));
    }
public:
    constexpr basic_small_string_T& erase(const size_type index = 0, const size_type count = npos)
    {
        assert(index <= m_size && "unennhexium::basic_small_string::erase: position out of range");
        erase_chars_(index, s_min_of(count, m_size - index));
        return *this;
    }
    template <typename Position>
    requires (small_string_detail::char_position<Position, CharT>)
    constexpr iterator erase(Position position)
    {
        const size_type index = position_index_(static_cast<const_iterator>(position));
        assert(index < m_size && "unennhexium::basic_small_string::erase: position out of range");
        erase_chars_(index, size_type{ 1 });
        return begin() + index;
    }
    template <typename First, typename Last>
    requires (small_string_detail::char_position<First, CharT> && small_string_detail::char_position<Last, CharT>)
    constexpr iterator erase(First first, Last last)
    {
        const size_type index = position_index_(static_cast<const_iterator>(first));
        const size_type last_index = position_index_(static_cast<const_iterator>(last));
        assert(
            index <= m_size && last_index <= m_size && index <= last_index &&
            "unennhexium::basic_small_string::erase: invalid range"
        );
        erase_chars_(index, last_index - index);
        return begin() + index;
    }
public:
    constexpr void push_back(const value_type ch)
    {
        if (m_size == max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::push_back: size exceeds max_size" });
        ensure_capacity_(m_size + 1);
        traits_type::assign(data_()[m_size], ch);
        ++m_size;
        terminate_();
    }
    constexpr void pop_back()
    {
        assert(m_size > 0 && "unennhexium::basic_small_string::pop_back: empty string");
        --m_size;
        terminate_();
    }
    constexpr basic_small_string_T& append(const size_type count, const value_type ch)
    {
        if (count == 0)
            return *this;
        if (count > max_size_() - m_size)
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::append: size exceeds max_size" });
        ensure_capacity_(m_size + count);
        s_assign_chars(data_() + m_size, count, ch);
        m_size += count;
        terminate_();
        return *this;
    }
    constexpr basic_small_string_T& append(const basic_small_string_T& str) { return append(str.view()); }
    constexpr basic_small_string_T& append(const basic_small_string_T& str, const size_type pos, const size_type count = npos)
    {
        assert(pos <= str.m_size && "unennhexium::basic_small_string::append: position out of range");
        return append(str.view().substr(pos, count));
    }
    constexpr basic_small_string_T& append(const CharT* s, const size_type count)
    {
        return append(string_view_type{ s, count });
    }
    constexpr basic_small_string_T& append(const CharT* s) { return append(string_view_type{ s }); }
    constexpr basic_small_string_T& append(const string_view_type sv) { return append_ptr_(sv.data(), sv.size()); }
    template <std::input_iterator InputIt>
    constexpr basic_small_string_T& append(InputIt first, InputIt last)
    {
        const basic_small_string_T temp { first, last, m_alloc };
        return append(temp.view());
    }
    constexpr basic_small_string_T& append(std::initializer_list<value_type> values)
    {
        return append(values.begin(), values.end());
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, CharT>)
    constexpr basic_small_string_T& append_range(Range&& range)
    {
        return append(std::ranges::begin(range), std::ranges::end(range));
    }
public:
    constexpr basic_small_string_T& operator+=(const basic_small_string_T& str) { return append(str); }
    constexpr basic_small_string_T& operator+=(const value_type ch)
    {
        push_back(ch);
        return *this;
    }
    constexpr basic_small_string_T& operator+=(const CharT* s) { return append(s); }
    constexpr basic_small_string_T& operator+=(const string_view_type sv) { return append(sv); }
public:
    constexpr basic_small_string_T& replace(const size_type pos, const size_type count, const basic_small_string_T& str)
    {
        return replace(pos, count, str.view());
    }
    constexpr basic_small_string_T& replace(const size_type pos, const size_type count, const string_view_type sv)
    {
        assert(pos <= m_size && "unennhexium::basic_small_string::replace: position out of range");
        return replace_chars_(pos, count, sv.data(), sv.size());
    }
    constexpr basic_small_string_T& replace(
        const size_type pos, const size_type count,
        const basic_small_string_T& str, const size_type pos2, const size_type count2 = npos
    )
    {
        assert(pos2 <= str.m_size && "unennhexium::basic_small_string::replace: position out of range");
        return replace(pos, count, str.view().substr(pos2, count2));
    }
    constexpr basic_small_string_T& replace(
        const size_type pos, const size_type count,
        const CharT* s, const size_type count2
    )
    {
        return replace(pos, count, string_view_type{ s, count2 });
    }
    constexpr basic_small_string_T& replace(const size_type pos, const size_type count, const CharT* s)
    {
        return replace(pos, count, string_view_type{ s });
    }
    constexpr basic_small_string_T& replace(
        const size_type pos, const size_type count,
        const size_type count2, const value_type ch
    )
    {
        const basic_small_string_T text { count2, ch, m_alloc };
        return replace(pos, count, text.view());
    }
    template <typename First, typename Last>
    requires (small_string_detail::char_position<First, CharT> && small_string_detail::char_position<Last, CharT>)
    constexpr basic_small_string_T& replace(First first, Last last, const basic_small_string_T& str)
    {
        return replace(first, last, str.view());
    }
    template <typename First, typename Last>
    requires (small_string_detail::char_position<First, CharT> && small_string_detail::char_position<Last, CharT>)
    constexpr basic_small_string_T& replace(First first, Last last, const string_view_type sv)
    {
        return replace_range_(static_cast<const_iterator>(first), static_cast<const_iterator>(last), sv);
    }
    template <typename First, typename Last>
    requires (small_string_detail::char_position<First, CharT> && small_string_detail::char_position<Last, CharT>)
    constexpr basic_small_string_T& replace(First first, Last last, const CharT* s, const size_type count2)
    {
        return replace(first, last, string_view_type{ s, count2 });
    }
    template <typename First, typename Last>
    requires (small_string_detail::char_position<First, CharT> && small_string_detail::char_position<Last, CharT>)
    constexpr basic_small_string_T& replace(First first, Last last, const CharT* s)
    {
        return replace(first, last, string_view_type{ s });
    }
    template <typename First, typename Last>
    requires (small_string_detail::char_position<First, CharT> && small_string_detail::char_position<Last, CharT>)
    constexpr basic_small_string_T& replace(First first, Last last, const size_type count2, const value_type ch)
    {
        const basic_small_string_T text { count2, ch, m_alloc };
        return replace(first, last, text.view());
    }
    template <typename First, typename Last, std::input_iterator InputIt>
    requires (small_string_detail::char_position<First, CharT> && small_string_detail::char_position<Last, CharT>)
    constexpr basic_small_string_T& replace(First first, Last last, InputIt first2, InputIt last2)
    {
        const basic_small_string_T text { first2, last2, m_alloc };
        return replace(first, last, text.view());
    }
    template <typename First, typename Last>
    requires (small_string_detail::char_position<First, CharT> && small_string_detail::char_position<Last, CharT>)
    constexpr basic_small_string_T& replace(First first, Last last, std::initializer_list<value_type> values)
    {
        return replace(first, last, values.begin(), values.end());
    }
public:
    constexpr int compare(const string_view_type sv) const noexcept { return view().compare(sv); }
    constexpr int compare(const size_type pos1, const size_type count1, const string_view_type sv) const
    {
        assert(pos1 <= m_size && "unennhexium::basic_small_string::compare: position out of range");
        return view().substr(pos1, count1).compare(sv);
    }
    template <typename S>
    requires (std::convertible_to<const S&, string_view_type>)
    constexpr int compare(
        const size_type pos1, const size_type count1, const S& t,
        const size_type pos2, const size_type count2 = npos
    ) const
    {
        const string_view_type sv = t;
        assert(pos1 <= m_size && "unennhexium::basic_small_string::compare: position out of range");
        assert(pos2 <= sv.size() && "unennhexium::basic_small_string::compare: position out of range");
        return view().substr(pos1, count1).compare(sv.substr(pos2, count2));
    }
    constexpr int compare(const basic_small_string_T& str) const noexcept { return compare(str.view()); }
    constexpr int compare(const size_type pos1, const size_type count1, const basic_small_string_T& str) const
    {
        return compare(pos1, count1, str.view());
    }
    constexpr int compare(
        const size_type pos1, const size_type count1, const basic_small_string_T& str,
        const size_type pos2, const size_type count2 = npos
    ) const
    {
        return compare(pos1, count1, str.view(), pos2, count2);
    }
    constexpr int compare(const CharT* s) const { return compare(string_view_type{ s }); }
    constexpr int compare(const size_type pos1, const size_type count1, const CharT* s) const
    {
        return compare(pos1, count1, string_view_type{ s });
    }
    constexpr int compare(
        const size_type pos1, const size_type count1, const CharT* s,
        const size_type count2
    ) const
    {
        return compare(pos1, count1, string_view_type{ s, count2 });
    }
public:
    constexpr bool starts_with(const string_view_type sv) const noexcept
    {
        return sv.empty() || (sv.size() <= m_size && traits_type::compare(data_(), sv.data(), sv.size()) == 0);
    }
    constexpr bool starts_with(const value_type ch) const noexcept
    {
        return !empty() && traits_type::eq(data_()[0], ch);
    }
    constexpr bool starts_with(const CharT* s) const { return starts_with(string_view_type{ s }); }
    constexpr bool ends_with(const string_view_type sv) const noexcept
    {
        return sv.empty() ||
            (sv.size() <= m_size && traits_type::compare(data_() + m_size - sv.size(), sv.data(), sv.size()) == 0);
    }
    constexpr bool ends_with(const value_type ch) const noexcept
    {
        return !empty() && traits_type::eq(data_()[m_size - 1], ch);
    }
    constexpr bool ends_with(const CharT* s) const { return ends_with(string_view_type{ s }); }
    constexpr bool contains(const string_view_type sv) const noexcept { return find(sv) != npos; }
    constexpr bool contains(const value_type ch) const noexcept { return find(ch) != npos; }
    constexpr bool contains(const CharT* s) const { return contains(string_view_type{ s }); }
public:
    constexpr basic_small_string_T substr(const size_type pos = 0, const size_type count = npos) const
    {
        assert(pos <= m_size && "unennhexium::basic_small_string::substr: position out of range");
        return basic_small_string_T{ *this, pos, s_min_of(count, m_size - pos) };
    }
    constexpr size_type copy(pointer dest, const size_type count, const size_type pos = 0) const
    {
        assert(pos <= m_size && "unennhexium::basic_small_string::copy: position out of range");
        const size_type len = s_min_of(count, m_size - pos);
        s_copy_chars(dest, data_() + pos, len);
        return len;
    }
public:
    constexpr size_type find(const string_view_type sv, const size_type pos = 0) const noexcept
    {
        return view().find(sv, pos);
    }
    constexpr size_type find(const value_type ch, const size_type pos = 0) const noexcept
    {
        return view().find(ch, pos);
    }
    constexpr size_type find(const basic_small_string_T& str, const size_type pos = 0) const noexcept
    {
        return find(str.view(), pos);
    }
    constexpr size_type find(const CharT* s, const size_type pos, const size_type count) const
    {
        return find(string_view_type{ s, count }, pos);
    }
    constexpr size_type find(const CharT* s, const size_type pos = 0) const
    {
        return find(string_view_type{ s }, pos);
    }
    constexpr size_type rfind(const string_view_type sv, const size_type pos = npos) const noexcept
    {
        return view().rfind(sv, pos);
    }
    constexpr size_type rfind(const value_type ch, const size_type pos = npos) const noexcept
    {
        return view().rfind(ch, pos);
    }
    constexpr size_type rfind(const basic_small_string_T& str, const size_type pos = npos) const noexcept
    {
        return rfind(str.view(), pos);
    }
    constexpr size_type rfind(const CharT* s, const size_type pos, const size_type count) const
    {
        return rfind(string_view_type{ s, count }, pos);
    }
    constexpr size_type rfind(const CharT* s, const size_type pos = npos) const
    {
        return rfind(string_view_type{ s }, pos);
    }
    constexpr size_type find_first_of(const string_view_type sv, const size_type pos = 0) const noexcept
    {
        return view().find_first_of(sv, pos);
    }
    constexpr size_type find_first_of(const value_type ch, const size_type pos = 0) const noexcept
    {
        return view().find_first_of(ch, pos);
    }
    constexpr size_type find_first_of(const basic_small_string_T& str, const size_type pos = 0) const noexcept
    {
        return find_first_of(str.view(), pos);
    }
    constexpr size_type find_first_of(const CharT* s, const size_type pos, const size_type count) const
    {
        return find_first_of(string_view_type{ s, count }, pos);
    }
    constexpr size_type find_first_of(const CharT* s, const size_type pos = 0) const
    {
        return find_first_of(string_view_type{ s }, pos);
    }
    constexpr size_type find_last_of(const string_view_type sv, const size_type pos = npos) const noexcept
    {
        return view().find_last_of(sv, pos);
    }
    constexpr size_type find_last_of(const value_type ch, const size_type pos = npos) const noexcept
    {
        return view().find_last_of(ch, pos);
    }
    constexpr size_type find_last_of(const basic_small_string_T& str, const size_type pos = npos) const noexcept
    {
        return find_last_of(str.view(), pos);
    }
    constexpr size_type find_last_of(const CharT* s, const size_type pos, const size_type count) const
    {
        return find_last_of(string_view_type{ s, count }, pos);
    }
    constexpr size_type find_last_of(const CharT* s, const size_type pos = npos) const
    {
        return find_last_of(string_view_type{ s }, pos);
    }
    constexpr size_type find_first_not_of(const string_view_type sv, const size_type pos = 0) const noexcept
    {
        return view().find_first_not_of(sv, pos);
    }
    constexpr size_type find_first_not_of(const value_type ch, const size_type pos = 0) const noexcept
    {
        return view().find_first_not_of(ch, pos);
    }
    constexpr size_type find_first_not_of(const basic_small_string_T& str, const size_type pos = 0) const noexcept
    {
        return find_first_not_of(str.view(), pos);
    }
    constexpr size_type find_first_not_of(const CharT* s, const size_type pos, const size_type count) const
    {
        return find_first_not_of(string_view_type{ s, count }, pos);
    }
    constexpr size_type find_first_not_of(const CharT* s, const size_type pos = 0) const
    {
        return find_first_not_of(string_view_type{ s }, pos);
    }
    constexpr size_type find_last_not_of(const string_view_type sv, const size_type pos = npos) const noexcept
    {
        return view().find_last_not_of(sv, pos);
    }
    constexpr size_type find_last_not_of(const value_type ch, const size_type pos = npos) const noexcept
    {
        return view().find_last_not_of(ch, pos);
    }
    constexpr size_type find_last_not_of(const basic_small_string_T& str, const size_type pos = npos) const noexcept
    {
        return find_last_not_of(str.view(), pos);
    }
    constexpr size_type find_last_not_of(const CharT* s, const size_type pos, const size_type count) const
    {
        return find_last_not_of(string_view_type{ s, count }, pos);
    }
    constexpr size_type find_last_not_of(const CharT* s, const size_type pos = npos) const
    {
        return find_last_not_of(string_view_type{ s }, pos);
    }
public:
    constexpr void resize(const size_type count)
    {
        if (count > max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::resize: count exceeds max_size" });
        if (count > m_size)
        {
            ensure_capacity_(count);
            s_assign_chars(data_() + m_size, count - m_size, value_type{});
        }
        m_size = count;
        terminate_();
    }
    constexpr void resize(const size_type count, const value_type ch)
    {
        if (count > max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::resize: count exceeds max_size" });
        if (count > m_size)
        {
            ensure_capacity_(count);
            s_assign_chars(data_() + m_size, count - m_size, ch);
        }
        m_size = count;
        terminate_();
    }
    template <typename Operation>
    constexpr void resize_and_overwrite(const size_type count, Operation op)
    {
        if (count > max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::resize_and_overwrite: count exceeds max_size" });
        ensure_capacity_(count);
        if (count > m_size)
            s_assign_chars(data_() + m_size, count - m_size, value_type{});
        m_size = count;
        terminate_();
        const size_type written = static_cast<size_type>(op(data_(), count));
        assert(written <= count && "unennhexium::basic_small_string::resize_and_overwrite: op returned too large a size");
        m_size = written;
        terminate_();
    }
    constexpr void swap(basic_small_string_T& other)
    noexcept (!s_propagateOnSwap || std::is_nothrow_swappable_v<allocator_type>)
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
            assert(m_alloc == other.m_alloc && "unennhexium::basic_small_string::swap: unequal allocators without propagation");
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
            const size_type this_size = m_size;
            const size_type other_size = other.m_size;
            const size_type common = s_min_of(this_size, other_size);
            for (size_type i = 0; i < common; ++i)
            {
                using std::swap;
                swap(m_inline[i], other.m_inline[i]);
            }
            if (this_size > other_size)
                s_copy_chars(other.m_inline + common, m_inline + common, this_size - common);
            else if (other_size > this_size)
                s_copy_chars(m_inline + common, other.m_inline + common, other_size - common);
            m_inline[other_size] = value_type{};
            other.m_inline[this_size] = value_type{};
            m_size = other_size;
            other.m_size = this_size;
            return;
        }
        basic_small_string_T& heap_side = m_heap != nullptr ? *this : other;
        basic_small_string_T& inline_side = m_heap != nullptr ? other : *this;
        const size_type inline_count = inline_side.m_size;
        const size_type heap_count = heap_side.m_size;
        s_copy_chars(heap_side.m_inline, inline_side.data_(), inline_count);
        heap_side.m_inline[inline_count] = value_type{};
        pointer heap_buffer = heap_side.m_heap;
        const size_type heap_capacity = heap_side.m_capacity;
        heap_side.m_heap = nullptr;
        heap_side.m_capacity = InlineCapacity;
        heap_side.m_size = inline_count;
        inline_side.m_heap = heap_buffer;
        inline_side.m_capacity = heap_capacity;
        inline_side.m_size = heap_count;
    }
public:
    constexpr string_view_type view() const noexcept { return string_view_type{ data_(), m_size }; }
    constexpr operator string_view_type() const noexcept { return view(); }
private:
    constexpr pointer data_() noexcept { return m_heap != nullptr ? m_heap : m_inline; }
    constexpr const_pointer data_() const noexcept
    {
        return m_heap != nullptr ? m_heap : static_cast<const_pointer>(m_inline);
    }
    static constexpr size_type s_min_of(const size_type lhs, const size_type rhs) noexcept
    {
        return lhs < rhs ? lhs : rhs;
    }
    constexpr size_type max_size_() const noexcept
    {
        const size_type alloc_limit = allocator_traits::max_size(m_alloc);
        const size_type ptrdiff_limit =
            static_cast<size_type>(std::numeric_limits<difference_type>::max()) / sizeof(value_type);
        const size_type limit = alloc_limit < ptrdiff_limit ? alloc_limit : ptrdiff_limit;
        return limit == 0 ? 0 : limit - 1;
    }
    constexpr size_type position_index_(const_iterator position) const noexcept
    {
        return static_cast<size_type>(position - cbegin());
    }
    constexpr size_type checked_(const size_type index) const
    {
        if (index >= m_size)
            UNENNHEXIUM_THROW(std::out_of_range{ "unennhexium::basic_small_string::at: index out of range" });
        return index;
    }
    static constexpr size_type s_length_of(const_pointer s) noexcept
    {
        size_type count = 0;
        while (!traits_type::eq(s[count], value_type{}))
            ++count;
        return count;
    }
    constexpr void terminate_() noexcept { data_()[m_size] = value_type{}; }
    constexpr pointer allocate_(const size_type count)
    {
        return allocator_traits::allocate(m_alloc, count);
    }
    constexpr void deallocate_(pointer buffer, const size_type count) noexcept
    {
        allocator_traits::deallocate(m_alloc, buffer, count);
    }
    constexpr void release_storage_() noexcept
    {
        if (m_heap == nullptr)
            return;
        deallocate_(m_heap, m_capacity + 1);
        m_heap = nullptr;
        m_capacity = InlineCapacity;
        if (m_size <= InlineCapacity)
            m_inline[m_size] = value_type{};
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
        assert(new_capacity > InlineCapacity && "unennhexium::basic_small_string: a reallocation must use the heap");
        assert(new_capacity >= m_size && "unennhexium::basic_small_string: a reallocation below the current size");
        pointer buffer = allocate_(new_capacity + 1);
        const size_type count = m_size;
        if (count > 0)
            s_copy_chars(buffer, data_(), count);
        buffer[count] = value_type{};
        release_storage_();
        m_heap = buffer;
        m_capacity = new_capacity;
    }
    constexpr void migrate_to_inline_()
    {
        assert(m_heap != nullptr && "unennhexium::basic_small_string: no heap storage to release");
        assert(m_size <= InlineCapacity && "unennhexium::basic_small_string: the characters do not fit into the inline storage");
        const size_type count = m_size;
        if (count > 0)
            s_copy_chars(m_inline, m_heap, count);
        m_inline[count] = value_type{};
        deallocate_(m_heap, m_capacity + 1);
        m_heap = nullptr;
        m_capacity = InlineCapacity;
    }
    constexpr void ensure_capacity_(const size_type needed)
    {
        if (needed <= m_capacity)
            return;
        if (needed > max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string: requested size exceeds max_size" });
        reallocate_(grown_capacity_(needed));
    }
    static constexpr void s_assign_chars(pointer dest, const size_type count, const value_type ch) noexcept
    {
        if (count == 0)
            return;
        if constexpr (sizeof(value_type) == 1 && std::is_integral_v<value_type>)
        {
            if (!std::is_constant_evaluated())
            {
                std::memset(dest, static_cast<int>(ch), count);
                return;
            }
        }
        for (size_type i = 0; i < count; ++i)
            traits_type::assign(dest[i], ch);
    }
    static constexpr void s_copy_chars(pointer dest, const_pointer src, const size_type count) noexcept
    {
        if (count == 0)
            return;
        if constexpr (std::is_trivially_copyable_v<value_type>)
        {
            if (!std::is_constant_evaluated())
            {
                std::memmove(dest, src, count * sizeof(value_type));
                return;
            }
        }
        for (size_type i = 0; i < count; ++i)
            traits_type::assign(dest[i], src[i]);
    }
    constexpr bool inside_storage_(const_pointer s) const noexcept
    {
        if (std::is_constant_evaluated())
            return false;
        const std::less<const_pointer> less {};
        const_pointer first = cbegin();
        const_pointer last = cbegin() + m_size;
        return !less(s, first) && !less(last, s);
    }
    constexpr void erase_chars_(const size_type index, const size_type removed) noexcept
    {
        if (removed == 0)
            return;
        s_copy_chars(data_() + index, data_() + index + removed, m_size - index - removed);
        m_size -= removed;
        terminate_();
    }
    constexpr basic_small_string_T& assign_ptr_(const_pointer s, const size_type count)
    {
        if (count > max_size_())
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::assign: count exceeds max_size" });
        if (count > m_capacity)
        {
            const size_type new_capacity = grown_capacity_(count);
            pointer buffer = allocate_(new_capacity + 1);
            if (count > 0)
                s_copy_chars(buffer, s, count);
            buffer[count] = value_type{};
            release_storage_();
            m_heap = buffer;
            m_capacity = new_capacity;
            m_size = count;
            return *this;
        }
        if (count > 0)
            s_copy_chars(data_(), s, count);
        m_size = count;
        terminate_();
        return *this;
    }
    constexpr basic_small_string_T& append_ptr_(const_pointer s, const size_type count)
    {
        if (count == 0)
            return *this;
        if (count > max_size_() - m_size)
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::append: size exceeds max_size" });
        if (m_size + count > m_capacity)
        {
            const size_type new_capacity = grown_capacity_(m_size + count);
            pointer buffer = allocate_(new_capacity + 1);
            const size_type size = m_size;
            if (size > 0)
                s_copy_chars(buffer, data_(), size);
            s_copy_chars(buffer + size, s, count);
            buffer[size + count] = value_type{};
            release_storage_();
            m_heap = buffer;
            m_capacity = new_capacity;
            m_size = size + count;
            return *this;
        }
        s_copy_chars(data_() + m_size, s, count);
        m_size += count;
        terminate_();
        return *this;
    }
    static constexpr void s_shift_chars(pointer dest, const_pointer src, const size_type count) noexcept
    {
        if (count == 0)
            return;
        if constexpr (std::is_trivially_copyable_v<value_type>)
        {
            if (!std::is_constant_evaluated())
            {
                std::memmove(dest, src, count * sizeof(value_type));
                return;
            }
        }
        for (size_type i = count; i > 0; --i)
            traits_type::assign(dest[i - 1], src[i - 1]);
    }
    constexpr void insert_external_(const size_type index, const_pointer s, const size_type count)
    {
        if (m_size + count > m_capacity)
        {
            const size_type new_capacity = grown_capacity_(m_size + count);
            pointer buffer = allocate_(new_capacity + 1);
            const size_type size = m_size;
            if (index > 0)
                s_copy_chars(buffer, data_(), index);
            s_copy_chars(buffer + index, s, count);
            if (size > index)
                s_copy_chars(buffer + index + count, data_() + index, size - index);
            buffer[size + count] = value_type{};
            release_storage_();
            m_heap = buffer;
            m_capacity = new_capacity;
            m_size = size + count;
            return;
        }
        s_shift_chars(data_() + index + count, data_() + index, m_size - index);
        s_copy_chars(data_() + index, s, count);
        m_size += count;
        terminate_();
    }
    constexpr basic_small_string_T& insert_chars_(const size_type index, const_pointer s, const size_type count)
    {
        assert(index <= m_size && "unennhexium::basic_small_string::insert: position out of range");
        if (count == 0)
            return *this;
        if (count > max_size_() - m_size)
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::insert: size exceeds max_size" });
        if (std::is_constant_evaluated() || inside_storage_(s))
        {
            const basic_small_string_T temp { s, count, m_alloc };
            insert_external_(index, temp.data_(), count);
            return *this;
        }
        insert_external_(index, s, count);
        return *this;
    }
    constexpr void replace_external_(const size_type pos, const size_type removed,
        const_pointer text, const size_type text_count)
    {
        const size_type needed = m_size - removed + text_count;
        const size_type tail = m_size - pos - removed;
        if (needed > m_capacity)
        {
            const size_type new_capacity = grown_capacity_(needed);
            pointer buffer = allocate_(new_capacity + 1);
            if (pos > 0)
                s_copy_chars(buffer, data_(), pos);
            if (text_count > 0)
                s_copy_chars(buffer + pos, text, text_count);
            if (tail > 0)
                s_copy_chars(buffer + pos + text_count, data_() + pos + removed, tail);
            buffer[needed] = value_type{};
            release_storage_();
            m_heap = buffer;
            m_capacity = new_capacity;
            m_size = needed;
            return;
        }
        if (tail > 0 && text_count != removed)
        {
            if (text_count > removed)
                s_shift_chars(data_() + pos + text_count, data_() + pos + removed, tail);
            else
                s_copy_chars(data_() + pos + text_count, data_() + pos + removed, tail);
        }
        if (text_count > 0)
            s_copy_chars(data_() + pos, text, text_count);
        m_size = needed;
        terminate_();
    }
    constexpr basic_small_string_T& replace_chars_(const size_type pos, const size_type count,
        const_pointer text, const size_type text_count)
    {
        assert(pos <= m_size && "unennhexium::basic_small_string::replace: position out of range");
        const size_type removed = s_min_of(count, m_size - pos);
        if (text_count > max_size_() - (m_size - removed))
            UNENNHEXIUM_THROW(std::length_error{ "unennhexium::basic_small_string::replace: size exceeds max_size" });
        if (text_count > 0 && (std::is_constant_evaluated() || inside_storage_(text)))
        {
            const basic_small_string_T temp { text, text_count, m_alloc };
            replace_external_(pos, removed, temp.data_(), text_count);
            return *this;
        }
        replace_external_(pos, removed, text, text_count);
        return *this;
    }
    constexpr basic_small_string_T& replace_range_(const_iterator first, const_iterator last,
        const string_view_type sv)
    {
        const size_type index = position_index_(first);
        const size_type last_index = position_index_(last);
        assert(
            index <= m_size && last_index <= m_size && index <= last_index &&
            "unennhexium::basic_small_string::replace: invalid range"
        );
        return replace_chars_(index, last_index - index, sv.data(), sv.size());
    }
    constexpr void copy_from_(const basic_small_string_T& other)
    {
        const size_type count = other.m_size;
        if (count > InlineCapacity)
        {
            pointer buffer = allocate_(count + 1);
            if (count > 0)
                s_copy_chars(buffer, other.data_(), count);
            buffer[count] = value_type{};
            m_heap = buffer;
            m_capacity = count;
            m_size = count;
            return;
        }
        if (count > 0)
            s_copy_chars(m_inline, other.data_(), count);
        m_inline[count] = value_type{};
        m_size = count;
    }
    constexpr void assign_from_(const basic_small_string_T& other)
    {
        assign_ptr_(other.data_(), other.m_size);
    }
    constexpr void steal_from_(basic_small_string_T& other) noexcept
    {
        m_size = 0;
        release_storage_();
        if (other.m_heap != nullptr)
        {
            m_heap = other.m_heap;
            m_capacity = other.m_capacity;
            m_size = other.m_size;
            other.m_heap = nullptr;
            other.m_capacity = InlineCapacity;
            other.m_size = 0;
            other.m_inline[0] = value_type{};
            return;
        }
        if (other.m_size > 0)
        {
            s_copy_chars(m_inline, other.m_inline, other.m_size);
            m_size = other.m_size;
        }
        other.m_size = 0;
        other.m_inline[0] = value_type{};
        terminate_();
    }
    template <std::input_iterator InputIt>
    constexpr void assign_range_(InputIt first, InputIt last)
    {
        if constexpr (
            std::contiguous_iterator<InputIt> &&
            std::same_as<std::iter_value_t<InputIt>, value_type> &&
            std::is_trivially_copyable_v<value_type>
        )
        {
            if (!std::is_constant_evaluated())
            {
                const auto distance = last - first;
                assert(distance >= 0 && "unennhexium::basic_small_string: invalid range");
                assign(std::to_address(first), static_cast<size_type>(distance));
                return;
            }
        }
UNENNHEXIUM_TRY
        {
            for (; first != last; ++first)
                push_back(static_cast<value_type>(*first));
        }
UNENNHEXIUM_CATCH_ALL
        {
            release_storage_();
UNENNHEXIUM_RETHROW;
        }
    }
};

template <typename CharT, size_t InlineCapacity1, size_t InlineCapacity2, typename Traits, typename Allocator>
constexpr bool operator==(
    const basic_small_string_T<CharT, InlineCapacity1, Traits, Allocator>& lhs,
    const basic_small_string_T<CharT, InlineCapacity2, Traits, Allocator>& rhs
) noexcept
{
    return lhs.view() == rhs.view();
}

template <typename CharT, size_t InlineCapacity1, size_t InlineCapacity2, typename Traits, typename Allocator>
constexpr std::strong_ordering operator<=>(
    const basic_small_string_T<CharT, InlineCapacity1, Traits, Allocator>& lhs,
    const basic_small_string_T<CharT, InlineCapacity2, Traits, Allocator>& rhs
) noexcept
{
    return lhs.view() <=> rhs.view();
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr bool operator==(
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& lhs,
    const CharT* rhs
) noexcept
{
    return lhs.view() == std::basic_string_view<CharT, Traits>(rhs);
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr bool operator==(
    const CharT* lhs,
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& rhs
) noexcept
{
    return std::basic_string_view<CharT, Traits>(lhs) == rhs.view();
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr std::strong_ordering operator<=>(
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& lhs,
    const CharT* rhs
) noexcept
{
    return lhs.view() <=> std::basic_string_view<CharT, Traits>(rhs);
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr std::strong_ordering operator<=>(
    const CharT* lhs,
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& rhs
) noexcept
{
    return std::basic_string_view<CharT, Traits>(lhs) <=> rhs.view();
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr bool operator==(
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& lhs,
    const std::basic_string_view<CharT, Traits> rhs
) noexcept
{
    return lhs.view() == rhs;
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr bool operator==(
    const std::basic_string_view<CharT, Traits> lhs,
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& rhs
) noexcept
{
    return lhs == rhs.view();
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr std::strong_ordering operator<=>(
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& lhs,
    const std::basic_string_view<CharT, Traits> rhs
) noexcept
{
    return lhs.view() <=> rhs;
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr std::strong_ordering operator<=>(
    const std::basic_string_view<CharT, Traits> lhs,
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& rhs
) noexcept
{
    return lhs <=> rhs.view();
}

template <typename CharT, size_t InlineCapacity1, size_t InlineCapacity2, typename Traits, typename Allocator>
constexpr basic_small_string_T<CharT, InlineCapacity1 + InlineCapacity2, Traits, Allocator> operator+(
    const basic_small_string_T<CharT, InlineCapacity1, Traits, Allocator>& lhs,
    const basic_small_string_T<CharT, InlineCapacity2, Traits, Allocator>& rhs
)
{
    basic_small_string_T<CharT, InlineCapacity1 + InlineCapacity2, Traits, Allocator> result { lhs.get_allocator() };
    result.append(lhs.view());
    result.append(rhs.view());
    return result;
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr basic_small_string_T<CharT, InlineCapacity, Traits, Allocator> operator+(
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& lhs,
    const CharT* rhs
)
{
    basic_small_string_T<CharT, InlineCapacity, Traits, Allocator> result { lhs.get_allocator() };
    result.append(lhs.view());
    result.append(rhs);
    return result;
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr basic_small_string_T<CharT, InlineCapacity, Traits, Allocator> operator+(
    const CharT* lhs,
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& rhs
)
{
    basic_small_string_T<CharT, InlineCapacity, Traits, Allocator> result { rhs.get_allocator() };
    result.append(lhs);
    result.append(rhs.view());
    return result;
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr basic_small_string_T<CharT, InlineCapacity + 1, Traits, Allocator> operator+(
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& lhs,
    const CharT rhs
)
{
    basic_small_string_T<CharT, InlineCapacity + 1, Traits, Allocator> result { lhs.get_allocator() };
    result.append(lhs.view());
    result.push_back(rhs);
    return result;
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr basic_small_string_T<CharT, InlineCapacity + 1, Traits, Allocator> operator+(
    const CharT lhs,
    const basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& rhs
)
{
    basic_small_string_T<CharT, InlineCapacity + 1, Traits, Allocator> result { rhs.get_allocator() };
    result.push_back(lhs);
    result.append(rhs.view());
    return result;
}

template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
constexpr void swap(
    basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& lhs,
    basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

// MARK: aliases
namespace unennhexium
{
template <size_t InlineCapacity, typename Traits = std::char_traits<char>, typename Allocator = std::allocator<char>>
using small_string = ::unennhexium_internal::basic_small_string_T<char, InlineCapacity, Traits, Allocator>;
template <size_t InlineCapacity, typename Traits = std::char_traits<wchar_t>, typename Allocator = std::allocator<wchar_t>>
using small_wstring = ::unennhexium_internal::basic_small_string_T<wchar_t, InlineCapacity, Traits, Allocator>;
template <size_t InlineCapacity, typename Traits = std::char_traits<char8_t>, typename Allocator = std::allocator<char8_t>>
using small_u8string = ::unennhexium_internal::basic_small_string_T<char8_t, InlineCapacity, Traits, Allocator>;
template <size_t InlineCapacity, typename Traits = std::char_traits<char16_t>, typename Allocator = std::allocator<char16_t>>
using small_u16string = ::unennhexium_internal::basic_small_string_T<char16_t, InlineCapacity, Traits, Allocator>;
template <size_t InlineCapacity, typename Traits = std::char_traits<char32_t>, typename Allocator = std::allocator<char32_t>>
using small_u32string = ::unennhexium_internal::basic_small_string_T<char32_t, InlineCapacity, Traits, Allocator>;
}

// MARK: hash
namespace std
{
template <typename CharT, size_t InlineCapacity, typename Traits, typename Allocator>
struct hash<::unennhexium_internal::basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>>
{
    size_t operator()(const ::unennhexium_internal::basic_small_string_T<CharT, InlineCapacity, Traits, Allocator>& value) const noexcept
    {
        return std::hash<basic_string_view<CharT, Traits>>{}(value.view());
    }
};
}

#endif
