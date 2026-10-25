// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <type_traits>

#include "kawaii_utl_hierarchy_base.hxx"

namespace kawaii_internal::utl
{
class intrusive_hierarchy_node_t;

namespace intrusive_hierarchy_detail
{
template <typename T, typename Node>
struct node_policy_t;
}

template <typename T, typename Node = intrusive_hierarchy_node_t>
class intrusive_hierarchy_t;

// MARK: intrusive_hierarchy_node_t
class intrusive_hierarchy_node_t
{
public:
    constexpr intrusive_hierarchy_node_t() noexcept = default;
private:
    intrusive_hierarchy_node_t* m_intrusiveHierarchyParent{ nullptr };
    intrusive_hierarchy_node_t* m_intrusiveHierarchyFirstChild{ nullptr };
    intrusive_hierarchy_node_t* m_intrusiveHierarchyLastChild{ nullptr };
    intrusive_hierarchy_node_t* m_intrusiveHierarchyPrevSibling{ nullptr };
    intrusive_hierarchy_node_t* m_intrusiveHierarchyNextSibling{ nullptr };
    template <typename, typename> friend struct intrusive_hierarchy_detail::node_policy_t;
    template <typename, typename> friend class intrusive_hierarchy_t;
};

// MARK: intrusive_hierarchy_detail
namespace intrusive_hierarchy_detail
{
// MARK: node_policy_t
template <typename T, typename Node>
struct node_policy_t
{
    using value_type = T;
    template <typename NodeT> static constexpr NodeT* parent(NodeT* node) noexcept
    {
        return static_cast<NodeT*>(node->m_intrusiveHierarchyParent);
    }
    template <typename NodeT> static constexpr NodeT* first_child(NodeT* node) noexcept
    {
        return static_cast<NodeT*>(node->m_intrusiveHierarchyFirstChild);
    }
    template <typename NodeT> static constexpr NodeT* last_child(NodeT* node) noexcept
    {
        return static_cast<NodeT*>(node->m_intrusiveHierarchyLastChild);
    }
    template <typename NodeT> static constexpr NodeT* prev_sibling(NodeT* node) noexcept
    {
        return static_cast<NodeT*>(node->m_intrusiveHierarchyPrevSibling);
    }
    template <typename NodeT> static constexpr NodeT* next_sibling(NodeT* node) noexcept
    {
        return static_cast<NodeT*>(node->m_intrusiveHierarchyNextSibling);
    }
    static constexpr void set_parent(Node* node, Node* value) noexcept
    {
        node->m_intrusiveHierarchyParent = value;
    }
    static constexpr void set_first_child(Node* node, Node* value) noexcept
    {
        node->m_intrusiveHierarchyFirstChild = value;
    }
    static constexpr void set_last_child(Node* node, Node* value) noexcept
    {
        node->m_intrusiveHierarchyLastChild = value;
    }
    static constexpr void set_prev_sibling(Node* node, Node* value) noexcept
    {
        node->m_intrusiveHierarchyPrevSibling = value;
    }
    static constexpr void set_next_sibling(Node* node, Node* value) noexcept
    {
        node->m_intrusiveHierarchyNextSibling = value;
    }
    static constexpr T& value(Node* node) noexcept { return static_cast<T&>(*node); }
    static constexpr const T& value(const Node* node) noexcept { return static_cast<const T&>(*node); }
};
}

// MARK: intrusive_hierarchy_t
template <typename T, typename Node>
class intrusive_hierarchy_t final : public hierarchy_detail::hierarchy_base_t<
    Node,
    intrusive_hierarchy_detail::node_policy_t<T, Node>
>
{
    static_assert(std::derived_from<T, Node>, "intrusive_hierarchy_t: T must publicly derive from Node");
    static_assert(
        std::derived_from<Node, intrusive_hierarchy_node_t>,
        "intrusive_hierarchy_t: Node must derive from intrusive_hierarchy_node_t"
    );
    static_assert(!std::is_const_v<T>, "intrusive_hierarchy_t requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "intrusive_hierarchy_t requires an object type");
public:
    using value_type = T;
    using node_type = Node;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
private:
    using base_type = hierarchy_detail::hierarchy_base_t<Node, intrusive_hierarchy_detail::node_policy_t<T, Node>>;
public:
    using child_iterator = typename base_type::template child_iterator_t<false>;
    using const_child_iterator = typename base_type::template child_iterator_t<true>;
    using child_range = typename base_type::template child_range_t<false>;
    using const_child_range = typename base_type::template child_range_t<true>;
public:
    constexpr intrusive_hierarchy_t() noexcept = default;
    intrusive_hierarchy_t(const intrusive_hierarchy_t&) = delete;
    intrusive_hierarchy_t& operator=(const intrusive_hierarchy_t&) = delete;
    intrusive_hierarchy_t(intrusive_hierarchy_t&&) = delete;
    intrusive_hierarchy_t& operator=(intrusive_hierarchy_t&&) = delete;
    constexpr ~intrusive_hierarchy_t() = default;
public:
    constexpr void push_back(node_type& child) noexcept
    {
        base_type::push_back(child);
        ++this->m_size;
    }
    constexpr void push_front(node_type& child) noexcept
    {
        base_type::push_front(child);
        ++this->m_size;
    }
    constexpr void push_back(node_type* parent, node_type& child) noexcept
    {
        const bool was_linked = this->is_linked_root_(&child);
        base_type::push_back(parent, child);
        if (!was_linked)
            ++this->m_size;
    }
    constexpr void push_front(node_type* parent, node_type& child) noexcept
    {
        const bool was_linked = this->is_linked_root_(&child);
        base_type::push_front(parent, child);
        if (!was_linked)
            ++this->m_size;
    }
    constexpr void insert(node_type* pos, node_type* parent, node_type& child)
    {
        const bool was_linked = this->is_linked_root_(&child);
        base_type::insert(pos, parent, child);
        if (!was_linked)
            ++this->m_size;
    }
public:
    constexpr size_type erase(node_type& node)
    {
        return this->erase_subtree_(&node, [](node_type& current) {
            clear_links_(current);
        });
    }
    constexpr node_type* erase_promote(node_type* node)
    {
        return this->erase_promote_(node, [](node_type& current) {
            clear_links_(current);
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
            clear_links_(current);
        });
    }
    constexpr void swap(intrusive_hierarchy_t& other) noexcept
    {
        this->swap_members_(other);
    }
public:
    constexpr bool operator==(const intrusive_hierarchy_t& other) const
    {
        return this->equals_with(other, std::equal_to<value_type>{});
    }
    constexpr bool operator!=(const intrusive_hierarchy_t& other) const
    {
        return !(*this == other);
    }
private:
    static constexpr void clear_links_(node_type& node) noexcept
    {
        node.m_intrusiveHierarchyParent = nullptr;
        node.m_intrusiveHierarchyFirstChild = nullptr;
        node.m_intrusiveHierarchyLastChild = nullptr;
        node.m_intrusiveHierarchyPrevSibling = nullptr;
        node.m_intrusiveHierarchyNextSibling = nullptr;
    }
};

// MARK: swap
template <typename T, typename Node>
constexpr void swap(intrusive_hierarchy_t<T, Node>& lhs, intrusive_hierarchy_t<T, Node>& rhs) noexcept
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
using intrusive_hierarchy_node = ::kawaii_internal::utl::intrusive_hierarchy_node_t;
template <typename T, typename Node = ::kawaii_internal::utl::intrusive_hierarchy_node_t>
using intrusive_hierarchy = ::kawaii_internal::utl::intrusive_hierarchy_t<T, Node>;
}
