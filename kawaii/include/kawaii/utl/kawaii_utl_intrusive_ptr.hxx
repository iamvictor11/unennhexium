// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <atomic>
#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
template <typename T>
class intrusive_ptr_t;

// MARK: intrusive_ref_counter_t
class intrusive_ref_counter_t
{
private:
    mutable size_t m_intrusiveCount{ 0 };
public:
    constexpr intrusive_ref_counter_t() noexcept = default;
    constexpr intrusive_ref_counter_t(const intrusive_ref_counter_t&) noexcept : m_intrusiveCount{ 0 } {}
    constexpr intrusive_ref_counter_t& operator=(const intrusive_ref_counter_t&) noexcept { return *this; }
    virtual ~intrusive_ref_counter_t() = default;
public:
    constexpr auto intrusive_use_count() const noexcept -> size_t { return m_intrusiveCount; }
    constexpr void intrusive_add_ref() const noexcept { ++m_intrusiveCount; }
    constexpr bool intrusive_release() const noexcept { return --m_intrusiveCount == 0; }
};
// MARK: atomic_intrusive_ref_counter_t
class atomic_intrusive_ref_counter_t
{
private:
    mutable std::atomic<size_t> m_intrusiveCount{ 0 };
public:
    atomic_intrusive_ref_counter_t() noexcept = default;
    atomic_intrusive_ref_counter_t(const atomic_intrusive_ref_counter_t&) noexcept : m_intrusiveCount{ 0 } {}
    atomic_intrusive_ref_counter_t& operator=(const atomic_intrusive_ref_counter_t&) noexcept { return *this; }
    virtual ~atomic_intrusive_ref_counter_t() = default;
public:
    auto intrusive_use_count() const noexcept -> size_t { return m_intrusiveCount.load(std::memory_order_relaxed); }
    void intrusive_add_ref() const noexcept { m_intrusiveCount.fetch_add(1, std::memory_order_relaxed); }
    bool intrusive_release() const noexcept
    {
        return m_intrusiveCount.fetch_sub(1, std::memory_order_acq_rel) == 1;
    }
};

// MARK: enable_intrusive_from_this_tag
class enable_intrusive_from_this_tag {};
template <typename T>
inline constexpr bool is_intrusive_enabled_v = std::is_base_of_v<enable_intrusive_from_this_tag, std::remove_cv_t<T> >;

// MARK: intrusive_ptr_t
template <typename T>
class intrusive_ptr_t final
{
    static_assert(is_intrusive_enabled_v<T>, "intrusive_ptr_t: T must inherit from enable_intrusive_from_this");
public:
    using element_type = T;
private:
    T* m_ptr{ nullptr };
public:
    constexpr intrusive_ptr_t() noexcept = default;
    constexpr intrusive_ptr_t(std::nullptr_t) noexcept {}
    explicit intrusive_ptr_t(T* p) noexcept : m_ptr{ p }
    {
        if (m_ptr != nullptr)
            intrusive_ptr_add_ref(m_ptr);
    }
    explicit intrusive_ptr_t(T* p, bool add_ref) noexcept : m_ptr{ p }
    {
        if (m_ptr != nullptr && add_ref)
            intrusive_ptr_add_ref(m_ptr);
    }
    constexpr intrusive_ptr_t(const intrusive_ptr_t& other) noexcept : m_ptr{ other.m_ptr }
    {
        if (m_ptr != nullptr)
            intrusive_ptr_add_ref(m_ptr);
    }
    constexpr intrusive_ptr_t(intrusive_ptr_t&& other) noexcept : m_ptr{ other.m_ptr }
    {
        other.m_ptr = nullptr;
    }
    template <typename U>
    requires (std::is_convertible_v<U*, T*>)
    constexpr intrusive_ptr_t(const intrusive_ptr_t<U>& other) noexcept : m_ptr{ other.get() }
    {
        if (m_ptr != nullptr)
            intrusive_ptr_add_ref(m_ptr);
    }
    template <typename U>
    requires (std::is_convertible_v<U*, T*>)
    constexpr intrusive_ptr_t(intrusive_ptr_t<U>&& other) noexcept : m_ptr{ other.detach() } {}
    template <typename U>
    requires (std::is_convertible_v<U*, T*>)
    explicit intrusive_ptr_t(std::unique_ptr<U>&& other) noexcept : m_ptr{ other.release() }
    {
        if (m_ptr != nullptr)
            intrusive_ptr_add_ref(m_ptr);
    }
    constexpr ~intrusive_ptr_t()
    {
        if (m_ptr != nullptr)
            intrusive_ptr_release(m_ptr);
    }
public:
    intrusive_ptr_t& operator=(const intrusive_ptr_t& other) noexcept
    {
        intrusive_ptr_t{ other }.swap(*this);
        return *this;
    }
    intrusive_ptr_t& operator=(intrusive_ptr_t&& other) noexcept
    {
        intrusive_ptr_t{ std::move(other) }.swap(*this);
        return *this;
    }
    template <typename U>
    requires (std::is_convertible_v<U*, T*>)
    intrusive_ptr_t& operator=(const intrusive_ptr_t<U>& other) noexcept
    {
        intrusive_ptr_t{ other }.swap(*this);
        return *this;
    }
    template <typename U>
    requires (std::is_convertible_v<U*, T*>)
    intrusive_ptr_t& operator=(intrusive_ptr_t<U>&& other) noexcept
    {
        intrusive_ptr_t{ std::move(other) }.swap(*this);
        return *this;
    }
    constexpr intrusive_ptr_t& operator=(std::nullptr_t) noexcept
    {
        intrusive_ptr_t{}.swap(*this);
        return *this;
    }
    template <typename U>
    requires (std::is_convertible_v<U*, T*>)
    intrusive_ptr_t& operator=(std::unique_ptr<U>&& other) noexcept
    {
        intrusive_ptr_t{ std::move(other) }.swap(*this);
        return *this;
    }
public:
    constexpr T* get() const noexcept { return m_ptr; }
    constexpr explicit operator bool() const noexcept { return m_ptr != nullptr; }
    constexpr T& operator*() const noexcept { return *m_ptr; }
    constexpr T* operator->() const noexcept { return m_ptr; }
    constexpr long use_count() const noexcept
    {
        if (m_ptr == nullptr)
            return 0;
        return static_cast<long>(intrusive_ptr_use_count(m_ptr));
    }
    constexpr bool unique() const noexcept { return use_count() == 1; }
public:
    constexpr void reset() noexcept
    {
        intrusive_ptr_t{}.swap(*this);
    }
    void reset(T* p, bool add_ref = true) noexcept
    {
        intrusive_ptr_t{ p, add_ref }.swap(*this);
    }
    constexpr void swap(intrusive_ptr_t& other) noexcept
    {
        T* temporary = m_ptr;
        m_ptr = other.m_ptr;
        other.m_ptr = temporary;
    }
public:
    constexpr T* detach() noexcept
    {
        T* temporary = m_ptr;
        m_ptr = nullptr;
        return temporary;
    }
public:
    template <typename U>
    constexpr bool owner_before(const intrusive_ptr_t<U>& other) const noexcept
    {
        return std::less<const void*>{}(m_ptr, other.get());
    }
};

// MARK: comparison
template <typename T, typename U>
constexpr bool operator==(const intrusive_ptr_t<T>& lhs, const intrusive_ptr_t<U>& rhs) noexcept
{
    return static_cast<const void*>(lhs.get()) == static_cast<const void*>(rhs.get());
}
template <typename T, typename U>
constexpr bool operator!=(const intrusive_ptr_t<T>& lhs, const intrusive_ptr_t<U>& rhs) noexcept
{
    return !(lhs == rhs);
}
template <typename T, typename U>
constexpr bool operator<(const intrusive_ptr_t<T>& lhs, const intrusive_ptr_t<U>& rhs) noexcept
{
    return std::less<const void*>{}(lhs.get(), rhs.get());
}
template <typename T, typename U>
constexpr bool operator<=(const intrusive_ptr_t<T>& lhs, const intrusive_ptr_t<U>& rhs) noexcept
{
    return !std::less<const void*>{}(rhs.get(), lhs.get());
}
template <typename T, typename U>
constexpr bool operator>(const intrusive_ptr_t<T>& lhs, const intrusive_ptr_t<U>& rhs) noexcept
{
    return std::less<const void*>{}(rhs.get(), lhs.get());
}
template <typename T, typename U>
constexpr bool operator>=(const intrusive_ptr_t<T>& lhs, const intrusive_ptr_t<U>& rhs) noexcept
{
    return !std::less<const void*>{}(lhs.get(), rhs.get());
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator==(const intrusive_ptr_t<T>& lhs, U* rhs) noexcept
{
    return static_cast<const void*>(lhs.get()) == static_cast<const void*>(rhs);
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator==(U* lhs, const intrusive_ptr_t<T>& rhs) noexcept
{
    return static_cast<const void*>(lhs) == static_cast<const void*>(rhs.get());
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator!=(const intrusive_ptr_t<T>& lhs, U* rhs) noexcept
{
    return !(lhs == rhs);
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator!=(U* lhs, const intrusive_ptr_t<T>& rhs) noexcept
{
    return !(lhs == rhs);
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator<(const intrusive_ptr_t<T>& lhs, U* rhs) noexcept
{
    return std::less<const void*>{}(lhs.get(), rhs);
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator<(U* lhs, const intrusive_ptr_t<T>& rhs) noexcept
{
    return std::less<const void*>{}(lhs, rhs.get());
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator<=(const intrusive_ptr_t<T>& lhs, U* rhs) noexcept
{
    return !std::less<const void*>{}(rhs, lhs.get());
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator<=(U* lhs, const intrusive_ptr_t<T>& rhs) noexcept
{
    return !std::less<const void*>{}(rhs.get(), lhs);
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator>(const intrusive_ptr_t<T>& lhs, U* rhs) noexcept
{
    return std::less<const void*>{}(rhs, lhs.get());
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator>(U* lhs, const intrusive_ptr_t<T>& rhs) noexcept
{
    return std::less<const void*>{}(rhs.get(), lhs);
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator>=(const intrusive_ptr_t<T>& lhs, U* rhs) noexcept
{
    return !std::less<const void*>{}(lhs.get(), rhs);
}
template <typename T, typename U>
requires (std::is_convertible_v<U*, T*>)
constexpr bool operator>=(U* lhs, const intrusive_ptr_t<T>& rhs) noexcept
{
    return !std::less<const void*>{}(lhs, rhs.get());
}
template <typename T>
constexpr bool operator==(const intrusive_ptr_t<T>& lhs, std::nullptr_t) noexcept
{
    return lhs.get() == nullptr;
}
template <typename T>
constexpr bool operator==(std::nullptr_t, const intrusive_ptr_t<T>& rhs) noexcept
{
    return rhs.get() == nullptr;
}
template <typename T>
constexpr bool operator!=(const intrusive_ptr_t<T>& lhs, std::nullptr_t) noexcept
{
    return lhs.get() != nullptr;
}
template <typename T>
constexpr bool operator!=(std::nullptr_t, const intrusive_ptr_t<T>& rhs) noexcept
{
    return rhs.get() != nullptr;
}
template <typename T>
constexpr bool operator<(const intrusive_ptr_t<T>& lhs, std::nullptr_t) noexcept
{
    return std::less<const void*>{}(lhs.get(), nullptr);
}
template <typename T>
constexpr bool operator<(std::nullptr_t, const intrusive_ptr_t<T>& rhs) noexcept
{
    return std::less<const void*>{}(nullptr, rhs.get());
}
template <typename T>
constexpr bool operator<=(const intrusive_ptr_t<T>& lhs, std::nullptr_t) noexcept
{
    return !std::less<const void*>{}(nullptr, lhs.get());
}
template <typename T>
constexpr bool operator<=(std::nullptr_t, const intrusive_ptr_t<T>& rhs) noexcept
{
    return !std::less<const void*>{}(rhs.get(), nullptr);
}
template <typename T>
constexpr bool operator>(const intrusive_ptr_t<T>& lhs, std::nullptr_t) noexcept
{
    return std::less<const void*>{}(nullptr, lhs.get());
}
template <typename T>
constexpr bool operator>(std::nullptr_t, const intrusive_ptr_t<T>& rhs) noexcept
{
    return std::less<const void*>{}(rhs.get(), nullptr);
}
template <typename T>
constexpr bool operator>=(const intrusive_ptr_t<T>& lhs, std::nullptr_t) noexcept
{
    return !std::less<const void*>{}(lhs.get(), nullptr);
}
template <typename T>
constexpr bool operator>=(std::nullptr_t, const intrusive_ptr_t<T>& rhs) noexcept
{
    return !std::less<const void*>{}(nullptr, rhs.get());
}

// MARK: cast
template <typename T, typename U>
intrusive_ptr_t<T> static_pointer_cast(const intrusive_ptr_t<U>& other) noexcept
{
    return intrusive_ptr_t<T>{ static_cast<T*>(other.get()) };
}
template <typename T, typename U>
intrusive_ptr_t<T> dynamic_pointer_cast(const intrusive_ptr_t<U>& other) noexcept
{
    T* converted = dynamic_cast<T*>(other.get());
    if (converted == nullptr)
        return intrusive_ptr_t<T>{};
    return intrusive_ptr_t<T>{ converted };
}
template <typename T, typename U>
intrusive_ptr_t<T> const_pointer_cast(const intrusive_ptr_t<U>& other) noexcept
{
    return intrusive_ptr_t<T>{ const_cast<T*>(other.get()) };
}
template <typename T, typename U>
intrusive_ptr_t<T> reinterpret_pointer_cast(const intrusive_ptr_t<U>& other) noexcept
{
    return intrusive_ptr_t<T>{ reinterpret_cast<T*>(other.get()) };
}

// MARK: make_intrusive
template <typename T, typename... Args>
intrusive_ptr_t<T> make_intrusive(Args&&... args)
{
    return intrusive_ptr_t<T>{ new T{ std::forward<Args>(args)... } };
}

// MARK: swap
template <typename T>
constexpr void swap(intrusive_ptr_t<T>& lhs, intrusive_ptr_t<T>& rhs) noexcept
{
    lhs.swap(rhs);
}

// MARK: enable_intrusive_from_this_t
template <typename Derived, typename Counter = intrusive_ref_counter_t>
class enable_intrusive_from_this_t : public Counter, public enable_intrusive_from_this_tag
{
public:
    auto intrusive_from_this() noexcept
    {
        return intrusive_ptr_t<Derived>{ static_cast<Derived*>(this) };
    }
    auto intrusive_from_this() const noexcept
    {
        return intrusive_ptr_t<const Derived>{ static_cast<const Derived*>(this) };
    }
private:
    friend auto intrusive_ptr_use_count(const enable_intrusive_from_this_t* p) noexcept -> size_t
    {
        return p->intrusive_use_count();
    }
    friend void intrusive_ptr_add_ref(const enable_intrusive_from_this_t* p) noexcept
    {
        p->intrusive_add_ref();
    }
    friend void intrusive_ptr_release(const enable_intrusive_from_this_t* p) noexcept
    {
        if (p->intrusive_release())
            delete static_cast<const Derived*>(p);
    }
};
}
namespace kawaii::utl
{
using intrusive_ref_counter = ::kawaii_internal::utl::intrusive_ref_counter_t;
using atomic_intrusive_ref_counter = ::kawaii_internal::utl::atomic_intrusive_ref_counter_t;
template <typename T>
using intrusive_ptr = ::kawaii_internal::utl::intrusive_ptr_t<T>;
template <typename Derived, typename Counter = ::kawaii_internal::utl::intrusive_ref_counter_t>
using enable_intrusive_from_this = ::kawaii_internal::utl::enable_intrusive_from_this_t<Derived, Counter>;
using ::kawaii_internal::utl::make_intrusive;
using ::kawaii_internal::utl::static_pointer_cast;
using ::kawaii_internal::utl::dynamic_pointer_cast;
using ::kawaii_internal::utl::const_pointer_cast;
using ::kawaii_internal::utl::reinterpret_pointer_cast;
using ::kawaii_internal::utl::swap;
}

// MARK: hash
namespace std
{
template <typename T>
struct hash<::kawaii_internal::utl::intrusive_ptr_t<T> >
{
    size_t operator()(const ::kawaii_internal::utl::intrusive_ptr_t<T>& pointer) const noexcept
    {
        return std::hash<T*>{}(pointer.get());
    }
};
}
