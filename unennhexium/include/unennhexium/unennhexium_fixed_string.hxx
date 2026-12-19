// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_FIXED_STRING_HXX
#define UNENNHEXIUM_UNENNHEXIUM_FIXED_STRING_HXX
#include "./unennhexium_config.hxx"
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <version>

namespace unennhexium_internal
{
namespace fixed_string_detail
{
template <typename Position, typename CharT>
concept char_position = std::same_as<Position, CharT*> || std::same_as<Position, const CharT*>;

constexpr std::strong_ordering ordering_from_compare(const int result) noexcept
{
    if (result < 0)
        return std::strong_ordering::less;
    return result > 0 ? std::strong_ordering::greater : std::strong_ordering::equal;
}
}

// MARK: basic_fixed_string_T
template <typename CharT, size_t N, typename Traits = std::char_traits<CharT>>
class basic_fixed_string_T final
{
    static_assert(
        std::is_same_v<typename Traits::char_type, CharT>,
        "unennhexium::basic_fixed_string requires Traits::char_type to be CharT"
    );
    static_assert(
        std::is_trivially_copyable_v<CharT>,
        "unennhexium::basic_fixed_string requires a trivially copyable character type"
    );
public:
    using traits_type = Traits;
    using value_type = CharT;
    using allocator_type = std::allocator<CharT>;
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
    using string_view_type = std::basic_string_view<CharT, Traits>;
public:
    static constexpr size_type npos = static_cast<size_type>(-1);
private:
    value_type m_data[N + 1] {};
    size_type m_size { 0 };
public:
    constexpr basic_fixed_string_T() noexcept = default;
    constexpr basic_fixed_string_T(const basic_fixed_string_T&) noexcept = default;
    constexpr basic_fixed_string_T(basic_fixed_string_T&&) noexcept = default;
    constexpr basic_fixed_string_T(const CharT* s) { assign(s); }
    constexpr basic_fixed_string_T(const CharT* s, const size_type count) { assign(s, count); }
    constexpr basic_fixed_string_T(const size_type count, const value_type ch) { assign(count, ch); }
    constexpr basic_fixed_string_T(std::initializer_list<value_type> values)
    {
        assign(values.begin(), values.end());
    }
    explicit constexpr basic_fixed_string_T(const string_view_type sv) { assign(sv); }
    template <std::input_iterator InputIt>
    constexpr basic_fixed_string_T(InputIt first, InputIt last) { assign_range_(first, last); }
    constexpr ~basic_fixed_string_T() = default;
public:
    constexpr basic_fixed_string_T& operator=(const basic_fixed_string_T&) noexcept = default;
    constexpr basic_fixed_string_T& operator=(basic_fixed_string_T&&) noexcept = default;
    constexpr basic_fixed_string_T& operator=(const CharT* s) { return assign(s); }
    constexpr basic_fixed_string_T& operator=(const value_type ch) { return assign(1, ch); }
    constexpr basic_fixed_string_T& operator=(const string_view_type sv) { return assign(sv); }
    constexpr basic_fixed_string_T& operator=(std::initializer_list<value_type> values)
    {
        return assign(values.begin(), values.end());
    }
public:
    constexpr basic_fixed_string_T& assign(const size_type count, const value_type ch)
    {
        assert(count <= N && "unennhexium::basic_fixed_string::assign: capacity exceeded");
        s_assign_chars(m_data, count, ch);
        m_size = count;
        terminate_();
        return *this;
    }
    constexpr basic_fixed_string_T& assign(const basic_fixed_string_T& str)
    {
        if (this != &str)
            assign(str.m_data, str.m_size);
        return *this;
    }
    constexpr basic_fixed_string_T& assign(const basic_fixed_string_T& str, const size_type pos, const size_type count = npos)
    {
        assert(pos <= str.m_size && "unennhexium::basic_fixed_string::assign: position out of range");
        return assign(str.m_data + pos, s_min(count, str.m_size - pos));
    }
    constexpr basic_fixed_string_T& assign(const CharT* s, const size_type count)
    {
        assert(count <= N && "unennhexium::basic_fixed_string::assign: capacity exceeded");
        s_copy_chars(m_data, s, count);
        m_size = count;
        terminate_();
        return *this;
    }
    constexpr basic_fixed_string_T& assign(const CharT* s) { return assign(s, s_length_of(s)); }
    constexpr basic_fixed_string_T& assign(const string_view_type sv) { return assign(sv.data(), sv.size()); }
    template <std::input_iterator InputIt>
    constexpr basic_fixed_string_T& assign(InputIt first, InputIt last)
    {
        basic_fixed_string_T temp { first, last };
        swap(temp);
        return *this;
    }
    constexpr basic_fixed_string_T& assign(std::initializer_list<value_type> values)
    {
        return assign(values.begin(), values.end());
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, CharT>)
    constexpr basic_fixed_string_T& assign_range(Range&& range)
    {
        return assign(std::ranges::begin(range), std::ranges::end(range));
    }
public:
    constexpr reference at(const size_type index) { return m_data[checked_(index)]; }
    constexpr const_reference at(const size_type index) const { return m_data[checked_(index)]; }
    constexpr reference operator[](const size_type index) noexcept { return m_data[index]; }
    constexpr const_reference operator[](const size_type index) const noexcept { return m_data[index]; }
    constexpr reference front() noexcept { return m_data[0]; }
    constexpr const_reference front() const noexcept { return m_data[0]; }
    constexpr reference back() noexcept { return m_data[m_size - 1]; }
    constexpr const_reference back() const noexcept { return m_data[m_size - 1]; }
    constexpr pointer data() noexcept { return m_data; }
    constexpr const_pointer data() const noexcept { return m_data; }
    constexpr const_pointer c_str() const noexcept { return m_data; }
public:
    constexpr iterator begin() noexcept { return m_data; }
    constexpr const_iterator begin() const noexcept { return m_data; }
    constexpr const_iterator cbegin() const noexcept { return m_data; }
    constexpr iterator end() noexcept { return m_data + m_size; }
    constexpr const_iterator end() const noexcept { return m_data + m_size; }
    constexpr const_iterator cend() const noexcept { return m_data + m_size; }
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
    constexpr size_type capacity() const noexcept { return N; }
    constexpr size_type max_size() const noexcept { return N; }
    constexpr void reserve(const size_type new_capacity)
    {
        assert(new_capacity <= N && "unennhexium::basic_fixed_string::reserve: capacity exceeded");
    }
    constexpr void shrink_to_fit() noexcept {}
    constexpr allocator_type get_allocator() const noexcept { return allocator_type{}; }
public:
    constexpr void clear() noexcept
    {
        m_size = 0;
        terminate_();
    }
public:
    constexpr basic_fixed_string_T& insert(const size_type pos, const string_view_type sv)
    {
        assert(pos <= m_size && "unennhexium::basic_fixed_string::insert: position out of range");
        assert(sv.size() <= N - m_size && "unennhexium::basic_fixed_string::insert: capacity exceeded");
        if (sv.empty())
            return *this;
        const basic_fixed_string_T temp { sv };
        s_move_chars_right(m_data + pos + sv.size(), m_data + pos, m_size - pos);
        s_copy_chars(m_data + pos, temp.m_data, sv.size());
        m_size += sv.size();
        terminate_();
        return *this;
    }
    constexpr basic_fixed_string_T& insert(const size_type pos, const basic_fixed_string_T& str)
    {
        return insert(pos, str.view());
    }
    constexpr basic_fixed_string_T& insert(const size_type pos, const basic_fixed_string_T& str, const size_type pos2, const size_type count = npos)
    {
        assert(pos2 <= str.m_size && "unennhexium::basic_fixed_string::insert: position out of range");
        return insert(pos, str.view().substr(pos2, count));
    }
    constexpr basic_fixed_string_T& insert(const size_type pos, const CharT* s, const size_type count)
    {
        return insert(pos, string_view_type{ s, count });
    }
    constexpr basic_fixed_string_T& insert(const size_type pos, const CharT* s)
    {
        return insert(pos, string_view_type{ s });
    }
    constexpr basic_fixed_string_T& insert(const size_type pos, const size_type count, const value_type ch)
    {
        assert(pos <= m_size && "unennhexium::basic_fixed_string::insert: position out of range");
        assert(count <= N - m_size && "unennhexium::basic_fixed_string::insert: capacity exceeded");
        if (count == 0)
            return *this;
        s_move_chars_right(m_data + pos + count, m_data + pos, m_size - pos);
        s_assign_chars(m_data + pos, count, ch);
        m_size += count;
        terminate_();
        return *this;
    }
    template <std::input_iterator InputIt>
    constexpr basic_fixed_string_T& insert(const size_type pos, InputIt first, InputIt last)
    {
        assert(pos <= m_size && "unennhexium::basic_fixed_string::insert: position out of range");
        const basic_fixed_string_T temp { first, last };
        return insert(pos, temp.view());
    }
    template <typename Position>
    requires (fixed_string_detail::char_position<Position, CharT>)
    constexpr iterator insert(Position position, const value_type ch)
    {
        const size_type index = position_index_(position);
        insert(index, size_type{ 1 }, ch);
        return begin() + index;
    }
    template <typename Position>
    requires (fixed_string_detail::char_position<Position, CharT>)
    constexpr iterator insert(Position position, const size_type count, const value_type ch)
    {
        const size_type index = position_index_(position);
        insert(index, count, ch);
        return begin() + index;
    }
    template <typename Position, std::input_iterator InputIt>
    requires (fixed_string_detail::char_position<Position, CharT>)
    constexpr iterator insert(Position position, InputIt first, InputIt last)
    {
        const size_type index = position_index_(position);
        insert(index, first, last);
        return begin() + index;
    }
    template <typename Position>
    requires (fixed_string_detail::char_position<Position, CharT>)
    constexpr iterator insert(Position position, std::initializer_list<value_type> values)
    {
        return insert(position, values.begin(), values.end());
    }
    template <typename Position, std::ranges::input_range Range>
    requires (fixed_string_detail::char_position<Position, CharT> && std::convertible_to<std::ranges::range_reference_t<Range>, CharT>)
    constexpr iterator insert_range(Position position, Range&& range)
    {
        return insert(position, std::ranges::begin(range), std::ranges::end(range));
    }
public:
    constexpr basic_fixed_string_T& erase(const size_type index = 0, const size_type count = npos)
    {
        assert(index <= m_size && "unennhexium::basic_fixed_string::erase: position out of range");
        erase_chars_(index, s_min(count, m_size - index));
        return *this;
    }
    template <typename Position>
    requires (fixed_string_detail::char_position<Position, CharT>)
    constexpr iterator erase(Position position)
    {
        const size_type index = position_index_(position);
        assert(index < m_size && "unennhexium::basic_fixed_string::erase: position out of range");
        erase_chars_(index, size_type{ 1 });
        return begin() + index;
    }
    template <typename First, typename Last>
    requires (fixed_string_detail::char_position<First, CharT> && fixed_string_detail::char_position<Last, CharT>)
    constexpr iterator erase(First first, Last last)
    {
        const size_type index = position_index_(first);
        const size_type last_index = position_index_(last);
        assert(
            index <= m_size && last_index <= m_size && index <= last_index &&
            "unennhexium::basic_fixed_string::erase: invalid range"
        );
        erase_chars_(index, last_index - index);
        return begin() + index;
    }
public:
    constexpr void push_back(const value_type ch)
    {
        assert(m_size < N && "unennhexium::basic_fixed_string::push_back: capacity exceeded");
        m_data[m_size] = ch;
        ++m_size;
        terminate_();
    }
    constexpr void pop_back()
    {
        assert(m_size > 0 && "unennhexium::basic_fixed_string::pop_back: empty string");
        --m_size;
        terminate_();
    }
    constexpr basic_fixed_string_T& append(const size_type count, const value_type ch)
    {
        assert(count <= N - m_size && "unennhexium::basic_fixed_string::append: capacity exceeded");
        s_assign_chars(m_data + m_size, count, ch);
        m_size += count;
        terminate_();
        return *this;
    }
    constexpr basic_fixed_string_T& append(const basic_fixed_string_T& str) { return append(str.view()); }
    constexpr basic_fixed_string_T& append(const basic_fixed_string_T& str, const size_type pos, const size_type count = npos)
    {
        assert(pos <= str.m_size && "unennhexium::basic_fixed_string::append: position out of range");
        return append(str.view().substr(pos, count));
    }
    constexpr basic_fixed_string_T& append(const CharT* s, const size_type count)
    {
        assert(count <= N - m_size && "unennhexium::basic_fixed_string::append: capacity exceeded");
        s_move_chars_right(m_data + m_size, s, count);
        m_size += count;
        terminate_();
        return *this;
    }
    constexpr basic_fixed_string_T& append(const CharT* s) { return append(s, s_length_of(s)); }
    constexpr basic_fixed_string_T& append(const string_view_type sv) { return append(sv.data(), sv.size()); }
    template <std::input_iterator InputIt>
    constexpr basic_fixed_string_T& append(InputIt first, InputIt last)
    {
        const basic_fixed_string_T temp { first, last };
        return append(temp.view());
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, CharT>)
    constexpr basic_fixed_string_T& append_range(Range&& range)
    {
        return append(std::ranges::begin(range), std::ranges::end(range));
    }
public:
    constexpr basic_fixed_string_T& operator+=(const basic_fixed_string_T& str) { return append(str); }
    constexpr basic_fixed_string_T& operator+=(const value_type ch)
    {
        push_back(ch);
        return *this;
    }
    constexpr basic_fixed_string_T& operator+=(const CharT* s) { return append(s); }
    constexpr basic_fixed_string_T& operator+=(const string_view_type sv) { return append(sv); }
public:
    constexpr basic_fixed_string_T& replace(const size_type pos, const size_type count, const basic_fixed_string_T& str)
    {
        return replace(pos, count, str.view());
    }
    constexpr basic_fixed_string_T& replace(const size_type pos, const size_type count, const string_view_type sv)
    {
        const basic_fixed_string_T text { sv };
        return replace_at_(pos, count, text);
    }
    constexpr basic_fixed_string_T& replace(const size_type pos, const size_type count, const basic_fixed_string_T& str, const size_type pos2, const size_type count2 = npos)
    {
        assert(pos2 <= str.m_size && "unennhexium::basic_fixed_string::replace: position out of range");
        return replace(pos, count, str.view().substr(pos2, count2));
    }
    constexpr basic_fixed_string_T& replace(const size_type pos, const size_type count, const CharT* s, const size_type count2)
    {
        return replace(pos, count, string_view_type{ s, count2 });
    }
    constexpr basic_fixed_string_T& replace(const size_type pos, const size_type count, const CharT* s)
    {
        return replace(pos, count, string_view_type{ s });
    }
    constexpr basic_fixed_string_T& replace(const size_type pos, const size_type count, const size_type count2, const value_type ch)
    {
        const basic_fixed_string_T text(count2, ch);
        return replace_at_(pos, count, text);
    }
    template <typename First, typename Last>
    requires (fixed_string_detail::char_position<First, CharT> && fixed_string_detail::char_position<Last, CharT>)
    constexpr basic_fixed_string_T& replace(First first, Last last, const basic_fixed_string_T& str)
    {
        return replace(first, last, str.view());
    }
    template <typename First, typename Last>
    requires (fixed_string_detail::char_position<First, CharT> && fixed_string_detail::char_position<Last, CharT>)
    constexpr basic_fixed_string_T& replace(First first, Last last, const string_view_type sv)
    {
        const basic_fixed_string_T text { sv };
        return replace_range_(first, last, text);
    }
    template <typename First, typename Last>
    requires (fixed_string_detail::char_position<First, CharT> && fixed_string_detail::char_position<Last, CharT>)
    constexpr basic_fixed_string_T& replace(First first, Last last, const CharT* s, const size_type count2)
    {
        return replace(first, last, string_view_type{ s, count2 });
    }
    template <typename First, typename Last>
    requires (fixed_string_detail::char_position<First, CharT> && fixed_string_detail::char_position<Last, CharT>)
    constexpr basic_fixed_string_T& replace(First first, Last last, const CharT* s)
    {
        return replace(first, last, string_view_type{ s });
    }
    template <typename First, typename Last>
    requires (fixed_string_detail::char_position<First, CharT> && fixed_string_detail::char_position<Last, CharT>)
    constexpr basic_fixed_string_T& replace(First first, Last last, const size_type count2, const value_type ch)
    {
        const basic_fixed_string_T text(count2, ch);
        return replace_range_(first, last, text);
    }
    template <typename First, typename Last, std::input_iterator InputIt>
    requires (fixed_string_detail::char_position<First, CharT> && fixed_string_detail::char_position<Last, CharT>)
    constexpr basic_fixed_string_T& replace(First first, Last last, InputIt first2, InputIt last2)
    {
        const basic_fixed_string_T text { first2, last2 };
        return replace_range_(first, last, text);
    }
    template <typename First, typename Last>
    requires (fixed_string_detail::char_position<First, CharT> && fixed_string_detail::char_position<Last, CharT>)
    constexpr basic_fixed_string_T& replace(First first, Last last, std::initializer_list<value_type> values)
    {
        return replace(first, last, values.begin(), values.end());
    }
public:
    constexpr int compare(const string_view_type sv) const noexcept { return view().compare(sv); }
    constexpr int compare(const size_type pos1, const size_type count1, const string_view_type sv) const
    {
        assert(pos1 <= m_size && "unennhexium::basic_fixed_string::compare: position out of range");
        return view().substr(pos1, count1).compare(sv);
    }
    template <typename S>
    requires (std::convertible_to<const S&, string_view_type>)
    constexpr int compare(
        const size_type pos1, const size_type count1,
        const S& t,
        const size_type pos2, const size_type count2 = npos
    ) const
    {
        const string_view_type sv = t;
        assert(pos1 <= m_size && "unennhexium::basic_fixed_string::compare: position out of range");
        assert(pos2 <= sv.size() && "unennhexium::basic_fixed_string::compare: position out of range");
        return view().substr(pos1, count1).compare(sv.substr(pos2, count2));
    }
    constexpr int compare(const basic_fixed_string_T& str) const noexcept { return compare(str.view()); }
    constexpr int compare(const size_type pos1, const size_type count1, const basic_fixed_string_T& str) const
    {
        return compare(pos1, count1, str.view());
    }
    constexpr int compare(
        const size_type pos1, const size_type count1,
        const basic_fixed_string_T& str,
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
    constexpr int compare(const size_type pos1, const size_type count1, const CharT* s, const size_type count2) const
    {
        return compare(pos1, count1, string_view_type{ s, count2 });
    }
public:
    constexpr bool starts_with(const string_view_type sv) const noexcept
    {
        return sv.empty() || (sv.size() <= m_size && traits_type::compare(m_data, sv.data(), sv.size()) == 0);
    }
    constexpr bool starts_with(const value_type ch) const noexcept
    {
        return !empty() && traits_type::eq(m_data[0], ch);
    }
    constexpr bool starts_with(const CharT* s) const { return starts_with(string_view_type{ s }); }
    constexpr bool ends_with(const string_view_type sv) const noexcept
    {
        return sv.empty() || (sv.size() <= m_size && traits_type::compare(m_data + m_size - sv.size(), sv.data(), sv.size()) == 0);
    }
    constexpr bool ends_with(const value_type ch) const noexcept
    {
        return !empty() && traits_type::eq(m_data[m_size - 1], ch);
    }
    constexpr bool ends_with(const CharT* s) const { return ends_with(string_view_type{ s }); }
    constexpr bool contains(const string_view_type sv) const noexcept { return find(sv) != npos; }
    constexpr bool contains(const value_type ch) const noexcept { return find(ch) != npos; }
    constexpr bool contains(const CharT* s) const { return contains(string_view_type{ s }); }
public:
    constexpr basic_fixed_string_T substr(const size_type pos = 0, const size_type count = npos) const
    {
        assert(pos <= m_size && "unennhexium::basic_fixed_string::substr: position out of range");
        return basic_fixed_string_T{ m_data + pos, s_min(count, m_size - pos) };
    }
    constexpr size_type copy(CharT* dest, const size_type count, const size_type pos = 0) const
    {
        assert(pos <= m_size && "unennhexium::basic_fixed_string::copy: position out of range");
        const size_type len = s_min(count, m_size - pos);
        s_copy_chars(dest, m_data + pos, len);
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
    constexpr size_type find(const basic_fixed_string_T& str, const size_type pos = 0) const noexcept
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
    constexpr size_type rfind(const basic_fixed_string_T& str, const size_type pos = npos) const noexcept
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
    constexpr size_type find_first_of(const basic_fixed_string_T& str, const size_type pos = 0) const noexcept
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
    constexpr size_type find_last_of(const basic_fixed_string_T& str, const size_type pos = npos) const noexcept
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
    constexpr size_type find_first_not_of(const basic_fixed_string_T& str, const size_type pos = 0) const noexcept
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
    constexpr size_type find_last_not_of(const basic_fixed_string_T& str, const size_type pos = npos) const noexcept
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
        assert(count <= N && "unennhexium::basic_fixed_string::resize: count exceeds capacity");
        if (count > m_size)
            s_assign_chars(m_data + m_size, count - m_size, CharT{});
        m_size = count;
        terminate_();
    }
    constexpr void resize(const size_type count, const value_type ch)
    {
        assert(count <= N && "unennhexium::basic_fixed_string::resize: count exceeds capacity");
        if (count > m_size)
            s_assign_chars(m_data + m_size, count - m_size, ch);
        m_size = count;
        terminate_();
    }
    template <typename Operation>
    constexpr void resize_and_overwrite(const size_type count, Operation op)
    {
        assert(count <= N && "unennhexium::basic_fixed_string::resize_and_overwrite: count exceeds capacity");
        if (count > m_size)
            s_assign_chars(m_data + m_size, count - m_size, value_type{});
        m_size = count;
        terminate_();
        const size_type written = static_cast<size_type>(op(m_data, count));
        assert(written <= count && "unennhexium::basic_fixed_string::resize_and_overwrite: op returned too large a size");
        m_size = written;
        terminate_();
    }
    constexpr void swap(basic_fixed_string_T& other) noexcept
    {
        if (this == &other)
            return;
        for (size_type i = 0; i <= N; ++i)
            std::swap(m_data[i], other.m_data[i]);
        std::swap(m_size, other.m_size);
    }
public:
    constexpr string_view_type view() const noexcept { return string_view_type{ m_data, m_size }; }
    constexpr operator string_view_type() const noexcept { return view(); }
private:
    constexpr void terminate_() noexcept { m_data[m_size] = CharT{}; }
    static constexpr size_type s_min(const size_type lhs, const size_type rhs) noexcept
    {
        return lhs < rhs ? lhs : rhs;
    }
    static constexpr size_type s_length_of(const_pointer s) noexcept
    {
        size_type count = 0;
        while (!traits_type::eq(s[count], value_type{}))
            ++count;
        return count;
    }
    constexpr size_type position_index_(const_iterator position) const noexcept
    {
        return static_cast<size_type>(position - cbegin());
    }
    constexpr size_type checked_(const size_type index) const
    {
        if (index >= m_size)
            UNENNHEXIUM_THROW(std::out_of_range{ "unennhexium::basic_fixed_string::at: index out of range" });
        return index;
    }
    static constexpr void s_assign_chars(pointer dest, const size_type count, const value_type ch) noexcept
    {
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
    static constexpr void s_move_chars_right(pointer dest, const_pointer src, const size_type count) noexcept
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
    static constexpr void s_move_chars_left(pointer dest, const_pointer src, const size_type count) noexcept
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
    constexpr void erase_chars_(const size_type index, const size_type removed) noexcept
    {
        if (removed == 0)
            return;
        s_move_chars_left(m_data + index, m_data + index + removed, m_size - index - removed);
        m_size -= removed;
        terminate_();
    }
    constexpr basic_fixed_string_T& replace_at_(const size_type pos, const size_type count, const basic_fixed_string_T& text) noexcept
    {
        assert(pos <= m_size && "unennhexium::basic_fixed_string::replace: position out of range");
        assert(text.m_size <= N - (m_size - s_min(count, m_size - pos)) && "unennhexium::basic_fixed_string::replace: capacity exceeded");
        const size_type removed = s_min(count, m_size - pos);
        shift_tail_(pos, removed, text.m_size);
        s_copy_chars(m_data + pos, text.m_data, text.m_size);
        m_size = m_size - removed + text.m_size;
        terminate_();
        return *this;
    }
    constexpr basic_fixed_string_T& replace_range_(const_iterator first, const_iterator last,
        const basic_fixed_string_T& text) noexcept
    {
        const size_type index = position_index_(first);
        const size_type last_index = position_index_(last);
        assert(
            index <= m_size && last_index <= m_size && index <= last_index &&
            "unennhexium::basic_fixed_string::replace: invalid range"
        );
        const size_type removed = last_index - index;
        assert(text.m_size <= N - (m_size - removed) && "unennhexium::basic_fixed_string::replace: capacity exceeded");
        shift_tail_(index, removed, text.m_size);
        s_copy_chars(m_data + index, text.m_data, text.m_size);
        m_size = m_size - removed + text.m_size;
        terminate_();
        return *this;
    }
    constexpr void shift_tail_(const size_type index, const size_type removed, const size_type inserted) noexcept
    {
        const size_type tail = m_size - index - removed;
        if (tail == 0 || removed == inserted)
            return;
        if (inserted >= removed)
            s_move_chars_right(m_data + index + inserted, m_data + index + removed, tail);
        else
            s_move_chars_left(m_data + index + inserted, m_data + index + removed, tail);
    }
    template <std::input_iterator InputIt>
    constexpr void assign_range_(InputIt first, InputIt last)
    {
        for (; first != last; ++first)
        {
            assert(m_size < N && "unennhexium::basic_fixed_string: range exceeds capacity");
            m_data[m_size] = static_cast<value_type>(*first);
            ++m_size;
        }
        terminate_();
    }
};

template <typename CharT, size_t N1, size_t N2, typename Traits>
constexpr bool operator==(
    const basic_fixed_string_T<CharT, N1, Traits>& lhs,
    const basic_fixed_string_T<CharT, N2, Traits>& rhs
) noexcept
{
    return lhs.view() == rhs.view();
}

template <typename CharT, size_t N1, size_t N2, typename Traits>
constexpr std::strong_ordering operator<=>(
    const basic_fixed_string_T<CharT, N1, Traits>& lhs,
    const basic_fixed_string_T<CharT, N2, Traits>& rhs
) noexcept
{
    return fixed_string_detail::ordering_from_compare(lhs.view().compare(rhs.view()));
}

template <typename CharT, size_t N, typename Traits>
constexpr bool operator==(const basic_fixed_string_T<CharT, N, Traits>& lhs, const CharT* rhs) noexcept
{
    return lhs.view() == std::basic_string_view<CharT, Traits>(rhs);
}

template <typename CharT, size_t N, typename Traits>
constexpr bool operator==(const CharT* lhs, const basic_fixed_string_T<CharT, N, Traits>& rhs) noexcept
{
    return std::basic_string_view<CharT, Traits>(lhs) == rhs.view();
}

template <typename CharT, size_t N, typename Traits>
constexpr std::strong_ordering operator<=>(const basic_fixed_string_T<CharT, N, Traits>& lhs, const CharT* rhs) noexcept
{
    return fixed_string_detail::ordering_from_compare(lhs.view().compare(std::basic_string_view<CharT, Traits>(rhs)));
}

template <typename CharT, size_t N, typename Traits>
constexpr std::strong_ordering operator<=>(const CharT* lhs, const basic_fixed_string_T<CharT, N, Traits>& rhs) noexcept
{
    return fixed_string_detail::ordering_from_compare(std::basic_string_view<CharT, Traits>(lhs).compare(rhs.view()));
}

template <typename CharT, size_t N, typename Traits>
constexpr bool operator==(
    const basic_fixed_string_T<CharT, N, Traits>& lhs,
    const std::basic_string_view<CharT, Traits> rhs
) noexcept
{
    return lhs.view() == rhs;
}

template <typename CharT, size_t N, typename Traits>
constexpr bool operator==(
    const std::basic_string_view<CharT, Traits> lhs,
    const basic_fixed_string_T<CharT, N, Traits>& rhs
) noexcept
{
    return lhs == rhs.view();
}

template <typename CharT, size_t N, typename Traits>
constexpr std::strong_ordering operator<=>(
    const basic_fixed_string_T<CharT, N, Traits>& lhs,
    const std::basic_string_view<CharT, Traits> rhs
) noexcept
{
    return fixed_string_detail::ordering_from_compare(lhs.view().compare(rhs));
}

template <typename CharT, size_t N, typename Traits>
constexpr std::strong_ordering operator<=>(
    const std::basic_string_view<CharT, Traits> lhs,
    const basic_fixed_string_T<CharT, N, Traits>& rhs
) noexcept
{
    return fixed_string_detail::ordering_from_compare(lhs.compare(rhs.view()));
}

template <typename CharT, size_t N1, size_t N2, typename Traits>
constexpr basic_fixed_string_T<CharT, N1 + N2, Traits> operator+(
    const basic_fixed_string_T<CharT, N1, Traits>& lhs,
    const basic_fixed_string_T<CharT, N2, Traits>& rhs
)
{
    basic_fixed_string_T<CharT, N1 + N2, Traits> result;
    result.append(lhs.view());
    result.append(rhs.view());
    return result;
}

template <typename CharT, size_t N, typename Traits>
constexpr std::basic_string<CharT, Traits> operator+(const basic_fixed_string_T<CharT, N, Traits>& lhs, const CharT* rhs)
{
    std::basic_string<CharT, Traits> result { lhs.data(), lhs.size() };
    result.append(rhs);
    return result;
}

template <typename CharT, size_t N, typename Traits>
constexpr std::basic_string<CharT, Traits> operator+(const CharT* lhs, const basic_fixed_string_T<CharT, N, Traits>& rhs)
{
    std::basic_string<CharT, Traits> result { lhs };
    result.append(rhs.data(), rhs.size());
    return result;
}

template <typename CharT, size_t N, typename Traits>
constexpr basic_fixed_string_T<CharT, N + 1, Traits> operator+(
    const basic_fixed_string_T<CharT, N, Traits>& lhs,
    const CharT rhs
)
{
    basic_fixed_string_T<CharT, N + 1, Traits> result;
    result.append(lhs.view());
    result.append(1, rhs);
    return result;
}

template <typename CharT, size_t N, typename Traits>
constexpr basic_fixed_string_T<CharT, N + 1, Traits> operator+(
    const CharT lhs,
    const basic_fixed_string_T<CharT, N, Traits>& rhs
)
{
    basic_fixed_string_T<CharT, N + 1, Traits> result;
    result.append(1, lhs);
    result.append(rhs.view());
    return result;
}

template <typename CharT, size_t N, typename Traits>
constexpr void swap(
    basic_fixed_string_T<CharT, N, Traits>& lhs,
    basic_fixed_string_T<CharT, N, Traits>& rhs
) noexcept
{
    lhs.swap(rhs);
}
}

// MARK: aliases
namespace unennhexium
{
template <size_t N> using fixed_string = ::unennhexium_internal::basic_fixed_string_T<char, N>;
template <size_t N> using fixed_wstring = ::unennhexium_internal::basic_fixed_string_T<wchar_t, N>;
template <size_t N> using fixed_u8string = ::unennhexium_internal::basic_fixed_string_T<char8_t, N>;
template <size_t N> using fixed_u16string = ::unennhexium_internal::basic_fixed_string_T<char16_t, N>;
template <size_t N> using fixed_u32string = ::unennhexium_internal::basic_fixed_string_T<char32_t, N>;
}

// MARK: hash
namespace std
{
template <typename CharT, size_t N, typename Traits>
struct hash<::unennhexium_internal::basic_fixed_string_T<CharT, N, Traits>>
{
    size_t operator()(const ::unennhexium_internal::basic_fixed_string_T<CharT, N, Traits>& value) const noexcept
    {
        return std::hash<basic_string_view<CharT, Traits>>{}(value.view());
    }
};
}

#endif
