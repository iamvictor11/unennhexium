// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <type_traits>

namespace kawaii_internal::refl
{
template<typename T>
concept attributable = std::is_trivially_copyable_v<T>;
}
namespace kawaii::refl
{
}
