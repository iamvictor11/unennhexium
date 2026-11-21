// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_FIXED_FUNCTION_HXX
#define KAWAII_UTL_KAWAII_UTL_FIXED_FUNCTION_HXX
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
template <typename Signature, std::size_t Capacity, std::size_t Alignment = alignof(std::max_align_t)>
class fixed_function_T;

// MARK: fixed_function_type_id_T
class fixed_function_type_id_T final
{
private:
    const void* m_tag { nullptr };
public:
    constexpr fixed_function_type_id_T() noexcept = default;
    constexpr explicit fixed_function_type_id_T(const void* tag) noexcept : m_tag{ tag } {}
public:
    constexpr const void* tag() const noexcept { return m_tag; }
    constexpr bool valid() const noexcept { return m_tag != nullptr; }
    friend constexpr bool operator==(const fixed_function_type_id_T lhs, const fixed_function_type_id_T rhs) noexcept
    {
        return lhs.m_tag == rhs.m_tag;
    }
    friend constexpr bool operator!=(const fixed_function_type_id_T lhs, const fixed_function_type_id_T rhs) noexcept
    {
        return lhs.m_tag != rhs.m_tag;
    }
};
// MARK: detail
namespace fixed_function_detail
{
template <typename T>
struct type_tag_T final
{
    inline static constexpr char token = 0;
    static constexpr const void* get() noexcept { return static_cast<const void*>(&token); }
};

template <typename T>
struct is_fixed_function_t final : std::false_type {};

template <typename Signature, std::size_t Capacity, std::size_t Alignment>
struct is_fixed_function_t<fixed_function_T<Signature, Capacity, Alignment> > final : std::true_type {};

template <typename T>
inline constexpr bool is_fixed_function_v = is_fixed_function_t<T>::value;

template <typename F, typename Ret, std::size_t Capacity, std::size_t Alignment, typename... Args>
concept storable_callable =
    (!std::is_same_v<std::remove_cvref_t<F>, fixed_function_T<Ret(Args...), Capacity, Alignment> >) &&
    (!is_fixed_function_v<std::remove_cvref_t<F> >) &&
    std::is_object_v<F> &&
    std::is_copy_constructible_v<F> &&
    std::is_nothrow_move_constructible_v<F> &&
    std::is_nothrow_destructible_v<F> &&
    std::is_invocable_r_v<Ret, F&, Args...> &&
    (sizeof(F) <= Capacity) &&
    (alignof(F) <= Alignment);

template <typename T>
T* storage_as(std::byte* storage) noexcept
{
    return reinterpret_cast<T*>(storage);
}

template <typename T>
T* object_at(std::byte* storage) noexcept
{
    return std::launder(reinterpret_cast<T*>(storage));
}

template <typename T>
const T* const_object_at(const std::byte* storage) noexcept
{
    return std::launder(reinterpret_cast<const T*>(storage));
}
}

// MARK: fixed_function_T
template <typename Ret, typename... Args, std::size_t Capacity, std::size_t Alignment>
class fixed_function_T<Ret(Args...), Capacity, Alignment>
{
    static_assert(Capacity > 0, "fixed_function: Capacity must be greater than 0");
    static_assert(Alignment >= 1, "fixed_function: Alignment must be greater than 0");
    static_assert((Alignment & (Alignment - 1)) == 0, "fixed_function: Alignment must be a power of two");
public:
    using signature_type = Ret(Args...);
private:
    using invoke_function = Ret (*)(std::byte*, Args&&...);
    using copy_function = void (*)(std::byte*, const std::byte*);
    using move_function = void (*)(std::byte*, std::byte*) noexcept;
    using destroy_function = void (*)(std::byte*) noexcept;
    struct ops_T final
    {
        invoke_function invoke;
        invoke_function invokeConst;
        copy_function copy;
        move_function move;
        destroy_function destroy;
        const void* tag;
        bool nothrow;
    };
    template <typename F>
    struct model_T final
    {
        static Ret invoke(std::byte* storage, Args&&... args)
        {
            if constexpr (std::is_void_v<Ret>)
                std::invoke(*fixed_function_detail::object_at<F>(storage), std::forward<Args>(args)...);
            else
                return std::invoke(*fixed_function_detail::object_at<F>(storage), std::forward<Args>(args)...);
        }
        static Ret invoke_const(std::byte* storage, Args&&... args)
        {
            if constexpr (std::is_invocable_r_v<Ret, const F&, Args...>)
            {
                if constexpr (std::is_void_v<Ret>)
                    std::invoke(*fixed_function_detail::const_object_at<F>(storage), std::forward<Args>(args)...);
                else
                    return std::invoke(*fixed_function_detail::const_object_at<F>(storage), std::forward<Args>(args)...);
            }
            else
            {
                return invoke(storage, std::forward<Args>(args)...);
            }
        }
        static void copy(std::byte* destination, const std::byte* source)
        {
            std::construct_at(
                fixed_function_detail::storage_as<F>(destination),
                *fixed_function_detail::const_object_at<F>(source)
            );
        }
        static void move(std::byte* destination, std::byte* source) noexcept
        {
            std::construct_at(
                fixed_function_detail::storage_as<F>(destination),
                std::move(*fixed_function_detail::object_at<F>(source))
            );
        }
        static void destroy(std::byte* storage) noexcept
        {
            std::destroy_at(fixed_function_detail::object_at<F>(storage));
        }
    };
    template <typename F>
    inline static constexpr ops_T s_ops{
        &model_T<F>::invoke,
        &model_T<F>::invoke_const,
        &model_T<F>::copy,
        &model_T<F>::move,
        &model_T<F>::destroy,
        fixed_function_detail::type_tag_T<F>::get(),
        std::is_nothrow_invocable_r_v<Ret, F&, Args...>
    };
private:
    alignas(Alignment) mutable std::byte m_storage[Capacity]{};
    const ops_T* m_ops { nullptr };
public:
    constexpr fixed_function_T() noexcept = default;
    constexpr fixed_function_T(std::nullptr_t) noexcept {}
    constexpr fixed_function_T(const fixed_function_T& other) : m_ops{ other.m_ops }
    {
        if (m_ops != nullptr)
            m_ops->copy(m_storage, other.m_storage);
    }
    constexpr fixed_function_T(fixed_function_T&& other) noexcept : m_ops{ other.m_ops }
    {
        if (m_ops != nullptr)
        {
            m_ops->move(m_storage, other.m_storage);
            m_ops->destroy(other.m_storage);
            other.m_ops = nullptr;
        }
    }
    template <typename F>
    requires (
        (!std::is_same_v<std::remove_cvref_t<F>, fixed_function_T>) &&
        fixed_function_detail::storable_callable<std::decay_t<F>, Ret, Capacity, Alignment, Args...>
    )
    constexpr fixed_function_T(F&& function)
    {
        emplace_<std::decay_t<F> >(std::forward<F>(function));
    }
    template <typename T, typename... CArgs>
    requires (
        (!std::is_same_v<std::remove_cvref_t<T>, fixed_function_T>) &&
        fixed_function_detail::storable_callable<T, Ret, Capacity, Alignment, Args...> &&
        std::constructible_from<T, CArgs...>
    )
    explicit fixed_function_T(std::in_place_type_t<T>, CArgs&&... args)
    {
        emplace_<T>(std::forward<CArgs>(args)...);
    }
    template <typename T, typename U, typename... CArgs>
    requires (
        (!std::is_same_v<std::remove_cvref_t<T>, fixed_function_T>) &&
        fixed_function_detail::storable_callable<T, Ret, Capacity, Alignment, Args...> &&
        std::constructible_from<T, std::initializer_list<U>&, CArgs...>
    )
    explicit fixed_function_T(std::in_place_type_t<T>, std::initializer_list<U> values, CArgs&&... args)
    {
        emplace_<T>(values, std::forward<CArgs>(args)...);
    }
    constexpr ~fixed_function_T()
    {
        reset();
    }
public:
    constexpr fixed_function_T& operator=(const fixed_function_T& other)
    {
        if (this != &other)
        {
            fixed_function_T temporary{ other };
            swap(temporary);
        }
        return *this;
    }
    constexpr fixed_function_T& operator=(fixed_function_T&& other) noexcept
    {
        if (this != &other)
        {
            reset();
            m_ops = other.m_ops;
            if (m_ops != nullptr)
            {
                m_ops->move(m_storage, other.m_storage);
                m_ops->destroy(other.m_storage);
                other.m_ops = nullptr;
            }
        }
        return *this;
    }
    constexpr fixed_function_T& operator=(std::nullptr_t) noexcept
    {
        reset();
        return *this;
    }
    template <typename F>
    requires (
        (!std::is_same_v<std::remove_cvref_t<F>, fixed_function_T>) &&
        fixed_function_detail::storable_callable<std::decay_t<F>, Ret, Capacity, Alignment, Args...>
    )
    constexpr fixed_function_T& operator=(F&& function)
    {
        fixed_function_T temporary{ std::forward<F>(function) };
        swap(temporary);
        return *this;
    }
public:
    constexpr explicit operator bool() const noexcept
    {
        return m_ops != nullptr;
    }
    Ret operator()(Args... args)
    {
        if (m_ops == nullptr)
            throw std::bad_function_call();
        return m_ops->invoke(m_storage, std::forward<Args>(args)...);
    }
    Ret operator()(Args... args) const
    {
        if (m_ops == nullptr)
            throw std::bad_function_call();
        return m_ops->invokeConst(m_storage, std::forward<Args>(args)...);
    }
    constexpr bool is_nothrow_invocable() const noexcept
    {
        return m_ops != nullptr && m_ops->nothrow;
    }
public:
    constexpr void reset() noexcept
    {
        if (m_ops != nullptr)
        {
            m_ops->destroy(m_storage);
            m_ops = nullptr;
        }
    }
    constexpr void swap(fixed_function_T& other) noexcept
    {
        if (this == &other)
            return;
        fixed_function_T temporary{ std::move(other) };
        other = std::move(*this);
        *this = std::move(temporary);
    }
public:
    constexpr fixed_function_type_id_T target_type() const noexcept
    {
        return fixed_function_type_id_T{ m_ops != nullptr ? m_ops->tag : nullptr };
    }
    template <typename T>
    requires (std::is_object_v<T>)
    constexpr T* target() noexcept
    {
        using target_object_type = std::remove_cv_t<T>;
        if (m_ops == nullptr || m_ops->tag != fixed_function_detail::type_tag_T<target_object_type>::get())
            return nullptr;
        return fixed_function_detail::object_at<target_object_type>(m_storage);
    }
    template <typename T>
    requires (std::is_object_v<T>)
    constexpr const T* target() const noexcept
    {
        using target_object_type = std::remove_cv_t<T>;
        if (m_ops == nullptr || m_ops->tag != fixed_function_detail::type_tag_T<target_object_type>::get())
            return nullptr;
        return fixed_function_detail::const_object_at<target_object_type>(m_storage);
    }
private:
    template <typename F, typename... CArgs>
    void emplace_(CArgs&&... args)
    {
        static_assert(!fixed_function_detail::is_fixed_function_v<std::remove_cvref_t<F> >, "fixed_function: a fixed_function cannot be stored as a target");
        static_assert(std::is_object_v<F>, "fixed_function: callable object must be an object type");
        static_assert(std::is_copy_constructible_v<F>, "fixed_function: callable object must be copy constructible");
        static_assert(std::is_nothrow_move_constructible_v<F>, "fixed_function: callable object must be nothrow move constructible");
        static_assert(std::is_nothrow_destructible_v<F>, "fixed_function: callable object must be nothrow destructible");
        static_assert(sizeof(F) <= Capacity, "fixed_function: callable object is larger than Capacity");
        static_assert(alignof(F) <= Alignment, "fixed_function: callable object alignment exceeds Alignment");
        static_assert(std::is_invocable_r_v<Ret, F&, Args...>, "fixed_function: callable object does not match the signature");

        assert(m_ops == nullptr && "fixed_function::emplace_: a target is already stored");

        std::construct_at(fixed_function_detail::storage_as<F>(m_storage), std::forward<CArgs>(args)...);
        m_ops = &s_ops<F>;
    }
};
template <typename Signature, std::size_t Capacity, std::size_t Alignment>
constexpr bool operator==(const fixed_function_T<Signature, Capacity, Alignment>& function, std::nullptr_t) noexcept
{
    return !static_cast<bool>(function);
}

template <typename Signature, std::size_t Capacity, std::size_t Alignment>
constexpr bool operator==(std::nullptr_t, const fixed_function_T<Signature, Capacity, Alignment>& function) noexcept
{
    return !static_cast<bool>(function);
}

template <typename Signature, std::size_t Capacity, std::size_t Alignment>
constexpr bool operator!=(const fixed_function_T<Signature, Capacity, Alignment>& function, std::nullptr_t) noexcept
{
    return static_cast<bool>(function);
}

template <typename Signature, std::size_t Capacity, std::size_t Alignment>
constexpr bool operator!=(std::nullptr_t, const fixed_function_T<Signature, Capacity, Alignment>& function) noexcept
{
    return static_cast<bool>(function);
}

// MARK: swap
template <typename Signature, std::size_t Capacity, std::size_t Alignment>
constexpr void swap(
    fixed_function_T<Signature, Capacity, Alignment>& lhs,
    fixed_function_T<Signature, Capacity, Alignment>& rhs
) noexcept
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <std::size_t Capacity, typename Signature, std::size_t Alignment = alignof(std::max_align_t)>
using fixed_function = ::kawaii_internal::utl::fixed_function_T<Signature, Capacity, Alignment>;
using fixed_function_type_id = ::kawaii_internal::utl::fixed_function_type_id_T;
}

#endif
