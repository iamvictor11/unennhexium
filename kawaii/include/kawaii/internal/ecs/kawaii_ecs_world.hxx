// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/utl/kawaii_utl_container.hxx"
#include <concepts>
#include <cstdint>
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
inline constexpr entity_t invalid { UINT32_MAX, UINT32_MAX };

// MARK: world_t
class world_t final
{
private:
public:
    template <blittable T>
    entity_t component()
    {
        return invalid;
    };
};
}
namespace kawaii::ecs
{
using entity = ::kawaii_internal::ecs::entity_t;
using ::kawaii_internal::ecs::invalid;
using world = ::kawaii_internal::ecs::world_t;
}
