// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/oop/kawaii_oop_interface.hxx"

namespace kawaii_internal::utl
{
// MARK: interface_allocator
struct behavior_allocate final { template <typename T> static void* invoker(T& self, size_t size) { return self.allocate(size); } };
struct behavior_reallocate final { template <typename T> static void* invoker(T& self, void* ptr, size_t size) { return self.reallocate(ptr, size); } };
struct behavior_deallocate final { template <typename T> static void invoker(T& self, void* ptr) { self.deallocate(ptr); } };
using interface_allocator = oop::interface_t<behavior_allocate, behavior_reallocate, behavior_deallocate>;
// MARK: arena_allocator_t
struct arena_t final
{
};
class arena_allocator_t final
{
};
}
namespace kawaii::utl
{
using iallocator = ::kawaii_internal::utl::interface_allocator;
using arena_allocator = ::kawaii_internal::utl::arena_allocator_t;
}
