// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <atomic>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>
#include <cassert>

namespace kawaii_internal::utl
{
template <typename T>
class intrusive_ptr_t;

class ref_counter_t
{
private:
    mutable std::size_t m_count { 0 };
public:
    ref_counter_t() noexcept = default;
    ref_counter_t(const ref_counter_t&) noexcept : m_count{ 0 } {}
    ref_counter_t& operator=(const ref_counter_t&) noexcept { return *this; }
    virtual ~ref_counter_t() = default;
public:
    std::size_t use_count() const noexcept { return m_count; }
public:
    friend void intrusive_ptr_add_ref(const ref_counter_t* p) noexcept
    {
        ++p->m_count;
    }
    friend void intrusive_ptr_release(const ref_counter_t* p) noexcept
    {
        if (--p->m_count == 0)
            delete const_cast<ref_counter_t*>(p);
    }
};
class atomic_ref_counter_t
{
private:
    mutable std::atomic<std::size_t> m_count { 0 };
public:
    atomic_ref_counter_t() noexcept = default;
    atomic_ref_counter_t(const atomic_ref_counter_t&) noexcept : m_count{ 0 } {}
    atomic_ref_counter_t&
    operator=(const atomic_ref_counter_t&) noexcept { return *this; }
    virtual ~atomic_ref_counter_t() = default;
public:
    std::size_t use_count() const noexcept
    {
        return m_count.load(std::memory_order_relaxed);
    }
public:
    friend void intrusive_ptr_add_ref(const atomic_ref_counter_t* p) noexcept
    {
        p->m_count.fetch_add(1, std::memory_order_relaxed);
    }
    friend void intrusive_ptr_release(const atomic_ref_counter_t* p) noexcept
    {
        if (p->m_count.fetch_sub(1, std::memory_order_acq_rel) == 1)
            delete const_cast<atomic_ref_counter_t*>(p);
    }
};

class enable_intrusive_from_this_tag {};
template <typename T>
inline constexpr bool is_intrusive_enabled_v = std::is_base_of_v<enable_intrusive_from_this_tag, std::remove_cv_t<T>>;
template <typename T>
class intrusive_ptr_t final
{
    static_assert(is_intrusive_enabled_v<T>, "intrusive_ptr<T>: T must inherit from enable_intrusive_from_this!");
    template <typename U>
    friend class intrusive_ptr_t;
private:
    T* m_ptr = nullptr;
public:
    intrusive_ptr_t() noexcept = default;
    intrusive_ptr_t(std::nullptr_t) noexcept {}
    explicit intrusive_ptr_t(T* p, bool add_ref = true) noexcept : m_ptr(p)
    {
        if (m_ptr && add_ref)
            intrusive_ptr_add_ref(m_ptr);
    }
    intrusive_ptr_t(const intrusive_ptr_t& other) noexcept : m_ptr(other.m_ptr)
    {
        if (m_ptr) intrusive_ptr_add_ref(m_ptr);
    }
    intrusive_ptr_t(intrusive_ptr_t&& other) noexcept : m_ptr(other.m_ptr)
    {
        other.m_ptr = nullptr;
    }
    template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*> > >
    intrusive_ptr_t(const intrusive_ptr_t<U>& other) noexcept : m_ptr(other.m_ptr)
    {
        if (m_ptr) intrusive_ptr_add_ref(m_ptr);
    }
    template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*> > >
    intrusive_ptr_t(intrusive_ptr_t<U>&& other) noexcept : m_ptr(other.m_ptr)
    {
        other.m_ptr = nullptr;
    }
    ~intrusive_ptr_t()
    {
        if (m_ptr) intrusive_ptr_release(m_ptr);
    }
public:
    intrusive_ptr_t& operator=(const intrusive_ptr_t& other) noexcept
    {
        intrusive_ptr_t(other).swap(*this);
        return *this;
    }
    intrusive_ptr_t& operator=(intrusive_ptr_t&& other) noexcept
    {
        intrusive_ptr_t(std::move(other)).swap(*this);
        return *this;
    }
    template <typename U, typename = std::enable_if_t<!std::is_same_v<U, T> && std::is_convertible_v<U*, T*> > >
    intrusive_ptr_t& operator=(const intrusive_ptr_t<U>& other) noexcept
    {
        intrusive_ptr_t(other).swap(*this);
        return *this;
    }
    template <typename U, typename = std::enable_if_t<!std::is_same_v<U, T> && std::is_convertible_v<U*, T*> > >
    intrusive_ptr_t& operator=(intrusive_ptr_t<U>&& other) noexcept
    {
        intrusive_ptr_t(std::move(other)).swap(*this);
        return *this;
    }
    intrusive_ptr_t& operator=(std::nullptr_t) noexcept
    {
        intrusive_ptr_t().swap(*this);
        return *this;
    }
public:
    T* get() const noexcept { return m_ptr; }
    T& operator*() const noexcept { return *m_ptr; }
    T* operator->() const noexcept { return m_ptr; }
    explicit operator bool() const noexcept { return m_ptr != nullptr; }
public:
    void reset() noexcept { intrusive_ptr_t().swap(*this); }
    void reset(T* p, bool add_ref = true) noexcept
    {
        intrusive_ptr_t(p, add_ref).swap(*this);
    }
public:
    T* detach() noexcept
    {
        T* tmp = m_ptr;
        m_ptr   = nullptr;
        return tmp;
    }
public:
    void swap(intrusive_ptr_t& other) noexcept
    {
        std::swap(m_ptr, other.m_ptr);
    }
};

template <typename T, typename U>
bool operator==(const intrusive_ptr_t<T>& a, const intrusive_ptr_t<U>& b) noexcept
{ return static_cast<const void*>(a.get()) == static_cast<const void*>(b.get()); }
template <typename T>
bool operator==(const intrusive_ptr_t<T>& a, std::nullptr_t) noexcept
{ return a.get() == nullptr; }
template <typename T>
bool operator==(std::nullptr_t, const intrusive_ptr_t<T>& a) noexcept
{ return a.get() == nullptr; }
template <typename T, typename U>
bool operator!=(const intrusive_ptr_t<T>& a, const intrusive_ptr_t<U>& b) noexcept
{ return !(a == b); }
template <typename T>
bool operator!=(const intrusive_ptr_t<T>& a, std::nullptr_t) noexcept
{ return a.get() != nullptr; }
template <typename T>
bool operator!=(std::nullptr_t, const intrusive_ptr_t<T>& a) noexcept
{ return a.get() != nullptr; }

template <typename T>
void swap(intrusive_ptr_t<T>& a, intrusive_ptr_t<T>& b) noexcept { a.swap(b); }

template <typename T, typename... Args>
intrusive_ptr_t<T> make_intrusive(Args&&... args)
{
    return intrusive_ptr_t<T>{ new T{ std::forward<Args>(args)... }, true };
}

template <typename Derived, typename Counter = ref_counter_t>
class enable_intrusive_from_this_t : public Counter, public enable_intrusive_from_this_tag
{
public:
    intrusive_ptr_t<Derived> intrusive_from_this() noexcept
    {
        return intrusive_ptr_t<Derived>(static_cast<Derived*>(this));
    }
    intrusive_ptr_t<const Derived> intrusive_from_this() const noexcept
    {
        return intrusive_ptr_t<const Derived>(static_cast<const Derived*>(this));
    }
};
}

namespace kawaii::utl
{
using ref_counter = ::kawaii_internal::utl::ref_counter_t;
using atomic_ref_counter = ::kawaii_internal::utl::atomic_ref_counter_t;
template <typename T>
using intrusive_ptr = ::kawaii_internal::utl::intrusive_ptr_t<T>;
template <typename Derived, typename Counter = ::kawaii_internal::utl::ref_counter_t>
using enable_intrusive_from_this = ::kawaii_internal::utl::enable_intrusive_from_this_t<Derived, Counter>;

using ::kawaii_internal::utl::make_intrusive;
using ::kawaii_internal::utl::swap;
}

namespace std
{
template <typename T>
struct hash<kawaii_internal::utl::intrusive_ptr_t<T> >
{
    std::size_t operator()(const kawaii_internal::utl::intrusive_ptr_t<T>& p) const noexcept
    {
        return std::hash<T*>{}(p.get());
    }
};
}
