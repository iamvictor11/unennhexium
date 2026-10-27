// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <type_traits>

namespace kawaii_internal::refl
{
template<typename T>
concept attribute = std::is_trivially_copyable_v<T>;

template <typename... Attributes>
class registry_t final
{
};
}
namespace kawaii::refl
{
template <typename... Attributes>
using registry = ::kawaii_internal::refl::registry_t<Attributes>;
}
