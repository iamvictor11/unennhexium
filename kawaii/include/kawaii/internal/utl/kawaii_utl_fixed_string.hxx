// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <algorithm>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <format>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
template <std::size_t Capacity, typename CharT = char, typename Traits = std::char_traits<CharT> >
class fixed_string_t final
{
    static_assert(Capacity > 0, "fixed_string_t capacity must be greater than 0");
public:
    using traits_type = Traits;
    using value_type = CharT;
    using allocator_type = std::allocator<CharT>;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = pointer;
    using const_iterator = const_pointer;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    using string_view_type = std::basic_string_view<CharT, Traits>;
    using std_string_type = std::basic_string<CharT, Traits, allocator_type>;
public:
    static constexpr size_type npos = static_cast<size_type>(-1);
    static constexpr size_type static_capacity = Capacity;
private:
    value_type m_buffer[Capacity + 1] {};
    size_type m_size { 0 };
public:
    constexpr fixed_string_t() noexcept { terminate_(); }
    explicit constexpr fixed_string_t(const allocator_type&) noexcept { terminate_(); }
    constexpr fixed_string_t(size_type count, value_type ch, const allocator_type& = allocator_type()) { assign(count, ch); }
    constexpr fixed_string_t(const fixed_string_t& other) { assign(other.data(), other.m_size); }
    constexpr fixed_string_t(const fixed_string_t& other, size_type pos, const allocator_type& = allocator_type())
    {
        check_pos_(pos, other.m_size);
        assign(other.data() + pos, other.m_size - pos);
    }
    constexpr fixed_string_t(fixed_string_t&& other) noexcept { assign(other.data(), other.m_size); other.clear(); }
    constexpr fixed_string_t(fixed_string_t&& other, const allocator_type&) noexcept { assign(other.data(), other.m_size); other.clear(); }
    constexpr fixed_string_t(const CharT* s, size_type count, const allocator_type& = allocator_type()) { assign(s, count); }
    constexpr fixed_string_t(const CharT* s, const allocator_type& = allocator_type()) { assign(s); }
    template <std::input_iterator InputIt>
    constexpr fixed_string_t(InputIt first, InputIt last, const allocator_type& = allocator_type()) { assign_range_(first, last); }
    constexpr fixed_string_t(std::initializer_list<CharT> ilist, const allocator_type& = allocator_type()) { assign_range_(ilist.begin(), ilist.end()); }
    template <typename S>
    requires (std::convertible_to<const S&, string_view_type> && (!std::same_as<std::remove_cvref_t<S>, fixed_string_t>))
    explicit constexpr fixed_string_t(const S& t, const allocator_type& = allocator_type())
    {
        const string_view_type sv = t;
        assign(sv.data(), sv.size());
    }
    constexpr fixed_string_t(string_view_type sv, const allocator_type& = allocator_type()) { assign(sv.data(), sv.size()); }
    constexpr ~fixed_string_t() = default;
public:
    constexpr fixed_string_t& operator=(const fixed_string_t& other)
    {
        if (this != &other) assign(other.data(), other.m_size);
        return *this;
    }
    constexpr fixed_string_t& operator=(fixed_string_t&& other) noexcept
    {
        if (this != &other) { assign(other.data(), other.m_size); other.clear(); }
        return *this;
    }
    constexpr fixed_string_t& operator=(const CharT* s) { assign(s); return *this; }
    constexpr fixed_string_t& operator=(value_type ch) { assign(1, ch); return *this; }
    constexpr fixed_string_t& operator=(std::initializer_list<CharT> ilist) { assign_range_(ilist.begin(), ilist.end()); return *this; }
    constexpr fixed_string_t& operator=(string_view_type sv) { return assign(sv); }
    template <typename S>
    requires (std::convertible_to<const S&, string_view_type> && (!std::same_as<std::remove_cvref_t<S>, fixed_string_t>))
    constexpr fixed_string_t& operator=(const S& t) { return assign(t); }
public:
    constexpr fixed_string_t& assign(size_type count, value_type ch)
    {
        if (count > Capacity) throw std::length_error("fixed_string_t capacity exceeded");
        if (count > 0) traits_type::assign(m_buffer, count, ch);
        m_size = count;
        terminate_();
        return *this;
    }
    constexpr fixed_string_t& assign(const fixed_string_t& other)
    {
        if (this != &other) assign(other.data(), other.m_size);
        return *this;
    }
    constexpr fixed_string_t& assign(const fixed_string_t& other, size_type pos, size_type count = npos)
    {
        check_pos_(pos, other.m_size);
        const size_type len = count == npos ? other.m_size - pos : (std::min)(count, other.m_size - pos);
        return assign(other.data() + pos, len);
    }
    constexpr fixed_string_t& assign(fixed_string_t&& other) noexcept
    {
        if (this != &other) { assign(other.data(), other.m_size); other.clear(); }
        return *this;
    }
    constexpr fixed_string_t& assign(const CharT* s, size_type count)
    {
        if (s == nullptr && count > 0) throw std::invalid_argument("fixed_string_t: null pointer");
        if (count > Capacity) throw std::length_error("fixed_string_t capacity exceeded");
        if (count > 0)
        {
            if (s >= m_buffer && s < m_buffer + Capacity + 1)
            {
                fixed_string_t tmp(s, count);
                swap(tmp);
                return *this;
            }
            traits_type::copy(m_buffer, s, count);
        }
        m_size = count;
        terminate_();
        return *this;
    }
    constexpr fixed_string_t& assign(const CharT* s)
    {
        if (s == nullptr) throw std::invalid_argument("fixed_string_t: null pointer");
        return assign(s, traits_type::length(s));
    }
    template <std::input_iterator InputIt>
    constexpr fixed_string_t& assign(InputIt first, InputIt last)
    {
        fixed_string_t tmp;
        tmp.assign_range_(first, last);
        swap(tmp);
        return *this;
    }
    constexpr fixed_string_t& assign(std::initializer_list<CharT> ilist)
    {
        return assign(ilist.begin(), ilist.end());
    }
    constexpr fixed_string_t& assign(string_view_type sv) { return assign(sv.data(), sv.size()); }
    template <typename S>
    requires (std::convertible_to<const S&, string_view_type> && (!std::same_as<std::remove_cvref_t<S>, fixed_string_t>))
    constexpr fixed_string_t& assign(const S& t) { const string_view_type sv = t; return assign(sv.data(), sv.size()); }
public:
    constexpr allocator_type get_allocator() const noexcept { return allocator_type {}; }
public:
    constexpr reference at(size_type pos) { return m_buffer[check_index_(pos)]; }
    constexpr const_reference at(size_type pos) const { return m_buffer[check_index_(pos)]; }
    constexpr reference operator[](size_type pos) noexcept { return m_buffer[pos]; }
    constexpr const_reference operator[](size_type pos) const noexcept { return m_buffer[pos]; }
    constexpr reference front() noexcept { return m_buffer[0]; }
    constexpr const_reference front() const noexcept { return m_buffer[0]; }
    constexpr reference back() noexcept { return m_buffer[m_size - 1]; }
    constexpr const_reference back() const noexcept { return m_buffer[m_size - 1]; }
    constexpr pointer data() noexcept { return m_buffer; }
    constexpr const_pointer data() const noexcept { return m_buffer; }
    constexpr const_pointer c_str() const noexcept { return m_buffer; }
public:
    constexpr iterator begin() noexcept { return m_buffer; }
    constexpr const_iterator begin() const noexcept { return m_buffer; }
    constexpr const_iterator cbegin() const noexcept { return m_buffer; }
    constexpr iterator end() noexcept { return m_buffer + m_size; }
    constexpr const_iterator end() const noexcept { return m_buffer + m_size; }
    constexpr const_iterator cend() const noexcept { return m_buffer + m_size; }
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
    constexpr size_type max_size() const noexcept { return Capacity; }
    constexpr size_type capacity() const noexcept { return Capacity; }
    constexpr void reserve(size_type new_cap)
    {
        if (new_cap > Capacity) throw std::length_error("fixed_string_t capacity exceeded");
    }
    constexpr void shrink_to_fit() noexcept {}
public:
    constexpr void clear() noexcept { m_size = 0; terminate_(); }
    constexpr iterator insert(const_iterator pos, value_type ch)
    {
        const size_type index = position_index_(pos);
        ensure_insert_(index, 1);
        move_tail_(index, 1);
        m_buffer[index] = ch;
        m_size += 1;
        terminate_();
        return m_buffer + index;
    }
    constexpr iterator insert(const_iterator pos, size_type count, value_type ch)
    {
        const size_type index = position_index_(pos);
        if (count == 0) return m_buffer + index;
        ensure_insert_(index, count);
        move_tail_(index, count);
        traits_type::assign(m_buffer + index, count, ch);
        m_size += count;
        terminate_();
        return m_buffer + index;
    }
    constexpr iterator insert(const_iterator pos, const CharT* s, size_type count)
    {
        const size_type index = position_index_(pos);
        if (count == 0) return m_buffer + index;
        if (s == nullptr) throw std::invalid_argument("fixed_string_t: null pointer");
        ensure_insert_(index, count);
        if (s >= m_buffer && s < m_buffer + Capacity + 1)
        {
            fixed_string_t tmp(s, count);
            return insert(pos, tmp.data(), tmp.size());
        }
        move_tail_(index, count);
        traits_type::copy(m_buffer + index, s, count);
        m_size += count;
        terminate_();
        return m_buffer + index;
    }
    constexpr iterator insert(const_iterator pos, const CharT* s) { return insert(pos, s, traits_type::length(s)); }
    constexpr iterator insert(const_iterator pos, string_view_type sv) { return insert(pos, sv.data(), sv.size()); }
    template <std::input_iterator InputIt>
    constexpr iterator insert(const_iterator pos, InputIt first, InputIt last)
    {
        const size_type index = position_index_(pos);
        if (first == last) return m_buffer + index;
        fixed_string_t tmp(first, last);
        return insert(pos, tmp.data(), tmp.size());
    }
    constexpr iterator insert(const_iterator pos, std::initializer_list<CharT> ilist)
    {
        return insert(pos, ilist.begin(), ilist.end());
    }
    constexpr fixed_string_t& erase(size_type index = 0, size_type count = npos)
    {
        check_pos_(index, m_size);
        const size_type len = (std::min)(count, m_size - index);
        traits_type::move(m_buffer + index, m_buffer + index + len, m_size - index - len);
        m_size -= len;
        terminate_();
        return *this;
    }
    constexpr iterator erase(const_iterator pos)
    {
        const size_type index = position_index_(pos);
        erase(index, 1);
        return m_buffer + index;
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        const size_type index = position_index_(first);
        const size_type count = static_cast<size_type>(last - first);
        erase(index, count);
        return m_buffer + index;
    }
    constexpr void push_back(value_type ch)
    {
        if (m_size == Capacity) throw std::length_error("fixed_string_t capacity exceeded");
        m_buffer[m_size++] = ch;
        terminate_();
    }
    constexpr void pop_back()
    {
        if (m_size == 0)
            throw std::out_of_range("fixed_string_t::pop_back: empty string");
        --m_size;
        terminate_();
    }
    constexpr fixed_string_t& append(size_type count, value_type ch)
    {
        if (count > Capacity - m_size) throw std::length_error("fixed_string_t capacity exceeded");
        if (count > 0) traits_type::assign(m_buffer + m_size, count, ch);
        m_size += count;
        terminate_();
        return *this;
    }
    constexpr fixed_string_t& append(const fixed_string_t& str) { return append(str.data(), str.size()); }
    constexpr fixed_string_t& append(const fixed_string_t& str, size_type pos, size_type count = npos)
    {
        check_pos_(pos, str.m_size);
        const size_type len = (std::min)(count, str.m_size - pos);
        return append(str.data() + pos, len);
    }
    constexpr fixed_string_t& append(const CharT* s, size_type count)
    {
        if (s == nullptr && count > 0) throw std::invalid_argument("fixed_string_t: null pointer");
        if (count > Capacity - m_size) throw std::length_error("fixed_string_t capacity exceeded");
        if (count > 0)
        {
            if (s >= m_buffer && s < m_buffer + Capacity + 1)
            {
                fixed_string_t tmp(s, count);
                return append(tmp.data(), tmp.size());
            }
            traits_type::copy(m_buffer + m_size, s, count);
        }
        m_size += count;
        terminate_();
        return *this;
    }
    constexpr fixed_string_t& append(const CharT* s) { return append(s, traits_type::length(s)); }
    template <std::input_iterator InputIt>
    constexpr fixed_string_t& append(InputIt first, InputIt last)
    {
        fixed_string_t tmp(first, last);
        return append(tmp.data(), tmp.size());
    }
    constexpr fixed_string_t& append(std::initializer_list<CharT> ilist) { return append(ilist.begin(), ilist.end()); }
    constexpr fixed_string_t& append(string_view_type sv) { return append(sv.data(), sv.size()); }
    template <typename S>
    requires (std::convertible_to<const S&, string_view_type> && (!std::same_as<std::remove_cvref_t<S>, fixed_string_t>))
    constexpr fixed_string_t& append(const S& t) { const string_view_type sv = t; return append(sv.data(), sv.size()); }
public:
    constexpr fixed_string_t& operator+=(const fixed_string_t& str) { return append(str); }
    constexpr fixed_string_t& operator+=(value_type ch) { push_back(ch); return *this; }
    constexpr fixed_string_t& operator+=(const CharT* s) { return append(s); }
    constexpr fixed_string_t& operator+=(std::initializer_list<CharT> ilist) { return append(ilist); }
    constexpr fixed_string_t& operator+=(string_view_type sv) { return append(sv); }
    template <typename S>
    requires (std::convertible_to<const S&, string_view_type> && (!std::same_as<std::remove_cvref_t<S>, fixed_string_t>))
    constexpr fixed_string_t& operator+=(const S& t) { return append(t); }
public:
    constexpr int compare(const fixed_string_t& str) const noexcept { return view().compare(str.view()); }
    constexpr int compare(size_type pos1, size_type count1, const fixed_string_t& str) const
    {
        return view().substr(pos1, count1).compare(str.view());
    }
    constexpr int compare(size_type pos1, size_type count1, const fixed_string_t& str, size_type pos2, size_type count2 = npos) const
    {
        return view().substr(pos1, count1).compare(str.view().substr(pos2, count2));
    }
    constexpr int compare(const CharT* s) const { return view().compare(string_view_type(s)); }
    constexpr int compare(size_type pos1, size_type count1, const CharT* s) const
    {
        return view().substr(pos1, count1).compare(string_view_type(s));
    }
    constexpr int compare(size_type pos1, size_type count1, const CharT* s, size_type count2) const
    {
        return view().substr(pos1, count1).compare(string_view_type(s, count2));
    }
    constexpr int compare(string_view_type sv) const noexcept { return view().compare(sv); }
    constexpr int compare(size_type pos1, size_type count1, string_view_type sv) const
    {
        return view().substr(pos1, count1).compare(sv);
    }
    constexpr int compare(size_type pos1, size_type count1, string_view_type sv, size_type pos2, size_type count2 = npos) const
    {
        return view().substr(pos1, count1).compare(sv.substr(pos2, count2));
    }
    template <typename S>
    requires (std::convertible_to<const S&, string_view_type> && (!std::same_as<std::remove_cvref_t<S>, fixed_string_t>))
    constexpr int compare(const S& t) const noexcept { const string_view_type sv = t; return view().compare(sv); }
public:
    constexpr bool starts_with(string_view_type sv) const noexcept { return view().starts_with(sv); }
    constexpr bool starts_with(value_type ch) const noexcept { return !empty() && traits_type::eq(front(), ch); }
    constexpr bool starts_with(const CharT* s) const { return starts_with(string_view_type(s)); }
    constexpr bool ends_with(string_view_type sv) const noexcept { return view().ends_with(sv); }
    constexpr bool ends_with(value_type ch) const noexcept { return !empty() && traits_type::eq(back(), ch); }
    constexpr bool ends_with(const CharT* s) const { return ends_with(string_view_type(s)); }
    constexpr bool contains(string_view_type sv) const noexcept { return view().find(sv) != string_view_type::npos; }
    constexpr bool contains(value_type ch) const noexcept { return find(ch) != npos; }
    constexpr bool contains(const CharT* s) const { return contains(string_view_type(s)); }
public:
    constexpr fixed_string_t substr(size_type pos = 0, size_type count = npos) const
    {
        check_pos_(pos, m_size);
        const size_type len = (std::min)(count, m_size - pos);
        return fixed_string_t(m_buffer + pos, len);
    }
    constexpr size_type copy(CharT* dest, size_type count, size_type pos = 0) const
    {
        check_pos_(pos, m_size);
        const size_type len = (std::min)(count, m_size - pos);
        if (len > 0) traits_type::copy(dest, m_buffer + pos, len);
        return len;
    }
public:
    constexpr void resize(size_type count)
    {
        if (count > Capacity) throw std::length_error("fixed_string_t capacity exceeded");
        if (count > m_size) traits_type::assign(m_buffer + m_size, count - m_size, CharT{});
        m_size = count;
        terminate_();
    }
    constexpr void resize(size_type count, value_type ch)
    {
        if (count > Capacity) throw std::length_error("fixed_string_t capacity exceeded");
        if (count > m_size) traits_type::assign(m_buffer + m_size, count - m_size, ch);
        m_size = count;
        terminate_();
    }
    constexpr void swap(fixed_string_t& other) noexcept
    {
        if (this == &other) return;
        for (size_type i = 0; i <= Capacity; ++i)
            std::swap(m_buffer[i], other.m_buffer[i]);
        std::swap(m_size, other.m_size);
    }
public:
    constexpr size_type find(string_view_type sv, size_type pos = 0) const noexcept
    {
        const size_type r = view().find(sv, pos);
        return r == string_view_type::npos ? npos : r;
    }
    constexpr size_type find(const fixed_string_t& str, size_type pos = 0) const noexcept { return find(str.view(), pos); }
    constexpr size_type find(const CharT* s, size_type pos, size_type count) const { return find(string_view_type(s, count), pos); }
    constexpr size_type find(const CharT* s, size_type pos = 0) const { return find(string_view_type(s), pos); }
    constexpr size_type find(value_type ch, size_type pos = 0) const noexcept { return find(string_view_type(&ch, 1), pos); }

    constexpr size_type rfind(string_view_type sv, size_type pos = npos) const noexcept
    {
        const size_type r = view().rfind(sv, pos);
        return r == string_view_type::npos ? npos : r;
    }
    constexpr size_type rfind(const fixed_string_t& str, size_type pos = npos) const noexcept { return rfind(str.view(), pos); }
    constexpr size_type rfind(const CharT* s, size_type pos, size_type count) const { return rfind(string_view_type(s, count), pos); }
    constexpr size_type rfind(const CharT* s, size_type pos = npos) const { return rfind(string_view_type(s), pos); }
    constexpr size_type rfind(value_type ch, size_type pos = npos) const noexcept { return rfind(string_view_type(&ch, 1), pos); }

    constexpr size_type find_first_of(string_view_type sv, size_type pos = 0) const noexcept
    {
        const size_type r = view().find_first_of(sv, pos);
        return r == string_view_type::npos ? npos : r;
    }
    constexpr size_type find_first_of(const fixed_string_t& str, size_type pos = 0) const noexcept { return find_first_of(str.view(), pos); }
    constexpr size_type find_first_of(const CharT* s, size_type pos, size_type count) const { return find_first_of(string_view_type(s, count), pos); }
    constexpr size_type find_first_of(const CharT* s, size_type pos = 0) const { return find_first_of(string_view_type(s), pos); }
    constexpr size_type find_first_of(value_type ch, size_type pos = 0) const noexcept { return find_first_of(string_view_type(&ch, 1), pos); }

    constexpr size_type find_last_of(string_view_type sv, size_type pos = npos) const noexcept
    {
        const size_type r = view().find_last_of(sv, pos);
        return r == string_view_type::npos ? npos : r;
    }
    constexpr size_type find_last_of(const fixed_string_t& str, size_type pos = npos) const noexcept { return find_last_of(str.view(), pos); }
    constexpr size_type find_last_of(const CharT* s, size_type pos, size_type count) const { return find_last_of(string_view_type(s, count), pos); }
    constexpr size_type find_last_of(const CharT* s, size_type pos = npos) const { return find_last_of(string_view_type(s), pos); }
    constexpr size_type find_last_of(value_type ch, size_type pos = npos) const noexcept { return find_last_of(string_view_type(&ch, 1), pos); }

    constexpr size_type find_first_not_of(string_view_type sv, size_type pos = 0) const noexcept
    {
        const size_type r = view().find_first_not_of(sv, pos);
        return r == string_view_type::npos ? npos : r;
    }
    constexpr size_type find_first_not_of(const fixed_string_t& str, size_type pos = 0) const noexcept { return find_first_not_of(str.view(), pos); }
    constexpr size_type find_first_not_of(const CharT* s, size_type pos, size_type count) const { return find_first_not_of(string_view_type(s, count), pos); }
    constexpr size_type find_first_not_of(const CharT* s, size_type pos = 0) const { return find_first_not_of(string_view_type(s), pos); }
    constexpr size_type find_first_not_of(value_type ch, size_type pos = 0) const noexcept { return find_first_not_of(string_view_type(&ch, 1), pos); }

    constexpr size_type find_last_not_of(string_view_type sv, size_type pos = npos) const noexcept
    {
        const size_type r = view().find_last_not_of(sv, pos);
        return r == string_view_type::npos ? npos : r;
    }
    constexpr size_type find_last_not_of(const fixed_string_t& str, size_type pos = npos) const noexcept { return find_last_not_of(str.view(), pos); }
    constexpr size_type find_last_not_of(const CharT* s, size_type pos, size_type count) const { return find_last_not_of(string_view_type(s, count), pos); }
    constexpr size_type find_last_not_of(const CharT* s, size_type pos = npos) const { return find_last_not_of(string_view_type(s), pos); }
    constexpr size_type find_last_not_of(value_type ch, size_type pos = npos) const noexcept { return find_last_not_of(string_view_type(&ch, 1), pos); }
public:
    constexpr string_view_type view() const noexcept { return string_view_type(m_buffer, m_size); }
    constexpr operator string_view_type() const noexcept { return view(); }
    constexpr std_string_type str() const { return std_string_type(data(), m_size); }
public:
    constexpr bool full() const noexcept { return m_size == Capacity; }
    constexpr size_type remaining() const noexcept { return Capacity - m_size; }
    constexpr bool try_push_back(value_type ch) noexcept
    {
        if (full()) return false;
        m_buffer[m_size++] = ch;
        terminate_();
        return true;
    }
    constexpr void push_back_evict_front(value_type ch)
    {
        if (full()) pop_front();
        push_back(ch);
    }
    constexpr void pop_front() noexcept
    {
        if (m_size == 0) return;
        erase(0, 1);
    }
private:
    constexpr void terminate_() noexcept { m_buffer[m_size] = CharT {}; }
    static constexpr void check_pos_(size_type pos, size_type size)
    {
        if (pos > size) throw std::out_of_range("fixed_string_t: pos out of range");
    }
    constexpr size_type check_index_(size_type pos) const
    {
        if (pos >= m_size) throw std::out_of_range("fixed_string_t::at: index out of range");
        return pos;
    }
    constexpr size_type position_index_(const_iterator pos) const noexcept
    {
        return static_cast<size_type>(pos - m_buffer);
    }
    constexpr void ensure_insert_(size_type index, size_type count)
    {
        if (index > m_size) throw std::out_of_range("fixed_string_t::insert: position out of range");
        if (count > Capacity - m_size) throw std::length_error("fixed_string_t capacity exceeded");
    }
    constexpr void move_tail_(size_type index, size_type count) noexcept
    {
        if (m_size == index) return;
        traits_type::move(m_buffer + index + count, m_buffer + index, m_size - index);
    }
    template <std::input_iterator InputIt>
    constexpr void assign_range_(InputIt first, InputIt last)
    {
        size_type index = 0;
        for (; first != last; ++first)
        {
            if (index >= Capacity) throw std::length_error("fixed_string_t capacity exceeded");
            m_buffer[index++] = static_cast<value_type>(*first);
        }
        m_size = index;
        terminate_();
    }
};

template <std::size_t C1, std::size_t C2, typename CharT, typename Traits>
constexpr bool operator==(const fixed_string_t<C1, CharT, Traits>& lhs, const fixed_string_t<C2, CharT, Traits>& rhs) noexcept
{
    return lhs.size() == rhs.size() && Traits::compare(lhs.data(), rhs.data(), lhs.size()) == 0;
}
template <std::size_t C1, std::size_t C2, typename CharT, typename Traits>
constexpr auto operator<=>(const fixed_string_t<C1, CharT, Traits>& lhs, const fixed_string_t<C2, CharT, Traits>& rhs) noexcept
{
    return std::basic_string_view<CharT, Traits>(lhs.data(), lhs.size())
        <=> std::basic_string_view<CharT, Traits>(rhs.data(), rhs.size());
}

template <std::size_t C, typename CharT, typename Traits>
constexpr bool operator==(const fixed_string_t<C, CharT, Traits>& lhs, const CharT* rhs)
{
    return lhs.view() == std::basic_string_view<CharT, Traits>(rhs);
}
template <std::size_t C, typename CharT, typename Traits>
constexpr bool operator==(const CharT* lhs, const fixed_string_t<C, CharT, Traits>& rhs)
{
    return std::basic_string_view<CharT, Traits>(lhs) == rhs.view();
}
template <std::size_t C, typename CharT, typename Traits>
constexpr auto operator<=>(const fixed_string_t<C, CharT, Traits>& lhs, const CharT* rhs)
{
    return lhs.view() <=> std::basic_string_view<CharT, Traits>(rhs);
}
template <std::size_t C, typename CharT, typename Traits>
constexpr auto operator<=>(const CharT* lhs, const fixed_string_t<C, CharT, Traits>& rhs)
{
    return std::basic_string_view<CharT, Traits>(lhs) <=> rhs.view();
}

template <std::size_t C1, std::size_t C2, typename CharT, typename Traits>
constexpr auto operator+(const fixed_string_t<C1, CharT, Traits>& lhs, const fixed_string_t<C2, CharT, Traits>& rhs)
{
    fixed_string_t<C1 + C2, CharT, Traits> result;
    result.append(lhs.view());
    result.append(rhs.view());
    return result;
}
template <std::size_t C, typename CharT, typename Traits>
constexpr auto operator+(const fixed_string_t<C, CharT, Traits>& lhs, const CharT* rhs)
{
    std::basic_string<CharT, Traits> result = lhs.str();
    result += rhs;
    return result;
}
template <std::size_t C, typename CharT, typename Traits>
constexpr auto operator+(const CharT* lhs, const fixed_string_t<C, CharT, Traits>& rhs)
{
    std::basic_string<CharT, Traits> result = lhs;
    result += rhs.view();
    return result;
}
template <std::size_t C, typename CharT, typename Traits>
constexpr auto operator+(const fixed_string_t<C, CharT, Traits>& lhs, CharT rhs)
{
    fixed_string_t<C + 1, CharT, Traits> result(lhs);
    result.push_back(rhs);
    return result;
}
template <std::size_t C, typename CharT, typename Traits>
constexpr auto operator+(CharT lhs, const fixed_string_t<C, CharT, Traits>& rhs)
{
    fixed_string_t<C + 1, CharT, Traits> result;
    result.push_back(lhs);
    result.append(rhs.view());
    return result;
}
}

namespace kawaii::utl
{
template <std::size_t Capacity, typename CharT = char, typename Traits = std::char_traits<CharT> >
using fixed_string = ::kawaii_internal::utl::fixed_string_t<Capacity, CharT, Traits>;
}

namespace std
{
template <std::size_t Capacity, typename CharT, typename Traits>
struct formatter<::kawaii_internal::utl::fixed_string_t<Capacity, CharT, Traits>, CharT> :
    formatter<basic_string_view<CharT, Traits>, CharT>
{
    template <typename FormatContext>
    auto format(const ::kawaii_internal::utl::fixed_string_t<Capacity, CharT, Traits>& s,
                FormatContext& ctx) const
    {
        return formatter<basic_string_view<CharT, Traits>, CharT>::format(s.view(), ctx);
    }
};

template <std::size_t Capacity, typename CharT, typename Traits>
struct hash<::kawaii_internal::utl::fixed_string_t<Capacity, CharT, Traits> >
{
    std::size_t operator()(const ::kawaii_internal::utl::fixed_string_t<Capacity, CharT, Traits>& s) const noexcept
    {
        return std::hash<basic_string_view<CharT, Traits> >{}(s.view());
    }
};
}
