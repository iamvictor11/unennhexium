// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/utl/kawaii_utl_container.hxx"
#include <concepts>
#include <type_traits>

namespace kawaii_internal::ecs
{
template <typename T>
concept blittable = std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T>;

// MARK: entity_t
struct entity_t final
{
    uint32_t id;
    uint32_t generation;
};

// MARK: world_t
class world_t final
{
private:
public:
    template <blittable T>
    entity_t component()
    {
    };
};
}
namespace kawaii::ecs
{
using world = ::kawaii_internal::ecs::world_t;
}
