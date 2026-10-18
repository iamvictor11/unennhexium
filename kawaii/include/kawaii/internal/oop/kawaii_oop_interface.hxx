// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/mpl/kawaii_mpl_type.hxx"
#include <array>
#include <concepts>
#include <memory>
#include <typeinfo>

namespace kawaii_internal::oop
{
// MARK: behavior
template <typename Behavior, typename Function>
struct behavior_trait;
template <typename Behavior, typename Ret, typename Self, typename... Args>
struct behavior_trait<Behavior, Ret(*)(Self&, Args...)>
{
    static constexpr bool is_const = std::is_const_v<Self>;
    using self_pointer = std::conditional_t<is_const, const void*, void*>;
    using function_pointer = Ret(*)(self_pointer, Args...);

    template <typename T>
    static constexpr auto invoker()
    {
        return +[](self_pointer self, Args... args)
        {
            if constexpr (is_const)
                return Behavior::invoker(*static_cast<const T*>(self), static_cast<Args&&>(args)...);
            else
                return Behavior::invoker(*static_cast<T*>(self), static_cast<Args&&>(args)...);
        };
    }
};
using behavior_type = int;
template <typename Behavior>
using behavior_trait_t = behavior_trait<Behavior, decltype(&Behavior::template invoker<behavior_type>)>;
template <typename Behavior>
using behavior_function_pointer = typename behavior_trait_t<Behavior>::function_pointer;
// MARK: vtable
template <typename T, typename... Behaviors>
struct vtable_holder;
template <typename... Behaviors>
class vtable_t final
{
private:
    std::tuple<behavior_function_pointer<Behaviors>...> m_pBehaviorFunctions;
public:
    constexpr explicit vtable_t(behavior_function_pointer<Behaviors>... pointers) noexcept : m_pBehaviorFunctions{ pointers... } {}
public:
    template <typename T>
    static constexpr const vtable_t* pointer() noexcept
    {
        return &vtable_holder<T, Behaviors...>::value;
    }
public:
    template <typename Behavior>
    constexpr auto* get() const noexcept
    {
        constexpr int index = []() constexpr noexcept
        {
            std::array array = { std::is_same_v<Behavior, Behaviors>... };
            for (int i = 0; i < static_cast<int>(array.size()); ++i)
                if (array[i]) return i;
            return -1;
        }();
        static_assert(index >= 0, "behavior not found in vtable");
        return std::get<index>(m_pBehaviorFunctions);
    }
};
template <typename T, typename... Behaviors>
struct vtable_holder final
{
    static constexpr vtable_t<Behaviors...> value { behavior_trait_t<Behaviors>::template invoker<T>()... };
};
// MARK: interface
template <typename... Behaviors>
class interface_t;
template <typename T>
struct is_interface : std::false_type {};
template <typename... Behaviors>
struct is_interface<interface_t<Behaviors...> > : std::true_type {};
template <typename T>
constexpr auto is_interface_v = is_interface<T>::value;
template <typename T>
concept interface_concept = is_interface_v<std::decay_t<T> >;
template <typename... Behaviors>
class interface_t final
{
    static_assert(!mpl::has_duplicates_v<Behaviors...>, "interface_t: duplicate Behaviors are not allowed");
    static_assert(sizeof...(Behaviors) > 0, "interface_t: at least one Behavior is required");
private:
    static constexpr bool s_isConst = (behavior_trait_t<Behaviors>::is_const && ...);
    using vtable_type = vtable_t<Behaviors...>;
private:
    std::conditional_t<s_isConst, const void*, void*> m_pSelf;
    const vtable_type* m_pVtable;
public:
    template <typename T>
    requires (!std::is_const_v<T> && !std::is_array_v<T> && !std::is_function_v<T>)
    constexpr interface_t(T& object) noexcept : m_pSelf{ std::addressof(object) }, m_pVtable{ vtable_type::template pointer<T>() } {}
    template <typename T>
    requires (s_isConst && std::is_const_v<T> && !std::is_array_v<T> && !std::is_function_v<T>)
    constexpr interface_t(T& object) noexcept : m_pSelf{ std::addressof(object) }, m_pVtable{ vtable_type::template pointer<T>() } {}
public:
    template <typename Behavior, typename... Args>
    constexpr decltype(auto) invoke(Args&&... args) const { return m_pVtable->template get<Behavior>()(m_pSelf, static_cast<Args&&>(args)...); }
public:
    template <typename T, typename... M>
    friend constexpr bool is(const interface_t<M...>& object) noexcept;
    template <typename T, interface_concept Interface>
    friend constexpr auto* self(Interface* object) noexcept;
    template <typename T, interface_concept Interface>
    friend constexpr auto& self(Interface&& object);
};
template <typename T, typename... M>
constexpr bool is(const interface_t<M...>& object) noexcept
{
    return object.m_pVtable == interface_t<M...>::vtable_type::template pointer<T>();
}
template <typename T, interface_concept Interface>
constexpr auto* self(Interface* object) noexcept
{
    if constexpr (std::decay_t<Interface>::is_const || std::is_const_v<std::remove_reference_t<Interface> >)
    {
        if (is<T>(*object))
            return static_cast<const T*>(object->m_pSelf);
        return static_cast<const T*>(nullptr);
    }
    else
    {
        if (is<T>(*object))
            return static_cast<T*>(object->m_pSelf);
        return static_cast<T*>(nullptr);
    }
}
template <typename T, interface_concept Interface>
constexpr auto& self(Interface&& object)
{
    if constexpr (std::decay_t<Interface>::is_const || std::is_const_v<std::remove_reference_t<Interface> >)
    {
        if (is<T>(object))
            return *static_cast<const T*>(object.m_pSelf);
    }
    else
    {
        if (is<T>(object))
            return *static_cast<T*>(object.m_pSelf);
    }
    throw std::bad_cast{};
}
}
namespace kawaii::oop
{
template <typename... Behaviors>
using interface = ::kawaii_internal::oop::interface_t<Behaviors...>;
using ::kawaii_internal::oop::is;
using ::kawaii_internal::oop::self;
}
