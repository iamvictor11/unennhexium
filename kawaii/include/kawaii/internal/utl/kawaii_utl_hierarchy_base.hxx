// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
// MARK: hierarchy_detail
namespace hierarchy_detail
{
// MARK: node_fields_t
template <typename Node>
struct node_fields_t
{
    template <typename NodeT> static constexpr NodeT* parent(NodeT* node) noexcept { return node->parent; }
    template <typename NodeT> static constexpr NodeT* first_child(NodeT* node) noexcept { return node->firstChild; }
    template <typename NodeT> static constexpr NodeT* last_child(NodeT* node) noexcept { return node->lastChild; }
    template <typename NodeT> static constexpr NodeT* prev_sibling(NodeT* node) noexcept { return node->prevSibling; }
    template <typename NodeT> static constexpr NodeT* next_sibling(NodeT* node) noexcept { return node->nextSibling; }
    static constexpr void set_parent(Node* node, Node* value) noexcept { node->parent = value; }
    static constexpr void set_first_child(Node* node, Node* value) noexcept { node->firstChild = value; }
    static constexpr void set_last_child(Node* node, Node* value) noexcept { node->lastChild = value; }
    static constexpr void set_prev_sibling(Node* node, Node* value) noexcept { node->prevSibling = value; }
    static constexpr void set_next_sibling(Node* node, Node* value) noexcept { node->nextSibling = value; }
};

// MARK: hierarchy_base_t
template <typename Node, typename Policy>
class hierarchy_base_t
{
    static_assert(!std::is_const_v<Node>, "hierarchy_base_t requires a non-const node type");
    static_assert(!std::is_reference_v<Node>, "hierarchy_base_t requires an object type");
public:
    using node_type = Node;
    using value_type = typename Policy::value_type;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
public:
    template <bool Const>
    class child_iterator_t final
    {
    public:
        using iterator_concept = std::forward_iterator_tag;
        using iterator_category = std::forward_iterator_tag;
        using value_type = node_type;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<Const, const node_type*, node_type*>;
        using reference = std::conditional_t<Const, const node_type&, node_type&>;
    private:
        pointer m_node{ nullptr };
    public:
        constexpr child_iterator_t() noexcept = default;
        explicit constexpr child_iterator_t(pointer node) noexcept : m_node{ node } {}
        template <bool OtherConst>
        requires (Const && !OtherConst)
        constexpr child_iterator_t(const child_iterator_t<OtherConst>& other) noexcept : m_node{ other.node() } {}
    public:
        constexpr reference operator*() const noexcept { return *m_node; }
        constexpr pointer operator->() const noexcept { return m_node; }
        constexpr child_iterator_t& operator++() noexcept
        {
            m_node = Policy::next_sibling(m_node);
            return *this;
        }
        constexpr child_iterator_t operator++(int) noexcept
        {
            child_iterator_t temp = *this;
            ++(*this);
            return temp;
        }
        constexpr pointer node() const noexcept { return m_node; }
        friend constexpr bool operator==(const child_iterator_t& lhs, const child_iterator_t& rhs) noexcept
        {
            return lhs.m_node == rhs.m_node;
        }
    };
    template <bool Const>
    class child_range_t final
    {
    public:
        using iterator = child_iterator_t<Const>;
        using const_iterator = child_iterator_t<true>;
    private:
        iterator m_begin{};
        iterator m_end{};
    public:
        constexpr child_range_t() noexcept = default;
        explicit constexpr child_range_t(iterator first, iterator last) noexcept : m_begin{ first }, m_end{ last } {}
        constexpr iterator begin() const noexcept { return m_begin; }
        constexpr iterator end() const noexcept { return m_end; }
        constexpr bool empty() const noexcept { return m_begin == m_end; }
    };
protected:
    node_type* m_firstRoot{ nullptr };
    node_type* m_lastRoot{ nullptr };
    size_type m_size{ 0 };
protected:
    constexpr hierarchy_base_t() noexcept = default;
    constexpr ~hierarchy_base_t() = default;
    hierarchy_base_t(const hierarchy_base_t&) = delete;
    hierarchy_base_t& operator=(const hierarchy_base_t&) = delete;
    hierarchy_base_t(hierarchy_base_t&&) = delete;
    hierarchy_base_t& operator=(hierarchy_base_t&&) = delete;
public:
    constexpr size_type size() const noexcept { return m_size; }
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr node_type* first_root() noexcept { return m_firstRoot; }
    constexpr const node_type* first_root() const noexcept { return m_firstRoot; }
    constexpr node_type* last_root() noexcept { return m_lastRoot; }
    constexpr const node_type* last_root() const noexcept { return m_lastRoot; }
public:
    constexpr node_type* parent(node_type* node) noexcept
    {
        assert(node != nullptr && "hierarchy::parent: null node");
        return Policy::parent(node);
    }
    constexpr const node_type* parent(const node_type* node) const noexcept
    {
        assert(node != nullptr && "hierarchy::parent: null node");
        return Policy::parent(node);
    }
    constexpr bool is_root(const node_type* node) const noexcept
    {
        assert(node != nullptr && "hierarchy::is_root: null node");
        return Policy::parent(node) == nullptr;
    }
    constexpr bool contains(const node_type* node) const noexcept
    {
        if (node == nullptr)
            return false;
        for (const node_type* root = m_firstRoot; root != nullptr; root = Policy::next_sibling(root))
        {
            if (contains_in_(root, node))
                return true;
        }
        return false;
    }
    constexpr size_type count_children(const node_type* node) const noexcept
    {
        assert(node != nullptr && "hierarchy::count_children: null node");
        size_type count = 0;
        for (const node_type* child = Policy::first_child(node); child != nullptr; child = Policy::next_sibling(child))
            ++count;
        return count;
    }
public:
    constexpr node_type& front(node_type* node) noexcept
    {
        assert(node != nullptr && "hierarchy::front: null node");
        node_type* child = Policy::first_child(node);
        assert(child != nullptr && "hierarchy::front: no child");
        return *child;
    }
    constexpr const node_type& front(const node_type* node) const noexcept
    {
        assert(node != nullptr && "hierarchy::front: null node");
        const node_type* child = Policy::first_child(node);
        assert(child != nullptr && "hierarchy::front: no child");
        return *child;
    }
    constexpr node_type& back(node_type* node) noexcept
    {
        assert(node != nullptr && "hierarchy::back: null node");
        node_type* child = Policy::last_child(node);
        assert(child != nullptr && "hierarchy::back: no child");
        return *child;
    }
    constexpr const node_type& back(const node_type* node) const noexcept
    {
        assert(node != nullptr && "hierarchy::back: null node");
        const node_type* child = Policy::last_child(node);
        assert(child != nullptr && "hierarchy::back: no child");
        return *child;
    }
    constexpr child_range_t<false> children(node_type* node) noexcept
    {
        assert(node != nullptr && "hierarchy::children: null node");
        return child_range_t<false>{ child_iterator_t<false>{ Policy::first_child(node) }, child_iterator_t<false>{} };
    }
    constexpr child_range_t<true> children(const node_type* node) const noexcept
    {
        assert(node != nullptr && "hierarchy::children: null node");
        return child_range_t<true>{ child_iterator_t<true>{ Policy::first_child(node) }, child_iterator_t<true>{} };
    }
public:
    constexpr void push_back(node_type& child) noexcept
    {
        assert(Policy::parent(&child) == nullptr && "hierarchy::push_back: node already has a parent");
        assert(!is_linked_root_(&child) && "hierarchy::push_back: node is already a root");
        append_root_(&child);
    }
    constexpr void push_front(node_type& child) noexcept
    {
        assert(Policy::parent(&child) == nullptr && "hierarchy::push_front: node already has a parent");
        assert(!is_linked_root_(&child) && "hierarchy::push_front: node is already a root");
        prepend_root_(&child);
    }
    constexpr void push_back(node_type* parent, node_type& child) noexcept
    {
        attach_child_(parent, child, true);
    }
    constexpr void push_front(node_type* parent, node_type& child) noexcept
    {
        attach_child_(parent, child, false);
    }
    constexpr void insert(node_type* pos, node_type* parent, node_type& child)
    {
        assert(Policy::parent(&child) == nullptr && "hierarchy::insert: node already has a parent");
        assert(Policy::first_child(&child) == nullptr && "hierarchy::insert: node must be a leaf");
        assert(!is_ancestor_(&child, parent) && "hierarchy::insert: would create a cycle");
        if (pos == nullptr)
        {
            if (parent == nullptr)
            {
                assert(!is_linked_root_(&child) && "hierarchy::insert: node is already a root");
                append_root_(&child);
            }
            else
            {
                if (is_linked_root_(&child))
                    unlink_root_(&child);
                append_child_(parent, &child);
            }
            return;
        }
        if (parent == nullptr)
            assert(Policy::parent(pos) == nullptr && "hierarchy::insert: pos is not a root");
        else
            assert(Policy::parent(pos) == parent && "hierarchy::insert: pos is not a child of parent");
        assert(&child != pos && "hierarchy::insert: pos is the node to insert");
        if (is_linked_root_(&child))
            unlink_root_(&child);
        link_before_(pos, &child);
    }
    constexpr node_type& extract(node_type& child)
    {
        if (Policy::parent(&child) == nullptr)
        {
            assert(is_linked_root_(&child) && "hierarchy::extract: node is not in the hierarchy");
            return child;
        }
        detach_(&child);
        append_root_(&child);
        return child;
    }
public:
    template <typename Fn>
    constexpr void for_each_preorder(Fn&& fn)
    {
        auto& callable = fn;
        for (node_type* root = m_firstRoot; root != nullptr; root = Policy::next_sibling(root))
            preorder_(root, callable);
    }
    template <typename Fn>
    constexpr void for_each_preorder(Fn&& fn) const
    {
        auto& callable = fn;
        for (const node_type* root = m_firstRoot; root != nullptr; root = Policy::next_sibling(root))
            preorder_(root, callable);
    }
    template <typename Fn>
    constexpr void for_each_postorder(Fn&& fn)
    {
        auto& callable = fn;
        for (node_type* root = m_firstRoot; root != nullptr; root = Policy::next_sibling(root))
            postorder_(root, callable);
    }
    template <typename Fn>
    constexpr void for_each_postorder(Fn&& fn) const
    {
        auto& callable = fn;
        for (const node_type* root = m_firstRoot; root != nullptr; root = Policy::next_sibling(root))
            postorder_(root, callable);
    }
    template <typename Fn>
    constexpr void for_each_breadth_first(Fn&& fn)
    {
        auto& callable = fn;
        for (size_type depth = 0; ; ++depth)
        {
            bool visited = false;
            for (node_type* root = m_firstRoot; root != nullptr; root = Policy::next_sibling(root))
                visited = visit_depth_(root, depth, 0, callable) || visited;
            if (!visited)
                break;
        }
    }
    template <typename Fn>
    constexpr void for_each_breadth_first(Fn&& fn) const
    {
        auto& callable = fn;
        for (size_type depth = 0; ; ++depth)
        {
            bool visited = false;
            for (const node_type* root = m_firstRoot; root != nullptr; root = Policy::next_sibling(root))
                visited = visit_depth_(root, depth, 0, callable) || visited;
            if (!visited)
                break;
        }
    }
    template <typename Fn>
    constexpr void for_each_child(node_type* node, Fn&& fn)
    {
        for (node_type& child : children(node))
            fn(child);
    }
    template <typename Fn>
    constexpr void for_each_child(const node_type* node, Fn&& fn) const
    {
        for (const node_type& child : children(node))
            fn(child);
    }
public:
    constexpr void sort()
    {
        sort(std::less<value_type>{});
    }
    template <typename Compare>
    requires (std::predicate<Compare&, value_type&, value_type&>)
    constexpr void sort(Compare&& cmp)
    {
        auto& compare = cmp;
        sort_roots_(compare);
        for (node_type* root = m_firstRoot; root != nullptr; root = Policy::next_sibling(root))
            sort_subtree_(root, compare);
    }
    constexpr void sort(node_type* parent)
    {
        sort(parent, std::less<value_type>{});
    }
    template <typename Compare>
    requires (std::predicate<Compare&, value_type&, value_type&>)
    constexpr void sort(node_type* parent, Compare&& cmp)
    {
        assert(parent != nullptr && "hierarchy::sort: null parent");
        node_type* first = Policy::first_child(parent);
        if (first == nullptr || Policy::next_sibling(first) == nullptr)
            return;
        auto& compare = cmp;
        node_type* sorted = sort_list_(first, compare);
        node_type* previous = nullptr;
        for (node_type* node = sorted; node != nullptr; node = Policy::next_sibling(node))
        {
            Policy::set_prev_sibling(node, previous);
            previous = node;
        }
        Policy::set_first_child(parent, sorted);
        Policy::set_last_child(parent, previous);
    }
protected:
    template <typename Equal>
    constexpr bool equals_with(const hierarchy_base_t& other, Equal equal) const
    {
        if (m_size != other.m_size)
            return false;
        const node_type* left = m_firstRoot;
        const node_type* right = other.m_firstRoot;
        return equal_list_(left, right, equal);
    }
    constexpr void swap_members_(hierarchy_base_t& other) noexcept
    {
        node_type* firstRoot = m_firstRoot;
        node_type* lastRoot = m_lastRoot;
        const size_type size = m_size;
        m_firstRoot = other.m_firstRoot;
        m_lastRoot = other.m_lastRoot;
        m_size = other.m_size;
        other.m_firstRoot = firstRoot;
        other.m_lastRoot = lastRoot;
        other.m_size = size;
    }
    constexpr void steal_members_(hierarchy_base_t& other) noexcept
    {
        m_firstRoot = other.m_firstRoot;
        m_lastRoot = other.m_lastRoot;
        m_size = other.m_size;
        other.m_firstRoot = nullptr;
        other.m_lastRoot = nullptr;
        other.m_size = 0;
    }
    constexpr node_type* first_direct_(node_type* parent) const noexcept
    {
        return parent == nullptr ? m_firstRoot : Policy::first_child(parent);
    }
    constexpr node_type* last_direct_(node_type* parent) const noexcept
    {
        return parent == nullptr ? m_lastRoot : Policy::last_child(parent);
    }
    template <typename Destroy>
    constexpr size_type erase_subtree_(node_type* node, Destroy&& destroy)
    {
        detach_(node);
        size_type removed = 0;
        for_each_node_postorder_(node, [&](node_type& current) {
            destroy(current);
            ++removed;
        });
        m_size -= removed;
        return removed;
    }
    template <typename Destroy>
    constexpr node_type* erase_promote_(node_type* node, Destroy&& destroy)
    {
        assert(node != nullptr && "hierarchy::erase_promote: null node");
        node_type* parent = Policy::parent(node);
        node_type* prev = Policy::prev_sibling(node);
        node_type* next = Policy::next_sibling(node);
        node_type* first = Policy::first_child(node);
        node_type* last = Policy::last_child(node);
        adopt_children_(parent, first);
        if (first != nullptr)
        {
            Policy::set_prev_sibling(first, prev);
            Policy::set_next_sibling(last, next);
        }
        if (prev != nullptr)
            Policy::set_next_sibling(prev, first != nullptr ? first : next);
        else if (parent != nullptr)
            Policy::set_first_child(parent, first != nullptr ? first : next);
        else
            m_firstRoot = first != nullptr ? first : next;
        if (next != nullptr)
            Policy::set_prev_sibling(next, first != nullptr ? last : prev);
        else if (parent != nullptr)
            Policy::set_last_child(parent, first != nullptr ? last : prev);
        else
            m_lastRoot = first != nullptr ? last : prev;
        Policy::set_parent(node, nullptr);
        Policy::set_first_child(node, nullptr);
        Policy::set_last_child(node, nullptr);
        Policy::set_prev_sibling(node, nullptr);
        Policy::set_next_sibling(node, nullptr);
        destroy(*node);
        --m_size;
        return parent;
    }
    constexpr node_type* extract_children_(node_type* node) noexcept
    {
        assert(node != nullptr && "hierarchy::extract_children: null node");
        node_type* first = Policy::first_child(node);
        if (first == nullptr)
            return node;
        node_type* last = Policy::last_child(node);
        node_type* parent = Policy::parent(node);
        node_type* next = Policy::next_sibling(node);
        adopt_children_(parent, first);
        Policy::set_prev_sibling(first, node);
        Policy::set_next_sibling(last, next);
        Policy::set_next_sibling(node, first);
        Policy::set_first_child(node, nullptr);
        Policy::set_last_child(node, nullptr);
        if (next != nullptr)
            Policy::set_prev_sibling(next, last);
        else if (parent != nullptr)
            Policy::set_last_child(parent, last);
        else
            m_lastRoot = last;
        return node;
    }
    static constexpr void adopt_children_(node_type* parent, node_type* first) noexcept
    {
        for (node_type* child = first; child != nullptr; child = Policy::next_sibling(child))
            Policy::set_parent(child, parent);
    }
    template <typename Destroy>
    constexpr void clear_(Destroy&& destroy)
    {
        node_type* root = m_firstRoot;
        while (root != nullptr)
        {
            node_type* next = Policy::next_sibling(root);
            erase_subtree_(root, destroy);
            root = next;
        }
        m_firstRoot = nullptr;
        m_lastRoot = nullptr;
        m_size = 0;
    }
protected:
    constexpr void attach_child_(node_type* parent, node_type& child, const bool at_back)
    {
        assert(parent != nullptr && "hierarchy::push: null parent");
        assert(Policy::parent(&child) == nullptr && "hierarchy::push: child already has a parent");
        assert(Policy::first_child(&child) == nullptr && "hierarchy::push: child must be a leaf");
        assert(&child != parent && !is_ancestor_(&child, parent) && "hierarchy::push: would create a cycle");
        if (is_linked_root_(&child))
            unlink_root_(&child);
        if (at_back)
            append_child_(parent, &child);
        else
            prepend_child_(parent, &child);
    }
    constexpr void append_root_(node_type* node) noexcept
    {
        Policy::set_parent(node, nullptr);
        Policy::set_prev_sibling(node, m_lastRoot);
        Policy::set_next_sibling(node, nullptr);
        if (m_lastRoot != nullptr)
            Policy::set_next_sibling(m_lastRoot, node);
        else
            m_firstRoot = node;
        m_lastRoot = node;
    }
    constexpr void prepend_root_(node_type* node) noexcept
    {
        Policy::set_parent(node, nullptr);
        Policy::set_prev_sibling(node, nullptr);
        Policy::set_next_sibling(node, m_firstRoot);
        if (m_firstRoot != nullptr)
            Policy::set_prev_sibling(m_firstRoot, node);
        else
            m_lastRoot = node;
        m_firstRoot = node;
    }
    constexpr void unlink_root_(node_type* node) noexcept
    {
        node_type* prev = Policy::prev_sibling(node);
        node_type* next = Policy::next_sibling(node);
        if (prev != nullptr)
            Policy::set_next_sibling(prev, next);
        else
            m_firstRoot = next;
        if (next != nullptr)
            Policy::set_prev_sibling(next, prev);
        else
            m_lastRoot = prev;
        Policy::set_prev_sibling(node, nullptr);
        Policy::set_next_sibling(node, nullptr);
    }
    constexpr void append_child_(node_type* parent, node_type* child) noexcept
    {
        node_type* last = Policy::last_child(parent);
        Policy::set_parent(child, parent);
        Policy::set_prev_sibling(child, last);
        Policy::set_next_sibling(child, nullptr);
        if (last != nullptr)
            Policy::set_next_sibling(last, child);
        else
            Policy::set_first_child(parent, child);
        Policy::set_last_child(parent, child);
    }
    constexpr void prepend_child_(node_type* parent, node_type* child) noexcept
    {
        node_type* first = Policy::first_child(parent);
        Policy::set_parent(child, parent);
        Policy::set_prev_sibling(child, nullptr);
        Policy::set_next_sibling(child, first);
        if (first != nullptr)
            Policy::set_prev_sibling(first, child);
        else
            Policy::set_last_child(parent, child);
        Policy::set_first_child(parent, child);
    }
    constexpr void link_before_(node_type* pos, node_type* child) noexcept
    {
        node_type* prev = Policy::prev_sibling(pos);
        node_type* parent = Policy::parent(pos);
        Policy::set_parent(child, parent);
        Policy::set_prev_sibling(child, prev);
        Policy::set_next_sibling(child, pos);
        if (prev != nullptr)
            Policy::set_next_sibling(prev, child);
        else if (parent != nullptr)
            Policy::set_first_child(parent, child);
        else
            m_firstRoot = child;
        Policy::set_prev_sibling(pos, child);
    }
    constexpr void unlink_child_(node_type* child) noexcept
    {
        node_type* parent = Policy::parent(child);
        if (parent == nullptr)
            return;
        node_type* prev = Policy::prev_sibling(child);
        node_type* next = Policy::next_sibling(child);
        if (prev != nullptr)
            Policy::set_next_sibling(prev, next);
        else
            Policy::set_first_child(parent, next);
        if (next != nullptr)
            Policy::set_prev_sibling(next, prev);
        else
            Policy::set_last_child(parent, prev);
        Policy::set_parent(child, nullptr);
        Policy::set_prev_sibling(child, nullptr);
        Policy::set_next_sibling(child, nullptr);
    }
    constexpr void detach_(node_type* node) noexcept
    {
        if (Policy::parent(node) != nullptr)
            unlink_child_(node);
        else if (is_linked_root_(node))
            unlink_root_(node);
    }
    constexpr bool is_linked_root_(const node_type* node) const noexcept
    {
        return m_firstRoot == node || Policy::prev_sibling(node) != nullptr || Policy::next_sibling(node) != nullptr;
    }
    static constexpr bool is_ancestor_(const node_type* node, const node_type* candidate) noexcept
    {
        const node_type* current = candidate;
        while (current != nullptr)
        {
            if (current == node)
                return true;
            current = Policy::parent(current);
        }
        return false;
    }
    template <typename Fn>
    static constexpr void for_each_node_postorder_(node_type* node, Fn&& fn)
    {
        auto& callable = fn;
        postorder_(node, callable);
    }
private:
    template <typename NodeT>
    static constexpr bool contains_in_(NodeT* node, const node_type* target) noexcept
    {
        if (node == target)
            return true;
        for (NodeT* child = Policy::first_child(node); child != nullptr; child = Policy::next_sibling(child))
        {
            if (contains_in_(child, target))
                return true;
        }
        return false;
    }
    template <typename NodeT, typename Fn>
    static constexpr void preorder_(NodeT* node, Fn& fn)
    {
        fn(*node);
        for (NodeT* child = Policy::first_child(node); child != nullptr; child = Policy::next_sibling(child))
            preorder_(child, fn);
    }
    template <typename NodeT, typename Fn>
    static constexpr void postorder_(NodeT* node, Fn& fn)
    {
        NodeT* child = Policy::first_child(node);
        while (child != nullptr)
        {
            NodeT* next = Policy::next_sibling(child);
            postorder_(child, fn);
            child = next;
        }
        fn(*node);
    }
    template <typename NodeT, typename Fn>
    static constexpr bool visit_depth_(NodeT* node, const size_type target, const size_type depth, Fn& fn)
    {
        if (depth == target)
        {
            fn(*node);
            return true;
        }
        bool visited = false;
        for (NodeT* child = Policy::first_child(node); child != nullptr; child = Policy::next_sibling(child))
            visited = visit_depth_(child, target, depth + 1, fn) || visited;
        return visited;
    }
    template <typename Compare>
    static constexpr node_type* sort_list_(node_type* head, Compare& cmp)
    {
        if (Policy::next_sibling(head) == nullptr)
            return head;
        node_type* slow = head;
        node_type* fast = Policy::next_sibling(head);
        while (fast != nullptr && Policy::next_sibling(fast) != nullptr)
        {
            slow = Policy::next_sibling(slow);
            fast = Policy::next_sibling(Policy::next_sibling(fast));
        }
        node_type* right = Policy::next_sibling(slow);
        Policy::set_next_sibling(slow, nullptr);
        node_type* left = sort_list_(head, cmp);
        right = sort_list_(right, cmp);
        return merge_list_(left, right, cmp);
    }
    template <typename Compare>
    static constexpr node_type* merge_list_(node_type* left, node_type* right, Compare& cmp)
    {
        node_type* merged = nullptr;
        node_type* last = nullptr;
        while (left != nullptr && right != nullptr)
        {
            node_type* chosen = nullptr;
            if (cmp(Policy::value(right), Policy::value(left)))
            {
                chosen = right;
                right = Policy::next_sibling(right);
            }
            else
            {
                chosen = left;
                left = Policy::next_sibling(left);
            }
            if (last != nullptr)
                Policy::set_next_sibling(last, chosen);
            else
                merged = chosen;
            last = chosen;
        }
        node_type* rest = left != nullptr ? left : right;
        if (last != nullptr)
            Policy::set_next_sibling(last, rest);
        else
            merged = rest;
        return merged;
    }
    template <typename Compare>
    constexpr void sort_roots_(Compare& cmp)
    {
        node_type* first = m_firstRoot;
        if (first == nullptr || Policy::next_sibling(first) == nullptr)
            return;
        node_type* sorted = sort_list_(first, cmp);
        node_type* previous = nullptr;
        for (node_type* node = sorted; node != nullptr; node = Policy::next_sibling(node))
        {
            Policy::set_prev_sibling(node, previous);
            previous = node;
        }
        m_firstRoot = sorted;
        m_lastRoot = previous;
    }
    template <typename Compare>
    constexpr void sort_subtree_(node_type* node, Compare& cmp)
    {
        sort(node, cmp);
        for (node_type* child = Policy::first_child(node); child != nullptr; child = Policy::next_sibling(child))
            sort_subtree_(child, cmp);
    }
    template <typename NodeT, typename Equal>
    static constexpr bool equal_list_(NodeT* left, NodeT* right, Equal& equal)
    {
        while (left != nullptr && right != nullptr)
        {
            if (!equal(Policy::value(left), Policy::value(right)))
                return false;
            if (!equal_list_(Policy::first_child(left), Policy::first_child(right), equal))
                return false;
            left = Policy::next_sibling(left);
            right = Policy::next_sibling(right);
        }
        return left == nullptr && right == nullptr;
    }
};
}
}
