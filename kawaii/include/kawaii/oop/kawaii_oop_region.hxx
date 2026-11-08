// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cassert>
#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

namespace kawaii_internal::oop
{
class region_T;
// MARK: hook_T
class hook_T
{
private:
    region_T& m_region;
    hook_T* m_pNext;
private:
    friend class region_T;
public:
    hook_T(region_T& region) noexcept : m_region{ region }, m_pNext{ nullptr } {};
    hook_T(const hook_T&) = delete;
    hook_T& operator=(const hook_T&) = delete;
    hook_T(hook_T&&) = delete;
    hook_T& operator=(hook_T&&) = delete;
    virtual ~hook_T() noexcept = default;
public:
    region_T& region() const noexcept { return m_region; }
};

// MARK: region_T
class region_T final
{
private:
    struct block_T final
    {
        std::unique_ptr<std::byte[]> data;
        size_t size;
        size_t used;
    };
private:
    static constexpr size_t BLOCK_SIZE = 64 * 1024;
    std::vector<block_T> m_blocks;
    hook_T* m_pHead { nullptr };
private:
    void add_block(size_t minimum);
public:
    region_T();
    region_T(const region_T&) = delete;
    region_T& operator=(const region_T&) = delete;
    region_T(region_T&&) = delete;
    region_T& operator=(region_T&&) = delete;
    ~region_T() noexcept;
public:
    void* allocate(size_t size, size_t alignment);
    template <typename T, typename... Args>
    T* construct(Args&&... args) noexcept
    {
        static_assert(std::is_base_of_v<hook_T, T>, "region_T::construct<T>: T must derive hook_T");
        void* memory = allocate(sizeof(T), alignof(T));
        T* object = ::new (memory) T(*this, std::forward<Args>(args)...);
        hook_T* hook = static_cast<hook_T*>(object);
        hook->m_pNext = m_pHead;
        m_pHead = hook;
        return object;
    }
    void reset() noexcept;
};

// MARK: lent_T
template <typename T>
class lent_T final
{
private:
    T* m_pObject { nullptr };
private:
    explicit lent_T(T* object) noexcept : m_pObject{ object } {}
public:
    lent_T() noexcept = default;
    lent_T(std::nullptr_t) noexcept {}
    lent_T(const lent_T&) noexcept = default;
    lent_T(lent_T&&) noexcept = default;
    lent_T& operator=(const lent_T&) noexcept = default;
    lent_T& operator=(lent_T&&) noexcept = default;
    ~lent_T() noexcept = default;
public:
    template <typename... Args>
    static lent_T make(region_T& region, Args&&... args) noexcept
    {
        static_assert(std::is_base_of_v<hook_T, T>, "lent_T: T must derive hook_T");
        return lent_T{ region.construct<T>(std::forward<Args>(args)...) };
    }
public:
    T* get() const noexcept { return m_pObject; }
    T* operator->() const noexcept { return m_pObject; }
    T& operator*() const noexcept { return *m_pObject; }
    explicit operator bool() const noexcept { return m_pObject != nullptr; }
    bool operator==(std::nullptr_t) const noexcept { return m_pObject == nullptr; }
    bool operator!=(std::nullptr_t) const noexcept { return m_pObject != nullptr; }
    region_T& region() const noexcept { return m_pObject->region(); }
};

inline region_T::region_T() = default;
inline region_T::~region_T() noexcept
{
    reset();
}
inline void region_T::add_block(size_t minimum)
{
    const size_t size = minimum > BLOCK_SIZE ? minimum : BLOCK_SIZE;
    m_blocks.push_back(block_T{ std::make_unique<std::byte[]>(size), size, 0 });
}
inline void* region_T::allocate(size_t size, size_t alignment)
{
    assert(size > 0 && "region_T::allocate size must > 0");
    assert(alignment > 0 && (alignment & (alignment - 1)) == 0 && "region_T::allocate alignment must be power of two");
    if (m_blocks.empty() || m_blocks.back().size - m_blocks.back().used < size + alignment)
        add_block(size + alignment);
    block_T& block = m_blocks.back();
    void* pointer = block.data.get() + block.used;
    size_t space = block.size - block.used;
    void* aligned = std::align(alignment, size, pointer, space);
    assert(aligned != nullptr && "region_T::allocate aligned memory");
    block.used = static_cast<std::byte*>(aligned) - block.data.get() + size;
    return aligned;
}
inline void region_T::reset() noexcept
{
    while (m_pHead != nullptr)
    {
        hook_T* next = m_pHead->m_pNext;
        m_pHead->~hook_T();
        m_pHead = next;
    }
    m_blocks.clear();
}
}
namespace kawaii::oop
{
using hook = ::kawaii_internal::oop::hook_T;
using region = ::kawaii_internal::oop::region_T;
template <typename T>
using lent = ::kawaii_internal::oop::lent_T<T>;
}
