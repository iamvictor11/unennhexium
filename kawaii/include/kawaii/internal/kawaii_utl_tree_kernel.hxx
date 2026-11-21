// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_INTERNAL_KAWAII_UTL_TREE_KERNEL_HXX
#define KAWAII_INTERNAL_KAWAII_UTL_TREE_KERNEL_HXX
#include <cassert>
#include <utility>

namespace kawaii_internal::utl
{
// MARK: tree_kernel
namespace tree_kernel
{
template <typename Policy>
constexpr typename Policy::node_type* min_node(Policy policy, typename Policy::node_type* node) noexcept
{
    if (node == nullptr)
        return nullptr;
    while (policy.left(node) != nullptr)
        node = policy.left(node);
    return node;
}

template <typename Policy>
constexpr typename Policy::node_type* max_node(Policy policy, typename Policy::node_type* node) noexcept
{
    if (node == nullptr)
        return nullptr;
    while (policy.right(node) != nullptr)
        node = policy.right(node);
    return node;
}

template <typename Policy>
constexpr typename Policy::node_type* next_node(Policy policy, typename Policy::node_type* node) noexcept
{
    using node_type = typename Policy::node_type;
    if (node == nullptr)
        return nullptr;
    if (policy.right(node) != nullptr)
        return min_node(policy, policy.right(node));
    node_type* parent = policy.parent(node);
    while (parent != nullptr && node == policy.right(parent))
    {
        node = parent;
        parent = policy.parent(parent);
    }
    return parent;
}

template <typename Policy>
constexpr typename Policy::node_type* prev_node(Policy policy, typename Policy::node_type* node) noexcept
{
    using node_type = typename Policy::node_type;
    if (node == nullptr)
        return nullptr;
    if (policy.left(node) != nullptr)
        return max_node(policy, policy.left(node));
    node_type* parent = policy.parent(node);
    while (parent != nullptr && node == policy.left(parent))
    {
        node = parent;
        parent = policy.parent(parent);
    }
    return parent;
}

template <typename Policy>
constexpr int height_of(Policy policy, typename Policy::node_type* node) noexcept
{
    return node != nullptr ? static_cast<int>(policy.height(node)) : 0;
}

template <typename Policy>
constexpr void update_height(Policy policy, typename Policy::node_type* node) noexcept
{
    const int left = height_of(policy, policy.left(node));
    const int right = height_of(policy, policy.right(node));
    policy.set_height(node, static_cast<unsigned char>(1 + (left > right ? left : right)));
}

template <typename Policy>
constexpr int balance_of(Policy policy, typename Policy::node_type* node) noexcept
{
    return height_of(policy, policy.left(node)) - height_of(policy, policy.right(node));
}

template <typename Policy>
constexpr void replace_child(
    Policy policy,
    typename Policy::node_type*& root,
    typename Policy::node_type* parent,
    typename Policy::node_type* old_child,
    typename Policy::node_type* new_child
) noexcept
{
    if (parent == nullptr)
    {
        root = new_child;
        return;
    }
    if (policy.left(parent) == old_child)
    {
        policy.set_left(parent, new_child);
        return;
    }
    assert(policy.right(parent) == old_child && "tree_kernel::replace_child: broken parent link");
    policy.set_right(parent, new_child);
}

template <typename Policy>
constexpr typename Policy::node_type* rotate_left(
    Policy policy,
    typename Policy::node_type*& root,
    typename Policy::node_type* node
) noexcept
{
    using node_type = typename Policy::node_type;
    node_type* pivot = policy.right(node);
    node_type* bridge = policy.left(pivot);
    policy.set_parent(pivot, policy.parent(node));
    replace_child(policy, root, policy.parent(node), node, pivot);
    policy.set_left(pivot, node);
    policy.set_parent(node, pivot);
    policy.set_right(node, bridge);
    if (bridge != nullptr)
        policy.set_parent(bridge, node);
    update_height(policy, node);
    update_height(policy, pivot);
    return pivot;
}

template <typename Policy>
constexpr typename Policy::node_type* rotate_right(
    Policy policy,
    typename Policy::node_type*& root,
    typename Policy::node_type* node
) noexcept
{
    using node_type = typename Policy::node_type;
    node_type* pivot = policy.left(node);
    node_type* bridge = policy.right(pivot);
    policy.set_parent(pivot, policy.parent(node));
    replace_child(policy, root, policy.parent(node), node, pivot);
    policy.set_right(pivot, node);
    policy.set_parent(node, pivot);
    policy.set_left(node, bridge);
    if (bridge != nullptr)
        policy.set_parent(bridge, node);
    update_height(policy, node);
    update_height(policy, pivot);
    return pivot;
}

template <typename Policy>
constexpr void rebalance_up(
    Policy policy,
    typename Policy::node_type*& root,
    typename Policy::node_type* node
) noexcept
{
    while (node != nullptr)
    {
        update_height(policy, node);
        const int balance = balance_of(policy, node);
        if (balance > 1)
        {
            if (balance_of(policy, policy.left(node)) < 0)
                rotate_left(policy, root, policy.left(node));
            node = rotate_right(policy, root, node);
        }
        else if (balance < -1)
        {
            if (balance_of(policy, policy.right(node)) > 0)
                rotate_right(policy, root, policy.right(node));
            node = rotate_left(policy, root, node);
        }
        node = policy.parent(node);
    }
}

template <typename Policy>
constexpr void reset_node(Policy policy, typename Policy::node_type* node) noexcept
{
    policy.set_left(node, nullptr);
    policy.set_right(node, nullptr);
    policy.set_parent(node, nullptr);
    policy.set_height(node, static_cast<unsigned char>(0));
}

template <typename Policy>
constexpr void link_node(
    Policy policy,
    typename Policy::node_type*& root,
    typename Policy::node_type* node,
    typename Policy::node_type* parent,
    bool go_left
) noexcept
{
    policy.set_left(node, nullptr);
    policy.set_right(node, nullptr);
    policy.set_parent(node, parent);
    policy.set_height(node, static_cast<unsigned char>(1));
    if (parent == nullptr)
        root = node;
    else if (go_left)
        policy.set_left(parent, node);
    else
        policy.set_right(parent, node);
    rebalance_up(policy, root, parent);
}

template <typename Node>
struct insert_location_T final
{
    Node* parent { nullptr };
    Node* duplicate { nullptr };
    bool goLeft { false };
};

template <bool Unique, typename Policy, typename Key, typename Compare, typename KeyOf>
constexpr insert_location_T<typename Policy::node_type> locate(
    Policy policy,
    typename Policy::node_type* root,
    const Key& key,
    const Compare& comp,
    KeyOf key_of
)
{
    using node_type = typename Policy::node_type;
    insert_location_T<node_type> result{};
    node_type* position = root;
    while (position != nullptr)
    {
        result.parent = position;
        if (comp(key, key_of(position)))
        {
            result.goLeft = true;
            position = policy.left(position);
        }
        else if constexpr (Unique)
        {
            if (comp(key_of(position), key))
            {
                result.goLeft = false;
                position = policy.right(position);
            }
            else
            {
                result.duplicate = position;
                return result;
            }
        }
        else
        {
            result.goLeft = false;
            position = policy.right(position);
        }
    }
    return result;
}

template <typename Policy, typename Compare, typename KeyOf>
constexpr std::pair<typename Policy::node_type*, bool> insert_unique(
    Policy policy,
    typename Policy::node_type*& root,
    typename Policy::node_type* node,
    const Compare& comp,
    KeyOf key_of
)
{
    using node_type = typename Policy::node_type;
    decltype(auto) lookup = key_of(node);
    node_type* parent = nullptr;
    node_type* position = root;
    bool go_left = false;
    while (position != nullptr)
    {
        parent = position;
        if (comp(lookup, key_of(position)))
        {
            go_left = true;
            position = policy.left(position);
        }
        else if (comp(key_of(position), lookup))
        {
            go_left = false;
            position = policy.right(position);
        }
        else
        {
            return { position, false };
        }
    }
    link_node(policy, root, node, parent, go_left);
    return { node, true };
}

template <typename Policy, typename Compare, typename KeyOf>
constexpr typename Policy::node_type* insert_multi(
    Policy policy,
    typename Policy::node_type*& root,
    typename Policy::node_type* node,
    const Compare& comp,
    KeyOf key_of
)
{
    using node_type = typename Policy::node_type;
    decltype(auto) lookup = key_of(node);
    node_type* parent = nullptr;
    node_type* position = root;
    bool go_left = false;
    while (position != nullptr)
    {
        parent = position;
        go_left = comp(lookup, key_of(position));
        position = go_left ? policy.left(position) : policy.right(position);
    }
    link_node(policy, root, node, parent, go_left);
    return node;
}

template <typename Policy, typename Key, typename Compare, typename KeyOf>
constexpr typename Policy::node_type* lower_bound(
    Policy policy,
    typename Policy::node_type* root,
    const Key& key,
    const Compare& comp,
    KeyOf key_of
)
{
    typename Policy::node_type* result = nullptr;
    typename Policy::node_type* node = root;
    while (node != nullptr)
    {
        if (!comp(key_of(node), key))
        {
            result = node;
            node = policy.left(node);
        }
        else
        {
            node = policy.right(node);
        }
    }
    return result;
}

template <typename Policy, typename Key, typename Compare, typename KeyOf>
constexpr typename Policy::node_type* upper_bound(
    Policy policy,
    typename Policy::node_type* root,
    const Key& key,
    const Compare& comp,
    KeyOf key_of
)
{
    typename Policy::node_type* result = nullptr;
    typename Policy::node_type* node = root;
    while (node != nullptr)
    {
        if (comp(key, key_of(node)))
        {
            result = node;
            node = policy.left(node);
        }
        else
        {
            node = policy.right(node);
        }
    }
    return result;
}

template <typename Policy, typename Key, typename Compare, typename KeyOf>
constexpr typename Policy::node_type* find(
    Policy policy,
    typename Policy::node_type* root,
    const Key& key,
    const Compare& comp,
    KeyOf key_of
)
{
    typename Policy::node_type* node = lower_bound(policy, root, key, comp, key_of);
    if (node != nullptr && !comp(key, key_of(node)))
        return node;
    return nullptr;
}

template <typename Policy>
constexpr void erase(
    Policy policy,
    typename Policy::node_type*& root,
    typename Policy::node_type* node
) noexcept
{
    using node_type = typename Policy::node_type;
    assert(node != nullptr && "tree_kernel::erase: null node");
    node_type* start = nullptr;
    node_type* left = policy.left(node);
    node_type* right = policy.right(node);
    if (left == nullptr || right == nullptr)
    {
        node_type* child = left != nullptr ? left : right;
        node_type* parent = policy.parent(node);
        replace_child(policy, root, parent, node, child);
        if (child != nullptr)
            policy.set_parent(child, parent);
        start = parent;
    }
    else
    {
        node_type* successor = min_node(policy, right);
        if (policy.parent(successor) == node)
        {
            start = successor;
        }
        else
        {
            node_type* successor_parent = policy.parent(successor);
            node_type* successor_right = policy.right(successor);
            policy.set_left(successor_parent, successor_right);
            if (successor_right != nullptr)
                policy.set_parent(successor_right, successor_parent);
            start = successor_parent;
            policy.set_right(successor, right);
            policy.set_parent(right, successor);
        }
        policy.set_left(successor, left);
        policy.set_parent(left, successor);
        policy.set_parent(successor, policy.parent(node));
        replace_child(policy, root, policy.parent(node), node, successor);
    }
    reset_node(policy, node);
    rebalance_up(policy, root, start);
}

template <typename Policy>
constexpr void clear_subtree(Policy policy, typename Policy::node_type* node) noexcept
{
    if (node == nullptr)
        return;
    clear_subtree(policy, policy.left(node));
    clear_subtree(policy, policy.right(node));
    reset_node(policy, node);
}

template <typename Policy>
constexpr void clear(Policy policy, typename Policy::node_type*& root) noexcept
{
    clear_subtree(policy, root);
    root = nullptr;
}
}
}

#endif
