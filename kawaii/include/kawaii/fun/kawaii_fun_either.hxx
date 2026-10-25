// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cstdint>
#include <variant>

namespace kawaii_internal::fun
{
// MARK: either_t
template <typename Left, typename Right>
class either_t final
{
private:
    std::variant<Left, Right> m_value;
};
}
namespace kawaii::fun
{
template <typename Left, typename Right>
using either = ::kawaii_internal::fun::either_t<Left, Right>;
}
