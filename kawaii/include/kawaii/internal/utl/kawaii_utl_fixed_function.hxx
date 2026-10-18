// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>
#include <initializer_list>
#include <type_traits>
#include <new>
#include <utility>
#include <functional>

namespace kawaii_internal::utl
{
template <size_t Size, typename Signature>
class fixed_function_t;

template <size_t Size, typename Ret, typename... Args>
class fixed_function_t<Size, Ret(Args...)>
{
    static_assert(Size > 0, "fixed_function_t<Size>: Size must be > 0");
private:
    alignas(alignof(std::max_align_t)) mutable std::byte m_storage[Size];
    using invoke_fn  = Ret(*)(std::byte*, Args...);
    using destroy_fn = void(*)(std::byte*);
    using move_fn    = void(*)(std::byte*, std::byte*);
private:
    invoke_fn  m_invokeFn   = nullptr;
    destroy_fn m_destroyFn  = nullptr;
    move_fn    m_moveFn     = nullptr;
private:
    template <typename T>
    static T* s_as(std::byte* p) noexcept
    {
        return std::launder(reinterpret_cast<T*>(p));
    }
    template <typename T, typename... CArgs>
    void emplace_impl_(CArgs&&... args)
    {
        static_assert(sizeof(T) <= Size, "callable object size > fixed_function_t<Size>!");
        static_assert(alignof(T) <= alignof(std::max_align_t), "callable object align > alignof(std::max_align_t)!");
        static_assert(std::is_nothrow_move_constructible_v<T>, "fixed_function_t requires callables to be nothrow move constructible");

        ::new (static_cast<void*>(m_storage)) T(std::forward<CArgs>(args)...);

        m_invokeFn = [](std::byte* p, Args... args) -> Ret
        {
            return std::invoke(*s_as<T>(p), std::forward<Args>(args)...);
        };
        m_destroyFn = [](std::byte* p) noexcept
        {
            s_as<T>(p)->~T();
        };
        m_moveFn = [](std::byte* dst, std::byte* src) noexcept
        {
            ::new (static_cast<void*>(dst)) T(std::move(*s_as<T>(src)));
        };
    }
public:
    fixed_function_t() noexcept = default;
    fixed_function_t(std::nullptr_t) noexcept : fixed_function_t() {}
    template <
        typename Fn,
        typename DecayFn = std::decay_t<Fn>,
        typename = std::enable_if_t<
            !std::is_same_v<DecayFn, fixed_function_t> &&
            !std::is_same_v<DecayFn, std::nullptr_t> &&
            std::is_invocable_r_v<Ret, DecayFn&, Args...>
        >
    >
    fixed_function_t(Fn&& fn)
    {
        emplace_impl_<DecayFn>(std::forward<Fn>(fn));
    }
    template <typename T, typename... CArgs, typename = std::enable_if_t<std::is_invocable_r_v<Ret, T&, Args...> > >
    explicit fixed_function_t(std::in_place_type_t<T>, CArgs&&... args)
    {
        emplace_impl_<T>(std::forward<CArgs>(args)...);
    }
    template <typename T, typename U, typename... CArgs, typename = std::enable_if_t<std::is_invocable_r_v<Ret, T&, Args...> > >
    explicit fixed_function_t(std::in_place_type_t<T>, std::initializer_list<U> il, CArgs&&... args)
    {
        emplace_impl_<T>(il, std::forward<CArgs>(args)...);
    }
    fixed_function_t(const fixed_function_t&) = delete;
    fixed_function_t& operator=(const fixed_function_t&) = delete;
    fixed_function_t(fixed_function_t&& other) noexcept : m_invokeFn(other.m_invokeFn), m_destroyFn(other.m_destroyFn), m_moveFn(other.m_moveFn)
    {
        if (other.m_invokeFn)
        {
            m_moveFn(m_storage, other.m_storage);
            other.m_destroyFn(other.m_storage);
            other.m_invokeFn  = nullptr;
            other.m_destroyFn = nullptr;
            other.m_moveFn    = nullptr;
        }
    }
    fixed_function_t& operator=(fixed_function_t&& other) noexcept
    {
        if (this != &other)
        {
            reset();
            m_invokeFn  = other.m_invokeFn;
            m_destroyFn = other.m_destroyFn;
            m_moveFn    = other.m_moveFn;
            if (other.m_invokeFn)
            {
                m_moveFn(m_storage, other.m_storage);
                other.m_destroyFn(other.m_storage);
                other.m_invokeFn  = nullptr;
                other.m_destroyFn = nullptr;
                other.m_moveFn    = nullptr;
            }
        }
        return *this;
    }
    fixed_function_t& operator=(std::nullptr_t) noexcept
    {
        reset();
        return *this;
    }
    template <
        typename Fn,
        typename DecayFn = std::decay_t<Fn>,
        typename = std::enable_if_t<
            !std::is_same_v<DecayFn, fixed_function_t> &&
            !std::is_same_v<DecayFn, std::nullptr_t> &&
            std::is_invocable_r_v<Ret, DecayFn&, Args...>
        >
    >
    fixed_function_t& operator=(Fn&& fn)
    {
        reset();
        emplace_impl_<DecayFn>(std::forward<Fn>(fn));
        return *this;
    }
    ~fixed_function_t() { reset(); }
public:
    explicit operator bool() const noexcept { return m_invokeFn != nullptr; }
    Ret operator()(Args... args) const
    {
        if (!m_invokeFn) throw std::bad_function_call();
        return m_invokeFn(m_storage, std::forward<Args>(args)...);
    }
public:
    void swap(fixed_function_t& other) noexcept
    {
        if (this == &other) return;
        fixed_function_t tmp(std::move(other));
        other = std::move(*this);
        *this = std::move(tmp);
    }
    void reset() noexcept
    {
        if (m_destroyFn)
        {
            m_destroyFn(m_storage);
            m_invokeFn  = nullptr;
            m_destroyFn = nullptr;
            m_moveFn    = nullptr;
        }
    }
};

template <size_t Size, typename Signature>
void swap(fixed_function_t<Size, Signature>& a, fixed_function_t<Size, Signature>& b) noexcept
{
    a.swap(b);
}
template <size_t Size, typename Signature>
bool operator==(const fixed_function_t<Size, Signature>& fn, std::nullptr_t) noexcept
{
    return !static_cast<bool>(fn);
}
template <size_t Size, typename Signature>
bool operator==(std::nullptr_t, const fixed_function_t<Size, Signature>& fn) noexcept
{
    return !static_cast<bool>(fn);
}
template <size_t Size, typename Signature>
bool operator!=(const fixed_function_t<Size, Signature>& fn, std::nullptr_t) noexcept
{
    return static_cast<bool>(fn);
}
template <size_t Size, typename Signature>
bool operator!=(std::nullptr_t, const fixed_function_t<Size, Signature>& fn) noexcept
{
    return static_cast<bool>(fn);
}
}

namespace kawaii::utl
{
template <size_t Size, typename Signature>
using fixed_function = ::kawaii_internal::utl::fixed_function_t<Size, Signature>;
}
