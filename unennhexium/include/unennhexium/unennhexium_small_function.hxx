// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_SMALL_FUNCTION_HXX
#define UNENNHEXIUM_UNENNHEXIUM_SMALL_FUNCTION_HXX
#include "./unennhexium_config.hxx"
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#if UNENNHEXIUM_HAS_RTTI
#include <typeinfo>
#endif

namespace unennhexium_internal
{
template <typename Signature, size_t InlineCapacity, size_t Alignment = alignof(std::max_align_t)>
class small_function_T;

namespace small_function_detail
{
template <typename T>
struct is_small_function_t final : std::false_type {};

template <typename Signature, size_t InlineCapacity, size_t Alignment>
struct is_small_function_t<small_function_T<Signature, InlineCapacity, Alignment>> final : std::true_type {};

template <typename T>
inline constexpr bool is_small_function_v = is_small_function_t<T>::value;

template <typename F, typename Ret, size_t InlineCapacity, size_t Alignment, typename... Args>
concept storable_callable =
    (!std::is_same_v<std::remove_cvref_t<F>, small_function_T<Ret(Args...), InlineCapacity, Alignment>>) &&
    (!is_small_function_v<std::remove_cvref_t<F>>) &&
    std::is_object_v<F> &&
    std::is_copy_constructible_v<F> &&
    std::is_nothrow_move_constructible_v<F> &&
    std::is_nothrow_destructible_v<F> &&
    std::is_invocable_r_v<Ret, F&, Args...>;

#if defined(__STDCPP_DEFAULT_NEW_ALIGNMENT__)
inline constexpr size_t default_new_alignment = __STDCPP_DEFAULT_NEW_ALIGNMENT__;
#else
inline constexpr size_t default_new_alignment = alignof(std::max_align_t);
#endif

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

template <typename F, typename... CArgs>
F* allocate_target(CArgs&&... args)
{
    void* memory = nullptr;
    if constexpr (alignof(F) > default_new_alignment)
        memory = ::operator new(sizeof(F), std::align_val_t{ alignof(F) });
    else
        memory = ::operator new(sizeof(F));
UNENNHEXIUM_TRY
    {
        return std::construct_at(static_cast<F*>(memory), std::forward<CArgs>(args)...);
    }
UNENNHEXIUM_CATCH_ALL
    {
        if constexpr (alignof(F) > default_new_alignment)
            ::operator delete(memory, std::align_val_t{ alignof(F) });
        else
            ::operator delete(memory);
UNENNHEXIUM_RETHROW;
    }
}

template <typename F>
void destroy_target(F* object) noexcept
{
    void* memory = object;
    std::destroy_at(object);
    if constexpr (alignof(F) > default_new_alignment)
        ::operator delete(memory, std::align_val_t{ alignof(F) });
    else
        ::operator delete(memory);
}
}

// MARK: small_function_T
template <typename Ret, typename... Args, size_t InlineCapacity, size_t Alignment>
class small_function_T<Ret(Args...), InlineCapacity, Alignment>
{
    static_assert(
        InlineCapacity > 0,
        "unennhexium::small_function: InlineCapacity must be greater than 0"
    );
    static_assert(
        Alignment >= 1,
        "unennhexium::small_function: Alignment must be greater than 0"
    );
    static_assert(
        (Alignment & (Alignment - 1)) == 0,
        "unennhexium::small_function: Alignment must be a power of two"
    );
public:
    using signature_type = Ret(Args...);
private:
    struct storage_T final
    {
        alignas(Alignment) std::byte bytes[InlineCapacity]{};
        void* heap { nullptr };
    };
    using invoke_function = Ret (*)(storage_T&, Args&&...);
    using copy_function = void (*)(storage_T&, const storage_T&);
    using move_function = void (*)(storage_T&, storage_T&) noexcept;
    using destroy_function = void (*)(storage_T&) noexcept;
    using object_function = void* (*)(storage_T&) noexcept;
    using const_object_function = const void* (*)(const storage_T&) noexcept;
    struct ops_T final
    {
        invoke_function invoke;
        invoke_function invokeConst;
        copy_function copy;
        move_function move;
        destroy_function destroy;
        object_function object;
        const_object_function constObject;
#if UNENNHEXIUM_HAS_RTTI
        const std::type_info* typeInfo;
#else
        const void* typeId;
#endif
        bool nothrow;
    };
    template <typename F>
    struct model_T final
    {
        static constexpr bool s_inline = (sizeof(F) <= InlineCapacity) && (alignof(F) <= Alignment);
        static F* pointer(storage_T& storage) noexcept
        {
            if constexpr (s_inline)
                return small_function_detail::object_at<F>(storage.bytes);
            else
                return static_cast<F*>(storage.heap);
        }
        static const F* const_pointer(const storage_T& storage) noexcept
        {
            if constexpr (s_inline)
                return small_function_detail::const_object_at<F>(storage.bytes);
            else
                return static_cast<const F*>(storage.heap);
        }
        static Ret invoke(storage_T& storage, Args&&... args)
        {
            if constexpr (std::is_void_v<Ret>)
                std::invoke(*pointer(storage), std::forward<Args>(args)...);
            else
                return std::invoke(*pointer(storage), std::forward<Args>(args)...);
        }
        static Ret invoke_const(storage_T& storage, Args&&... args)
        {
            if constexpr (std::is_invocable_r_v<Ret, const F&, Args...>)
            {
                if constexpr (std::is_void_v<Ret>)
                    std::invoke(*const_pointer(storage), std::forward<Args>(args)...);
                else
                    return std::invoke(*const_pointer(storage), std::forward<Args>(args)...);
            }
            else
            {
                return invoke(storage, std::forward<Args>(args)...);
            }
        }
        static void copy(storage_T& destination, const storage_T& source)
        {
            if constexpr (s_inline)
                std::construct_at(
                    small_function_detail::storage_as<F>(destination.bytes),
                    *const_pointer(source)
                );
            else
                destination.heap = small_function_detail::allocate_target<F>(*const_pointer(source));
        }
        static void move(storage_T& destination, storage_T& source) noexcept
        {
            if constexpr (s_inline)
            {
                std::construct_at(
                    small_function_detail::storage_as<F>(destination.bytes),
                    std::move(*pointer(source))
                );
                std::destroy_at(pointer(source));
            }
            else
            {
                destination.heap = source.heap;
                source.heap = nullptr;
            }
        }
        static void destroy(storage_T& storage) noexcept
        {
            if constexpr (s_inline)
                std::destroy_at(pointer(storage));
            else
                small_function_detail::destroy_target<F>(static_cast<F*>(storage.heap));
        }
        static void* object(storage_T& storage) noexcept { return pointer(storage); }
        static const void* const_object(const storage_T& storage) noexcept { return const_pointer(storage); }
    };
    template <typename F>
    inline static constexpr ops_T s_ops {
        &model_T<F>::invoke,
        &model_T<F>::invoke_const,
        &model_T<F>::copy,
        &model_T<F>::move,
        &model_T<F>::destroy,
        &model_T<F>::object,
        &model_T<F>::const_object,
#if UNENNHEXIUM_HAS_RTTI
        &typeid(F),
#else
        &::unennhexium_internal::type_token<F>,
#endif
        std::is_nothrow_invocable_r_v<Ret, F&, Args...>
    };
private:
    mutable storage_T m_storage {};
    const ops_T* m_ops { nullptr };
public:
    constexpr small_function_T() noexcept = default;
    constexpr small_function_T(std::nullptr_t) noexcept {}
    constexpr small_function_T(const small_function_T& other) : m_ops{ other.m_ops }
    {
        if (m_ops != nullptr)
            m_ops->copy(m_storage, other.m_storage);
    }
    constexpr small_function_T(small_function_T&& other) noexcept : m_ops{ other.m_ops }
    {
        if (m_ops != nullptr)
        {
            m_ops->move(m_storage, other.m_storage);
            other.m_ops = nullptr;
        }
    }
    template <typename F>
    requires (
        (!std::is_same_v<std::remove_cvref_t<F>, small_function_T>) &&
        small_function_detail::storable_callable<std::decay_t<F>, Ret, InlineCapacity, Alignment, Args...>
    )
    constexpr small_function_T(F&& function)
    {
        emplace_<std::decay_t<F>>(std::forward<F>(function));
    }
    template <typename T, typename... CArgs>
    requires (
        (!std::is_same_v<std::remove_cvref_t<T>, small_function_T>) &&
        small_function_detail::storable_callable<T, Ret, InlineCapacity, Alignment, Args...> &&
        std::constructible_from<T, CArgs...>
    )
    explicit constexpr small_function_T(std::in_place_type_t<T>, CArgs&&... args)
    {
        emplace_<T>(std::forward<CArgs>(args)...);
    }
    template <typename T, typename U, typename... CArgs>
    requires (
        (!std::is_same_v<std::remove_cvref_t<T>, small_function_T>) &&
        small_function_detail::storable_callable<T, Ret, InlineCapacity, Alignment, Args...> &&
        std::constructible_from<T, std::initializer_list<U>&, CArgs...>
    )
    explicit constexpr small_function_T(std::in_place_type_t<T>, std::initializer_list<U> values, CArgs&&... args)
    {
        emplace_<T>(values, std::forward<CArgs>(args)...);
    }
    constexpr ~small_function_T()
    {
        reset();
    }
public:
    constexpr small_function_T& operator=(const small_function_T& other)
    {
        if (this != &other)
        {
            small_function_T temporary { other };
            swap(temporary);
        }
        return *this;
    }
    constexpr small_function_T& operator=(small_function_T&& other) noexcept
    {
        if (this != &other)
        {
            reset();
            m_ops = other.m_ops;
            if (m_ops != nullptr)
            {
                m_ops->move(m_storage, other.m_storage);
                other.m_ops = nullptr;
            }
        }
        return *this;
    }
    constexpr small_function_T& operator=(std::nullptr_t) noexcept
    {
        reset();
        return *this;
    }
    template <typename F>
    requires (
        (!std::is_same_v<std::remove_cvref_t<F>, small_function_T>) &&
        small_function_detail::storable_callable<std::decay_t<F>, Ret, InlineCapacity, Alignment, Args...>
    )
    constexpr small_function_T& operator=(F&& function)
    {
        small_function_T temporary { std::forward<F>(function) };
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
            UNENNHEXIUM_THROW(std::bad_function_call{});
        return m_ops->invoke(m_storage, std::forward<Args>(args)...);
    }
    Ret operator()(Args... args) const
    {
        if (m_ops == nullptr)
            UNENNHEXIUM_THROW(std::bad_function_call{});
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
    constexpr void swap(small_function_T& other) noexcept
    {
        if (this == &other)
            return;
        small_function_T temporary { std::move(other) };
        other = std::move(*this);
        *this = std::move(temporary);
    }
public:
#if UNENNHEXIUM_HAS_RTTI
    const std::type_info& target_type() const noexcept
    {
        return m_ops != nullptr ? *m_ops->typeInfo : typeid(void);
    }
#endif
    template <typename T>
    bool target_is() const noexcept
    {
        using target_object_type = std::remove_cv_t<T>;
        if (m_ops == nullptr)
            return false;
#if UNENNHEXIUM_HAS_RTTI
        return typeid(target_object_type) == *m_ops->typeInfo;
#else
        return &::unennhexium_internal::type_token<target_object_type> == m_ops->typeId;
#endif
    }
    template <typename T>
    requires (std::is_object_v<T>)
    T* target() noexcept
    {
        using target_object_type = std::remove_cv_t<T>;
        if (!target_is<target_object_type>())
            return nullptr;
        return static_cast<target_object_type*>(m_ops->object(m_storage));
    }
    template <typename T>
    requires (std::is_object_v<T>)
    const T* target() const noexcept
    {
        using target_object_type = std::remove_cv_t<T>;
        if (!target_is<target_object_type>())
            return nullptr;
        return static_cast<const target_object_type*>(m_ops->constObject(m_storage));
    }
private:
    template <typename F, typename... CArgs>
    constexpr void emplace_(CArgs&&... args)
    {
        static_assert(
            !small_function_detail::is_small_function_v<std::remove_cvref_t<F>>,
            "unennhexium::small_function: a small_function cannot be stored as a target"
        );
        static_assert(
            std::is_object_v<F>,
            "unennhexium::small_function: callable object must be an object type"
        );
        static_assert(
            std::is_copy_constructible_v<F>,
            "unennhexium::small_function: callable object must be copy constructible"
        );
        static_assert(
            std::is_nothrow_move_constructible_v<F>,
            "unennhexium::small_function: callable object must be nothrow move constructible"
        );
        static_assert(
            std::is_nothrow_destructible_v<F>,
            "unennhexium::small_function: callable object must be nothrow destructible"
        );
        static_assert(
            std::is_invocable_r_v<Ret, F&, Args...>,
            "unennhexium::small_function: callable object does not match the signature"
        );

        assert(m_ops == nullptr && "unennhexium::small_function::emplace_: a target is already stored");

        if constexpr (model_T<F>::s_inline)
            std::construct_at(
                small_function_detail::storage_as<F>(m_storage.bytes),
                std::forward<CArgs>(args)...
            );
        else
            m_storage.heap = small_function_detail::allocate_target<F>(std::forward<CArgs>(args)...);
        m_ops = &s_ops<F>;
    }
};
template <typename Signature, size_t InlineCapacity, size_t Alignment>
constexpr bool operator==(
    const small_function_T<Signature, InlineCapacity, Alignment>& function,
    std::nullptr_t
) noexcept
{
    return !static_cast<bool>(function);
}

template <typename Signature, size_t InlineCapacity, size_t Alignment>
constexpr bool operator==(
    std::nullptr_t,
    const small_function_T<Signature, InlineCapacity, Alignment>& function
) noexcept
{
    return !static_cast<bool>(function);
}

template <typename Signature, size_t InlineCapacity, size_t Alignment>
constexpr bool operator!=(
    const small_function_T<Signature, InlineCapacity, Alignment>& function,
    std::nullptr_t
) noexcept
{
    return static_cast<bool>(function);
}

template <typename Signature, size_t InlineCapacity, size_t Alignment>
constexpr bool operator!=(
    std::nullptr_t,
    const small_function_T<Signature, InlineCapacity, Alignment>& function
) noexcept
{
    return static_cast<bool>(function);
}

// MARK: swap
template <typename Signature, size_t InlineCapacity, size_t Alignment>
constexpr void swap(
    small_function_T<Signature, InlineCapacity, Alignment>& lhs,
    small_function_T<Signature, InlineCapacity, Alignment>& rhs
) noexcept
{
    lhs.swap(rhs);
}
}

namespace unennhexium
{
template <typename Signature, size_t InlineCapacity, size_t Alignment = alignof(std::max_align_t)>
using small_function = ::unennhexium_internal::small_function_T<Signature, InlineCapacity, Alignment>;
}


#endif
