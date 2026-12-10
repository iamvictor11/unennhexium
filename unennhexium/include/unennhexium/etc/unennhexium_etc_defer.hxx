// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_DEFER_HXX
#define UNENNHEXIUM_ETC_UNENNHEXIUM_ETC_DEFER_HXX
#include <cstddef>
#include <type_traits>
#include <utility>

namespace unennhexium_internal_defer
{
// MARK: is_noarg_noret_action
template <typename T, typename = void>
struct is_noarg_noret_action final : std::false_type {};
template <typename T>
struct is_noarg_noret_action<T, std::enable_if_t<std::is_void_v<decltype(std::declval<T>()())>>> final : std::true_type {};
template <typename T>
inline constexpr bool is_noarg_noret_action_v = is_noarg_noret_action<T>::value;
// MARK: is_nothrow_action
template <typename T, bool = is_noarg_noret_action_v<T>>
struct is_nothrow_action final : std::false_type {};
template <typename T>
struct is_nothrow_action<T, true> final : std::integral_constant<bool, noexcept((std::declval<T>())())> {};
template <typename T>
inline constexpr bool is_nothrow_action_v = is_nothrow_action<T>::value;
// MARK: is_storable_action
template <typename T>
struct is_storable_action final : std::integral_constant<bool, std::is_convertible_v<T&&, typename std::decay_t<T>&&> && std::is_move_constructible_v<typename std::decay_t<T>>> {};
template <typename T>
inline constexpr bool is_storable_action_v = is_storable_action<T>::value;
// MARK: defer_guard_T
template <typename Function>
class defer_guard_T final
{
    using action_type = std::decay_t<Function>;
    static_assert(is_noarg_noret_action_v<action_type&>, "unennhexium::defer::Function need no arg and no ret function!");
private:
    bool m_execute;
    action_type m_action;
public:
    defer_guard_T() = delete;
    defer_guard_T(const defer_guard_T&) = delete;
    defer_guard_T& operator=(const defer_guard_T&) = delete;
    defer_guard_T(defer_guard_T&& other) noexcept(std::is_nothrow_move_constructible_v<action_type>) :
        m_execute{ other.m_execute }, m_action{ std::move(other.m_action) }
    {
        other.dismiss();
    }
    defer_guard_T& operator=(defer_guard_T&&) = delete;
    ~defer_guard_T() noexcept(is_nothrow_action_v<action_type&> && std::is_nothrow_destructible_v<action_type>)
    {
        if (should())
            m_action();
    }
public:
    explicit defer_guard_T(action_type&& action) noexcept(std::is_nothrow_move_constructible_v<action_type>) :
        m_execute{ true }, m_action{ std::move(action) } {}
private:
    void* operator new(size_t) = delete;
    void* operator new[](size_t) = delete;
    void operator delete(void*) = delete;
    void operator delete[](void*) = delete;
public:
    void dismiss() noexcept { m_execute = false; }
    bool should() const noexcept { return m_execute; }
};
template <typename Function, typename std::enable_if_t<is_noarg_noret_action_v<typename std::decay_t<Function>&>, int> = 0>
[[nodiscard]] defer_guard_T<Function> push(Function&& function)
{
    static_assert(is_storable_action_v<Function>, "unennhexium::defer::push::Function must be storable");
    return defer_guard_T<Function>{ std::forward<Function>(function) };
}
}
namespace unennhexium::defer
{
using ::unennhexium_internal_defer::push;
}

#endif
