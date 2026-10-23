// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>
#include <functional>
#include <type_traits>

namespace kawaii_internal::utl
{
template <typename T>
class safe_ptr_t;

// MARK: safe_object_t
template <typename T>
class safe_object_t
{
    friend class safe_ptr_t<T>;
private:
    safe_ptr_t<T>* m_safePtrHead{ nullptr };
public:
    constexpr safe_object_t() noexcept = default;
    constexpr safe_object_t(const safe_object_t&) noexcept : m_safePtrHead{ nullptr } {}
    constexpr safe_object_t& operator=(const safe_object_t&) noexcept { return *this; }
    constexpr ~safe_object_t() { safe_object_clear_references_(); }
public:
    constexpr bool safe_object_is_unreferenced() const noexcept { return m_safePtrHead == nullptr; }
    constexpr bool safe_object_has_unique_reference() const noexcept;
protected:
    constexpr void safe_object_clear_references_() noexcept;
};

// MARK: safe_ptr_t
template <typename T>
class safe_ptr_t final
{
    static_assert(std::is_base_of_v<safe_object_t<T>, T>, "safe_ptr_t: T must derive from safe_object_t<T>");
    static_assert(requires (safe_object_t<T>* base) { static_cast<T*>(base); }, "safe_ptr_t: T must publicly and non-virtually derive from safe_object_t<T>");
    friend class safe_object_t<T>;
public:
    using element_type = T;
private:
    T* m_object{ nullptr };
    safe_ptr_t* m_next{ nullptr };
public:
    constexpr safe_ptr_t() noexcept = default;
    constexpr safe_ptr_t(std::nullptr_t) noexcept {}
    explicit constexpr safe_ptr_t(T* object) noexcept { reset_to_(object); }
    constexpr safe_ptr_t(const safe_ptr_t& other) noexcept { reset_to_(other.m_object); }
    constexpr safe_ptr_t(safe_ptr_t&& other) noexcept
    {
        reset_to_(other.m_object);
        other.reset();
    }
    constexpr ~safe_ptr_t() { unlink_(); }
public:
    constexpr safe_ptr_t& operator=(const safe_ptr_t& other) noexcept
    {
        reset_to_(other.m_object);
        return *this;
    }
    constexpr safe_ptr_t& operator=(safe_ptr_t&& other) noexcept
    {
        if (this != &other)
        {
            reset_to_(other.m_object);
            other.reset();
        }
        return *this;
    }
    constexpr safe_ptr_t& operator=(std::nullptr_t) noexcept
    {
        reset();
        return *this;
    }
    constexpr safe_ptr_t& operator=(T* object) noexcept
    {
        reset_to_(object);
        return *this;
    }
public:
    constexpr T* get() const noexcept { return m_object; }
    constexpr operator T*() const noexcept { return get(); }
    constexpr explicit operator bool() const noexcept { return m_object != nullptr; }
    constexpr T& operator*() const noexcept { return *get(); }
    constexpr T* operator->() const noexcept { return get(); }
public:
    friend constexpr bool operator<(const safe_ptr_t& a, const safe_ptr_t& b) noexcept { return std::less<T*>{}(a.get(), b.get()); }
    friend constexpr bool operator<=(const safe_ptr_t& a, const safe_ptr_t& b) noexcept { return !(b < a); }
    friend constexpr bool operator>(const safe_ptr_t& a, const safe_ptr_t& b) noexcept { return b < a; }
    friend constexpr bool operator>=(const safe_ptr_t& a, const safe_ptr_t& b) noexcept { return !(a < b); }
public:
    constexpr bool empty() const noexcept { return m_object == nullptr; }
    constexpr bool unique() const noexcept
    {
        return m_object == nullptr || (m_object->m_safePtrHead == this && m_next == nullptr);
    }
    constexpr long use_count() const noexcept
    {
        long count = 0;
        const safe_ptr_t* node = m_object != nullptr ? m_object->m_safePtrHead : nullptr;
        while (node != nullptr)
        {
            ++count;
            node = node->m_next;
        }
        return count;
    }
public:
    constexpr void reset() noexcept { reset_to_(nullptr); }
    constexpr void reset(T* object) noexcept { reset_to_(object); }
    constexpr void swap(safe_ptr_t& other) noexcept
    {
        T* object = m_object;
        reset_to_(other.m_object);
        other.reset_to_(object);
    }
private:
    constexpr void reset_to_(T* object) noexcept
    {
        if (m_object == object)
            return;
        unlink_();
        if (object == nullptr)
            return;
        m_object = object;
        m_next = object->m_safePtrHead;
        object->m_safePtrHead = this;
    }
    constexpr void unlink_() noexcept
    {
        if (m_object == nullptr)
            return;
        safe_ptr_t** slot = &m_object->m_safePtrHead;
        while (*slot != nullptr)
        {
            if (*slot == this)
            {
                *slot = m_next;
                break;
            }
            slot = &(*slot)->m_next;
        }
        m_object = nullptr;
        m_next = nullptr;
    }
};

// MARK: safe_object_t
template <typename T>
constexpr bool safe_object_t<T>::safe_object_has_unique_reference() const noexcept
{
    return m_safePtrHead != nullptr && m_safePtrHead->m_next == nullptr;
}

template <typename T>
constexpr void safe_object_t<T>::safe_object_clear_references_() noexcept
{
    safe_ptr_t<T>* node = m_safePtrHead;
    m_safePtrHead = nullptr;
    while (node != nullptr)
    {
        safe_ptr_t<T>* next = node->m_next;
        node->m_next = nullptr;
        node->m_object = nullptr;
        node = next;
    }
}

// MARK: swap
template <typename T>
constexpr void swap(safe_ptr_t<T>& lhs, safe_ptr_t<T>& rhs) noexcept
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
using ::kawaii_internal::utl::safe_object_t;
using ::kawaii_internal::utl::safe_ptr_t;
template <typename T>
using safe_object = ::kawaii_internal::utl::safe_object_t<T>;
template <typename T>
using safe_ptr = ::kawaii_internal::utl::safe_ptr_t<T>;
using ::kawaii_internal::utl::swap;
}
