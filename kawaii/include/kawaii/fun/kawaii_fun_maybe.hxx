// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_FUN_KAWAII_FUN_MAYBE_HXX
#define KAWAII_FUN_KAWAII_FUN_MAYBE_HXX
#include <cstdint>
#include <functional>
#include <optional>
#include <type_traits>
#include <utility>
#include <compare>

namespace kawaii_internal::fun
{
template <typename T> class maybe_T;

template <typename> struct is_maybe : std::false_type {};
template <typename T> struct is_maybe<maybe_T<T> > : std::true_type {};
template <typename T>
inline constexpr bool is_maybe_v = is_maybe<std::remove_cvref_t<T> >::value;

// MARK: maybe_T
template <typename T>
class maybe_T final
{
    static_assert(!std::is_reference_v<T>, "maybe::T cant is reference type!");
private:
    std::optional<T> m_value;
public:
    constexpr maybe_T() noexcept = default;
    constexpr maybe_T(std::nullopt_t) noexcept : m_value{ std::nullopt } {}
    template <typename U = T>
    requires (std::constructible_from<T, U&&> && (!std::same_as<std::remove_cvref_t<U>, maybe_T>) && (!std::same_as<std::remove_cvref_t<U>, std::nullopt_t>))
    constexpr maybe_T(U&& value) noexcept (std::is_nothrow_constructible_v<T, U&&>) :
        m_value{ std::forward<U>(value) } {}
public:
    constexpr bool okay() const noexcept { return m_value.has_value(); }
    explicit constexpr operator bool() const noexcept { return m_value.has_value(); }
public:
    constexpr T& operator*() noexcept { return *m_value; }
    constexpr const T& operator*() const noexcept { return *m_value; }
    constexpr T* operator->() noexcept { return &*m_value; }
    constexpr const T* operator->() const noexcept { return &*m_value; }
    constexpr T& unwrap() { return *m_value; }
    constexpr const T& unwrap() const { return *m_value; }
public:
    template <typename U>
    constexpr T vor(U&& def) const&
    { return m_value ? *m_value : static_cast<T>(std::forward<U>(def)); }
    template <typename U>
    constexpr T vor(U&& def) &&
    { return m_value ? std::move(*m_value) : static_cast<T>(std::forward<U>(def)); }
public:
    friend constexpr bool operator==(const maybe_T& a, const maybe_T& b)
    { return a.m_value == b.m_value; }
    friend constexpr bool operator==(const maybe_T& a, std::nullopt_t) noexcept
    { return !a.m_value.has_value(); }
    template <typename U>
    requires (!is_maybe_v<U> && (!std::same_as<std::remove_cvref_t<U>, std::nullopt_t>))
    friend constexpr bool operator==(const maybe_T& a, const U& v)
    { return a.m_value.has_value() && *a.m_value == v; }
    friend constexpr auto operator<=>(const maybe_T& a, const maybe_T& b)
    requires (std::three_way_comparable<T>)
    { return a.m_value <=> b.m_value; }
public:
    // MARK: map
    template <typename Execute>
    requires (std::invocable<Execute, T&>)
    constexpr auto map(Execute&& execute)
    -> maybe_T<std::remove_cvref_t<std::invoke_result_t<Execute, T&> > >
    {
        using U = std::remove_cvref_t<std::invoke_result_t<Execute, T&> >;
        if (m_value.has_value())
            return maybe_T<U>{ std::invoke(std::forward<Execute>(execute), *m_value) };
        return maybe_T<U>{ std::nullopt };
    }
    template <typename Execute>
    requires (std::invocable<Execute, const T&>)
    constexpr auto map(Execute&& execute) const
    -> maybe_T<std::remove_cvref_t<std::invoke_result_t<Execute, const T&> > >
    {
        using U = std::remove_cvref_t<std::invoke_result_t<Execute, const T&> >;
        if (m_value.has_value())
            return maybe_T<U>{ std::invoke(std::forward<Execute>(execute), *m_value) };
        return maybe_T<U>{ std::nullopt };
    }
    // MARK: bind
    template <typename Execute>
    requires (std::invocable<Execute, T&> && is_maybe_v<std::invoke_result_t<Execute, T&> >)
    constexpr auto bind(Execute&& execute)
    -> std::remove_cvref_t<std::invoke_result_t<Execute, T&> >
    {
        using U = std::remove_cvref_t<std::invoke_result_t<Execute, T&> >;
        if (m_value.has_value())
            return std::invoke(std::forward<Execute>(execute), *m_value);
        return U{ std::nullopt };
    }
    template <typename Execute>
    requires (std::invocable<Execute, const T&> && is_maybe_v<std::invoke_result_t<Execute, const T&> >)
    constexpr auto bind(Execute&& execute) const
    -> std::remove_cvref_t<std::invoke_result_t<Execute, const T&> >
    {
        using U = std::remove_cvref_t<std::invoke_result_t<Execute, const T&> >;
        if (m_value.has_value())
            return std::invoke(std::forward<Execute>(execute), *m_value);
        return U{ std::nullopt };
    }
    // MARK: fallback
    template <typename Execute>
    requires (std::invocable<Execute> && std::convertible_to<std::invoke_result_t<Execute&&>, maybe_T<T> >)
    constexpr maybe_T<T> fallback(Execute&& execute) const
    {
        if (m_value.has_value())
            return maybe_T<T>{ *m_value };
        return std::invoke(std::forward<Execute>(execute));
    }
    // MARK: filter
    template <typename Predicate>
    requires (std::predicate<Predicate, const T&>)
    constexpr maybe_T<T> filter(Predicate&& predicate) const
    {
        if (m_value.has_value() && std::invoke(std::forward<Predicate>(predicate), *m_value))
            return *this;
        return maybe_T<T>{ std::nullopt };
    }
    // MARK: branch
    template <typename Just, typename Nothing>
    requires (
        std::invocable<Just, T&> && std::invocable<Nothing> &&
        requires () { typename std::common_type_t<std::invoke_result_t<Just, T&>, std::invoke_result_t<Nothing&&> >; }
    )
    constexpr auto branch(Just&& on_just, Nothing&& on_nothing)
    -> std::common_type_t<std::invoke_result_t<Just, T&>, std::invoke_result_t<Nothing&&> >
    {
        using R = std::common_type_t<std::invoke_result_t<Just, T&>, std::invoke_result_t<Nothing&&> >;
        if (m_value.has_value())
            return static_cast<R>(std::invoke(std::forward<Just>(on_just), *m_value));
        return static_cast<R>(std::invoke(std::forward<Nothing>(on_nothing)));
    }
    template <typename Just, typename Nothing>
    requires (
        std::invocable<Just, const T&> && std::invocable<Nothing> &&
        requires () { typename std::common_type_t<std::invoke_result_t<Just, const T&>, std::invoke_result_t<Nothing&&> >; }
    )
    constexpr auto branch(Just&& on_just, Nothing&& on_nothing) const
    -> std::common_type_t<std::invoke_result_t<Just, const T&>, std::invoke_result_t<Nothing&&> >
    {
        using R = std::common_type_t<std::invoke_result_t<Just, const T&>, std::invoke_result_t<Nothing&&> >;
        if (m_value.has_value())
            return static_cast<R>(std::invoke(std::forward<Just>(on_just), *m_value));
        return static_cast<R>(std::invoke(std::forward<Nothing>(on_nothing)));
    }
};

template <typename T>
inline constexpr maybe_T<std::remove_cvref_t<T> > just(T&& value)
{ return maybe_T<std::remove_cvref_t<T> >{ std::forward<T>(value) }; }
template <typename T>
inline constexpr maybe_T<T> nothing = std::nullopt;

}
namespace kawaii::fun
{
using ::kawaii_internal::fun::is_maybe;
using ::kawaii_internal::fun::is_maybe_v;
template <typename T>
using maybe = ::kawaii_internal::fun::maybe_T<T>;
using ::kawaii_internal::fun::just;
using ::kawaii_internal::fun::nothing;
}
// MARK: hash
namespace std
{
template <typename T>
struct hash<kawaii::fun::maybe<T> >
{
    size_t operator()(const kawaii::fun::maybe<T>& m) const
        noexcept(std::is_nothrow_invocable_v<const std::hash<T>&, const T&>)
    {
        return m.okay() ? std::hash<T>{}(*m) : 0;
    }
};
}

#endif
