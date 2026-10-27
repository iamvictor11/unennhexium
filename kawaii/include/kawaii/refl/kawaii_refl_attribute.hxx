// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <type_traits>

namespace kawaii_internal::refl
{
template<typename T>
concept attributable = std::is_trivially_copyable_v<T>;

template <attributable... Attributes>
class registry_t final
{
};
}
namespace kawaii::refl
{
template <::kawaii_internal::refl::attributable... Attributes>
using registry = ::kawaii_internal::refl::registry_t<Attributes>;
}
