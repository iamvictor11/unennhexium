// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cassert>
#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

#include "kawaii_utl_hierarchy_base.hxx"

namespace kawaii_internal::utl
{
// MARK: hierarchy_detail
namespace hierarchy_detail
{
// MARK: node_t
template <typename T>
struct node_t
{
    template <typename... Args>
    explicit constexpr node_t(Args&&... args) : value{ std::forward<Args>(args)... } {}
    node_t* parent{ nullptr };
    node_t* firstChild{ nullptr };
    node_t* lastChild{ nullptr };
    node_t* prevSibling{ nullptr };
    node_t* nextSibling{ nullptr };
    T value;
};

// MARK: node_policy_t
template <typename T, typename Node>
struct node_policy_t : node_fields_t<Node>
{
    using value_type = T;
    template <typename NodeT> static constexpr auto& value(NodeT* node) noexcept { return node->value; }
};
}

// MARK: hierarchy_t
template <typename T>
class hierarchy_t final : public hierarchy_detail::hierarchy_base_t<
    hierarchy_detail::node_t<T>,
    hierarchy_detail::node_policy_t<T, hierarchy_detail::node_t<T>>
>
{
    static_assert(std::is_destructible_v<T>, "hierarchy_t requires a destructible element type");
    static_assert(!std::is_const_v<T>, "hierarchy_t requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "hierarchy_t requires an object type");
public:
    using value_type = T;
    using node_type = hierarchy_detail::node_t<T>;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
private:
    using base_type = hierarchy_detail::hierarchy_base_t<node_type, hierarchy_detail::node_policy_t<T, node_type>>;
    using node_allocator = std::allocator<node_type>;
public:
    using child_iterator = typename base_type::template child_iterator_t<false>;
    using const_child_iterator = typename base_type::template child_iterator_t<true>;
    using child_range = typename base_type::template child_range_t<false>;
    using const_child_range = typename base_type::template child_range_t<true>;
public:
    constexpr hierarchy_t() noexcept = default;
    constexpr hierarchy_t(const hierarchy_t& other)
    {
        try
        {
            copy_from_(other);
        }
        catch (...)
        {
            clear();
            throw;
        }
    }
    constexpr hierarchy_t(hierarchy_t&& other) noexcept
    {
        this->steal_members_(other);
    }
    constexpr ~hierarchy_t() { clear(); }
public:
    constexpr hierarchy_t& operator=(const hierarchy_t& other)
    {
        if (this != &other)
        {
            hierarchy_t temp{ other };
            swap(temp);
        }
        return *this;
    }
    constexpr hierarchy_t& operator=(hierarchy_t&& other) noexcept
    {
        if (this != &other)
        {
            clear();
            this->steal_members_(other);
        }
        return *this;
    }
public:
    template <typename... Args>
    constexpr node_type& emplace_back(node_type* parent, Args&&... args)
    {
        node_type* node = create_detached_(std::forward<Args>(args)...);
        if (parent == nullptr)
            this->append_root_(node);
        else
            this->append_child_(parent, node);
        return *node;
    }
    template <typename... Args>
    constexpr node_type& emplace_front(node_type* parent, Args&&... args)
    {
        node_type* node = create_detached_(std::forward<Args>(args)...);
        if (parent == nullptr)
            this->prepend_root_(node);
        else
            this->prepend_child_(parent, node);
        return *node;
    }
    constexpr void insert(node_type* pos, node_type* parent, node_type& child)
    {
        base_type::insert(pos, parent, child);
    }
    template <typename... Args>
    constexpr node_type& insert(node_type* pos, node_type* parent, Args&&... args)
    {
        node_type* node = create_detached_(std::forward<Args>(args)...);
        base_type::insert(pos, parent, *node);
        return *node;
    }
public:
    constexpr size_type erase(node_type& node)
    {
        return this->erase_subtree_(&node, [](node_type& current) {
            std::destroy_at(std::addressof(current));
            deallocate_node_(std::addressof(current));
        });
    }
    constexpr node_type* erase_promote(node_type* node)
    {
        return this->erase_promote_(node, [](node_type& current) {
            std::destroy_at(std::addressof(current));
            deallocate_node_(std::addressof(current));
        });
    }
    constexpr node_type* erase_promote(node_type& node)
    {
        return erase_promote(&node);
    }
    constexpr node_type* extract_children(node_type* node) noexcept
    {
        return this->extract_children_(node);
    }
    constexpr node_type* extract_children(node_type& node) noexcept
    {
        return extract_children(&node);
    }
    constexpr size_type pop_back(node_type* parent)
    {
        node_type* node = this->last_direct_(parent);
        return node == nullptr ? 0 : erase(*node);
    }
    constexpr size_type pop_front(node_type* parent)
    {
        node_type* node = this->first_direct_(parent);
        return node == nullptr ? 0 : erase(*node);
    }
    constexpr void clear() noexcept
    {
        this->clear_([](node_type& current) {
            std::destroy_at(std::addressof(current));
            deallocate_node_(std::addressof(current));
        });
    }
    constexpr void swap(hierarchy_t& other) noexcept
    {
        this->swap_members_(other);
    }
public:
    constexpr bool operator==(const hierarchy_t& other) const
    {
        return this->equals_with(other, std::equal_to<value_type>{});
    }
    constexpr bool operator!=(const hierarchy_t& other) const
    {
        return !(*this == other);
    }
private:
    static constexpr node_type* allocate_node_()
    {
        node_allocator allocator{};
        return std::allocator_traits<node_allocator>::allocate(allocator, 1);
    }
    static constexpr void deallocate_node_(node_type* node) noexcept
    {
        if (node == nullptr)
            return;
        node_allocator allocator{};
        std::allocator_traits<node_allocator>::deallocate(allocator, node, 1);
    }
    template <typename... Args>
    constexpr node_type* create_detached_(Args&&... args)
    {
        node_type* node = allocate_node_();
        try
        {
            std::construct_at(node, std::forward<Args>(args)...);
        }
        catch (...)
        {
            deallocate_node_(node);
            throw;
        }
        ++this->m_size;
        return node;
    }
    constexpr void copy_from_(const hierarchy_t& other)
    {
        for (const node_type* root = other.first_root(); root != nullptr; root = root->nextSibling)
        {
            node_type* copy = create_detached_(root->value);
            this->append_root_(copy);
            copy_children_(root, copy);
        }
    }
    constexpr void copy_children_(const node_type* source, node_type* target)
    {
        for (const node_type* child = source->firstChild; child != nullptr; child = child->nextSibling)
        {
            node_type* copy = create_detached_(child->value);
            this->append_child_(target, copy);
            copy_children_(child, copy);
        }
    }
};

// MARK: swap
template <typename T>
constexpr void swap(hierarchy_t<T>& lhs, hierarchy_t<T>& rhs) noexcept
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename T> using hierarchy = ::kawaii_internal::utl::hierarchy_t<T>;
}
