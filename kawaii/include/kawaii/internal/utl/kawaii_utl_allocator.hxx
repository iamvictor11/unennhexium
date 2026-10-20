// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include "kawaii/internal/oop/kawaii_oop_interface.hxx"

namespace kawaii_internal::utl
{
// MARK: iallocator_t
struct behavior_mallocate final { template <typename T> static void* invoker(T& self, size_t size) { return self.mallocate(size); } };
struct behavior_reallocate final { template <typename T> static void* invoker(T& self, void* ptr, size_t size) { return self.reallocate(ptr, size); } };
struct behavior_deallocate final { template <typename T> static void invoker(T& self, void* ptr) { self.deallocate(ptr); } };
using interface_allocator = oop::interface_t<behavior_mallocate, behavior_reallocate, behavior_deallocate>;
class iallocator_t final
{
private:
    interface_allocator m_interface;
public:
    template <typename T> constexpr iallocator_t(T& object) noexcept : m_interface{ object } {}
public:
    void* mallocate(size_t size) { return m_interface.invoke<behavior_mallocate>(size); }
    void* reallocate(void* ptr, size_t size) { return m_interface.invoke<behavior_reallocate>(ptr, size); }
    void deallocate(void* ptr) { m_interface.invoke<behavior_deallocate>(ptr); }
};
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
using iallocator = ::kawaii_internal::utl::iallocator_t;
using arena_allocator = ::kawaii_internal::utl::arena_allocator_t;
}
