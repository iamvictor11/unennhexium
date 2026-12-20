// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_REPO_HXX
#define UNENNHEXIUM_UNENNHEXIUM_REPO_HXX
#include "./unennhexium_config.hxx"
#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace unennhexium_internal
{
class repo_T;
template <typename T>
class volume_T;

// MARK: repo_volume_node_T
struct repo_volume_node_T final
{
    repo_volume_node_T* prev { nullptr };
    repo_volume_node_T* next { nullptr };
    void* data { nullptr };
    size_t capacity { 0 };
    size_t size { 0 };
    void (*destroy)(void*, size_t) noexcept { nullptr };
    void (*deallocate)(void*, size_t) noexcept { nullptr };
};

// MARK: repo_T
class repo_T final
{
    template <typename T>
    friend class volume_T;
public:
    using size_type = size_t;
private:
    repo_volume_node_T* m_head { nullptr };
    size_type m_count { 0 };
private:
    void unlink_node_(repo_volume_node_T* node) noexcept
    {
        if (node->prev != nullptr)
            node->prev->next = node->next;
        else
            m_head = node->next;
        if (node->next != nullptr)
            node->next->prev = node->prev;
        --m_count;
    }
    static void s_destroy_node(repo_volume_node_T* node) noexcept
    {
        if (node->destroy != nullptr)
            node->destroy(node->data, node->size);
        if (node->deallocate != nullptr)
            node->deallocate(node->data, node->capacity);
        delete node;
    }
public:
    repo_T() noexcept = default;
    repo_T(const repo_T&) = delete;
    repo_T& operator=(const repo_T&) = delete;
    repo_T(repo_T&& other) noexcept :
        m_head{ other.m_head }, m_count{ other.m_count }
    {
        other.m_head = nullptr;
        other.m_count = 0;
    }
    repo_T& operator=(repo_T&& other) noexcept
    {
        if (this != &other)
        {
            clear();
            m_head = other.m_head;
            m_count = other.m_count;
            other.m_head = nullptr;
            other.m_count = 0;
        }
        return *this;
    }
    ~repo_T() { clear(); }
public:
    template <typename T>
    volume_T<T> acquire(size_type capacity);
    template <typename T>
    void release(volume_T<T>& volume) noexcept;
    void clear() noexcept
    {
        repo_volume_node_T* node = m_head;
        while (node != nullptr)
        {
            repo_volume_node_T* next = node->next;
            s_destroy_node(node);
            node = next;
        }
        m_head = nullptr;
        m_count = 0;
    }
    size_type size() const noexcept { return m_count; }
    bool empty() const noexcept { return m_count == 0; }
};

// MARK: volume_T
template <typename T>
class volume_T final
{
    friend class repo_T;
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
private:
    repo_volume_node_T* m_node { nullptr };
private:
    explicit volume_T(repo_volume_node_T* node) noexcept :
        m_node{ node } {}
    void destroy_to_(const size_type count) noexcept
    {
        while (m_node->size > count)
        {
            --m_node->size;
            std::destroy_at(data() + m_node->size);
        }
    }
public:
    volume_T() noexcept = default;
    volume_T(std::nullptr_t) noexcept {}
    volume_T(const volume_T& other) noexcept = default;
    volume_T& operator=(const volume_T& other) noexcept = default;
    volume_T& operator=(std::nullptr_t) noexcept
    {
        m_node = nullptr;
        return *this;
    }
    volume_T(volume_T&& other) noexcept :
        m_node{ other.m_node }
    {
        other.m_node = nullptr;
    }
    volume_T& operator=(volume_T&& other) noexcept
    {
        if (this != &other)
        {
            m_node = other.m_node;
            other.m_node = nullptr;
        }
        return *this;
    }
    ~volume_T() noexcept = default;
public:
    explicit operator bool() const noexcept { return m_node != nullptr; }
public:
    size_type size() const noexcept { return m_node->size; }
    size_type capacity() const noexcept { return m_node->capacity; }
    size_type max_size() const noexcept { return m_node->capacity; }
    bool empty() const noexcept { return m_node->size == 0; }
    pointer data() noexcept { return static_cast<pointer>(m_node->data); }
    const_pointer data() const noexcept { return static_cast<const_pointer>(m_node->data); }
    reference operator[](const size_type index) noexcept { return data()[index]; }
    const_reference operator[](const size_type index) const noexcept { return data()[index]; }
    reference at(const size_type index)
    {
        if (index >= size())
            UNENNHEXIUM_THROW(std::out_of_range{ "unennhexium::volume::at: index out of range" });
        return data()[index];
    }
    const_reference at(const size_type index) const
    {
        if (index >= size())
            UNENNHEXIUM_THROW(std::out_of_range{ "unennhexium::volume::at: index out of range" });
        return data()[index];
    }
    reference front() noexcept { return data()[0]; }
    const_reference front() const noexcept { return data()[0]; }
    reference back() noexcept { return data()[m_node->size - 1]; }
    const_reference back() const noexcept { return data()[m_node->size - 1]; }
    iterator begin() noexcept { return data(); }
    const_iterator begin() const noexcept { return data(); }
    const_iterator cbegin() const noexcept { return data(); }
    iterator end() noexcept { return data() + m_node->size; }
    const_iterator end() const noexcept { return data() + m_node->size; }
    const_iterator cend() const noexcept { return data() + m_node->size; }
    reverse_iterator rbegin() noexcept { return reverse_iterator{ end() }; }
    const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{ end() }; }
    const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator{ cend() }; }
    reverse_iterator rend() noexcept { return reverse_iterator{ begin() }; }
    const_reverse_iterator rend() const noexcept { return const_reverse_iterator{ begin() }; }
    const_reverse_iterator crend() const noexcept { return const_reverse_iterator{ cbegin() }; }
public:
    void reserve(const size_type new_capacity)
    {
        assert(new_capacity <= capacity() && "unennhexium::volume::reserve: capacity exceeded");
    }
    void shrink_to_fit() noexcept {}
    void resize(const size_type count)
    requires (std::default_initializable<value_type>)
    {
        assert(count <= capacity() && "unennhexium::volume::resize: count exceeds capacity");
        if (count < size())
        {
            destroy_to_(count);
            return;
        }
        while (m_node->size < count)
            emplace_back();
    }
    void resize(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= capacity() && "unennhexium::volume::resize: count exceeds capacity");
        if (count < size())
        {
            destroy_to_(count);
            return;
        }
        while (m_node->size < count)
            emplace_back(value);
    }
public:
    void clear() noexcept { destroy_to_(0); }
public:
    void assign(const size_type count, const_reference value)
    requires (std::copy_constructible<value_type>)
    {
        assert(count <= capacity() && "unennhexium::volume::assign: count exceeds capacity");
        if (count == 0)
        {
            clear();
            return;
        }
        value_type copy { value };
        clear();
        for (size_type index = 0; index < count; ++index)
            emplace_back(copy);
    }
    template <std::input_iterator InputIt>
    void assign(InputIt first, InputIt last)
    {
        clear();
        for (; first != last; ++first)
            emplace_back(*first);
    }
    void assign(std::initializer_list<value_type> values)
    {
        clear();
        for (const value_type& value : values)
            emplace_back(value);
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, value_type>)
    void assign_range(Range&& range)
    {
        clear();
        for (auto&& value : range)
            emplace_back(std::forward<decltype(value)>(value));
    }
    template <typename... Args>
    reference emplace_back(Args&&... args)
    {
        assert(m_node->size < m_node->capacity && "unennhexium::volume::emplace_back: capacity exceeded");
        pointer slot = std::construct_at(data() + m_node->size, std::forward<Args>(args)...);
        ++m_node->size;
        return *slot;
    }
    void push_back(const_reference value) { emplace_back(value); }
    void push_back(value_type&& value) { emplace_back(std::move(value)); }
    void pop_back()
    {
        assert(m_node->size > 0 && "unennhexium::volume::pop_back: empty volume");
        destroy_to_(m_node->size - 1);
    }
    template <typename... Args>
    iterator emplace(const_iterator position, Args&&... args)
    {
        const size_type index = static_cast<size_type>(position - cbegin());
        assert(index <= size() && "unennhexium::volume::emplace: position out of range");
        assert(size() < capacity() && "unennhexium::volume::emplace: capacity exceeded");
        if (index == size())
        {
            emplace_back(std::forward<Args>(args)...);
            return data() + index;
        }
        value_type temporary { std::forward<Args>(args)... };
        const size_type old_size = size();
        emplace_back(std::move(data()[old_size - 1]));
        for (size_type i = old_size - 1; i > index; --i)
            data()[i] = std::move(data()[i - 1]);
        data()[index] = std::move(temporary);
        return data() + index;
    }
    iterator insert(const_iterator position, const_reference value)
    {
        return emplace(position, value);
    }
    iterator insert(const_iterator position, value_type&& value)
    {
        return emplace(position, std::move(value));
    }
    iterator insert(const_iterator position, const size_type count, const_reference value)
    {
        const size_type index = static_cast<size_type>(position - cbegin());
        assert(index <= size() && "unennhexium::volume::insert: position out of range");
        assert(count <= capacity() - size() && "unennhexium::volume::insert: capacity exceeded");
        if (count == 0)
            return data() + index;
        value_type copy { value };
        iterator cursor = begin() + index;
        for (size_type i = 0; i < count; ++i)
            cursor = emplace(cursor, copy) + 1;
        return data() + index;
    }
    template <std::input_iterator InputIt>
    iterator insert(const_iterator position, InputIt first, InputIt last)
    {
        const size_type index = static_cast<size_type>(position - cbegin());
        assert(index <= size() && "unennhexium::volume::insert: position out of range");
        iterator cursor = begin() + index;
        for (; first != last; ++first)
            cursor = emplace(cursor, *first) + 1;
        return data() + index;
    }
    iterator insert(const_iterator position, std::initializer_list<value_type> values)
    {
        return insert(position, values.begin(), values.end());
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, value_type>)
    iterator insert_range(const_iterator position, Range&& range)
    {
        const size_type index = static_cast<size_type>(position - cbegin());
        assert(index <= size() && "unennhexium::volume::insert_range: position out of range");
        iterator cursor = begin() + index;
        for (auto&& value : range)
            cursor = emplace(cursor, std::forward<decltype(value)>(value)) + 1;
        return data() + index;
    }
    template <std::ranges::input_range Range>
    requires (std::convertible_to<std::ranges::range_reference_t<Range>, value_type>)
    void append_range(Range&& range)
    {
        insert_range(cend(), std::forward<Range>(range));
    }
    iterator erase(const_iterator position)
    {
        const size_type index = static_cast<size_type>(position - cbegin());
        assert(index < size() && "unennhexium::volume::erase: position out of range");
        for (size_type i = index; i + 1 < size(); ++i)
            data()[i] = std::move(data()[i + 1]);
        destroy_to_(size() - 1);
        return data() + index;
    }
    iterator erase(const_iterator first, const_iterator last)
    {
        assert(first <= last && "unennhexium::volume::erase: invalid range");
        const size_type index = static_cast<size_type>(first - cbegin());
        const size_type count = static_cast<size_type>(last - first);
        assert(index + count <= size() && "unennhexium::volume::erase: invalid range");
        for (size_type i = index; i + count < size(); ++i)
            data()[i] = std::move(data()[i + count]);
        destroy_to_(size() - count);
        return data() + index;
    }
    void swap(volume_T& other) noexcept
    {
        std::swap(m_node, other.m_node);
    }
public:
    friend bool operator==(const volume_T& lhs, const volume_T& rhs)
    {
        return lhs.size() == rhs.size() && std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }
    friend bool operator==(const volume_T& lhs, std::nullptr_t) noexcept
    {
        return lhs.m_node == nullptr;
    }
    friend bool operator==(std::nullptr_t, const volume_T& rhs) noexcept
    {
        return rhs.m_node == nullptr;
    }
    friend auto operator<=>(const volume_T& lhs, const volume_T& rhs)
    {
        return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }
};

template <typename T>
void swap(volume_T<T>& lhs, volume_T<T>& rhs) noexcept
{
    lhs.swap(rhs);
}

template <typename T>
volume_T<T> repo_T::acquire(const size_type capacity)
{
    static_assert(
        !std::is_const_v<T> && !std::is_reference_v<T>,
        "unennhexium::volume requires a non-const object type"
    );
    static_assert(
        std::destructible<T>,
        "unennhexium::volume requires a destructible element type"
    );
    std::allocator<T> allocator {};
    T* const data = allocator.allocate(capacity);
    repo_volume_node_T* node = nullptr;
UNENNHEXIUM_TRY
    {
        node = new repo_volume_node_T{};
    }
UNENNHEXIUM_CATCH_ALL
    {
        allocator.deallocate(data, capacity);
UNENNHEXIUM_RETHROW;
    }
    node->data = data;
    node->capacity = capacity;
    node->size = 0;
    node->destroy = [](void* const pointer, const size_t count) noexcept
    {
        T* const elements = static_cast<T*>(pointer);
        for (size_t index = count; index > 0; --index)
            std::destroy_at(elements + index - 1);
    };
    node->deallocate = [](void* const pointer, const size_t count) noexcept
    {
        std::allocator<T>{}.deallocate(static_cast<T*>(pointer), count);
    };
    node->prev = nullptr;
    node->next = m_head;
    if (m_head != nullptr)
        m_head->prev = node;
    m_head = node;
    ++m_count;
    return volume_T<T>{ node };
}

template <typename T>
void repo_T::release(volume_T<T>& volume) noexcept
{
    repo_volume_node_T* node = volume.m_node;
    if (node == nullptr)
        return;
    unlink_node_(node);
    s_destroy_node(node);
    volume.m_node = nullptr;
}
}

namespace unennhexium
{
using repo = ::unennhexium_internal::repo_T;
template <typename T>
using volume = ::unennhexium_internal::volume_T<T>;
}

#endif
