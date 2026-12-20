// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_UNENNHEXIUM_VERSATILE_HXX
#define UNENNHEXIUM_UNENNHEXIUM_VERSATILE_HXX
#include <algorithm>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>
#include <cassert>

namespace unennhexium_internal_versatile
{
template <typename... Ts>
struct versatile_T {
    static_assert(sizeof...(Ts) > 0, "unennhexium::versatile requires at least one type");
    static_assert((std::is_object_v<Ts> && ...), "unennhexium::versatile requires object types");
    static_assert((!std::is_array_v<Ts> && ...), "unennhexium::versatile forbids array types");
    static_assert((std::is_trivially_copyable_v<Ts> && ...), "unennhexium::versatile without tag requires trivially copyable types;");
public:
    static constexpr std::size_t size  = std::max({ sizeof(Ts) ... });
    static constexpr std::size_t align = std::max({ alignof(Ts) ... });
    template <typename T>
    static constexpr bool contains = (std::is_same_v<T, Ts> || ...);
public:
    alignas(align) std::byte data[size];
public:
    versatile_T() noexcept = default;
    versatile_T(const versatile_T&) = default;
    versatile_T(versatile_T&&) = default;
    versatile_T& operator=(const versatile_T&) = default;
    versatile_T& operator=(versatile_T&&) = default;
    ~versatile_T() = default;
public:
    template <typename T, typename... Args>
    T& emplace(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args ...>)
    {
        static_assert(contains<T>, "unennhexium::versatile: unsupported type");
        return *std::construct_at(reinterpret_cast<T*>(data), std::forward<Args>(args) ...);
    }
public:
    template <typename T>
    T& get() noexcept {
        static_assert(contains<T>, "unennhexium::versatile: unsupported type");
        return *std::launder(reinterpret_cast<T*>(data));
    }
    template <typename T>
    const T& get() const noexcept
    {
        static_assert(contains<T>, "unennhexium::versatile: unsupported type");
        return *std::launder(reinterpret_cast<const T*>(data));
    }
    template <typename T>
    void set(const T& value)
    {
        static_assert(contains<T>, "unennhexium::versatile: unsupported type");
        emplace<T>(value);
    }
};
}
namespace unennhexium
{
template <typename... Ts>
using versatile = ::unennhexium_internal_versatile::versatile_T<Ts ...>;
}

#endif
