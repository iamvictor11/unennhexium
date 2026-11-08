// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstddef>

namespace kawaii_internal::oop
{
class hook_T final
{
};
template <typename T>
class lent_T final
{
private:
    T* m_raw;
};
template <typename T>
class view_T final
{
private:
    T* m_data;
    size_t m_count;
};
template <typename HookType = hook_T>
class runtime_T final
{
    using hook_type = HookType;
private:
public:
    template <typename T, typename... Args>
    lent_T<T> neolent(Args&&... args) noexcept;
    template <typename T, typename... Args>
    view_T<T> neoview(size_t count, Args&&... args) noexcept;
};
}
namespace kawaii::oop
{

using hook = ::kawaii_internal::oop::hook_T;
template <typename T> using lent = ::kawaii_internal::oop::lent_T<T>;
template <typename T> using view = ::kawaii_internal::oop::view_T<T>;
template <typename HookType = hook>
using runtime = ::kawaii_internal::oop::runtime_T<HookType>;
}
