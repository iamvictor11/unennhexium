// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_FUN_KAWAII_FUN_RESULT_HXX
#define KAWAII_FUN_KAWAII_FUN_RESULT_HXX
#include <memory>
#include <cassert>
#include <utility>
#include <optional>

namespace kawaii::fun
{
template <typename>
inline constexpr bool exception_unspecialized_false = false;
template <typename E>
struct exception
{
    static bool failed(E v) noexcept { static_assert(exception_unspecialized_false<E>, "kawaii::fun::exception::failed(E) unspecialized!"); return true; }
};
}

namespace kawaii_internal::fun
{
template <typename E>
using exception_T = ::kawaii::fun::exception<E>;

template<typename T, typename E>
class result_T final
{
private:
    E m_error;
    std::optional<T> m_value;
public:
    template <typename... Args>
    constexpr result_T(E err, Args&&... args) : m_error{ err }, m_value{ std::in_place, std::forward<Args>(args)... } {}
    constexpr result_T(E err, T&& val) : m_error{ err }, m_value{ std::move(val) } {}
    constexpr result_T(E err) : m_error{ err }, m_value{ std::nullopt } {}
public:
    constexpr bool okay() const noexcept { return !exception_T<E>::failed(m_error); }
public:
    constexpr T& value() &
    {
        assert(okay() && "kawaii::fun::result is failed, not hava value");
        return *m_value;
    }
    constexpr const T& value() const &
    {
        assert(okay() && "kawaii::fun::result is failed, not hava value");
        return *m_value;
    }
    constexpr T value() &&
    {
        assert(okay() && "kawaii::fun::result is failed, not hava value");
        return std::move(*m_value);
    }
    constexpr E error() const
    {
        assert(!okay() && "kawaii::fun::result is failed, not hava error");
        return m_error;
    }
};
template <typename T, typename E>
[[nodiscard]] constexpr T unwrap(result_T<T, E>&& r)
{
    return std::move(r).value();
}
template <typename E>
class result_T<void, E> final
{
private:
    E m_error;
public:
    constexpr result_T(E err) : m_error{ err } {}
public:
    constexpr bool okay() const noexcept { return !exception_T<E>::failed(m_error); }
public:
    constexpr E error() const
    {
        assert(!okay() && "kawaii::fun::result is failed, not hava error");
        return m_error;
    }
};
}
namespace kawaii::fun
{
template<typename T, typename E>
using result = ::kawaii_internal::fun::result_T<T, E>;
using ::kawaii_internal::fun::unwrap;
}

#endif
