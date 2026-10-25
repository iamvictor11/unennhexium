// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstdint>
#include <optional>

namespace kawaii_internal::fun
{
// MARK: maybe_t
template <typename T>
class maybe_t final
{
private:
    std::optional<T> m_value;
};
}
namespace kawaii::fun
{
template <typename T>
using maybe = ::kawaii_internal::fun::maybe_t<T>;
}
