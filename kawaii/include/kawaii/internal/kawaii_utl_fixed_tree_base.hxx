// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_INTERNAL_KAWAII_UTL_FIXED_TREE_BASE_HXX
#define KAWAII_INTERNAL_KAWAII_UTL_FIXED_TREE_BASE_HXX
#include "kawaii/internal/kawaii_utl_tree_kernel.hxx"
#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>

namespace kawaii_internal::utl
{
// MARK: fixed_tree_detail
namespace fixed_tree_detail
{
template <typename T>
struct tree_node_T
{
    tree_node_T* left { nullptr };
    tree_node_T* right { nullptr };
    tree_node_T* parent { nullptr };
    unsigned char height { 1 };
    union slot_T
    {
        T value;
        constexpr slot_T() {}
        constexpr ~slot_T() {}
    } slot;
};

// MARK: tree_node_policy
template <typename Node>
struct tree_node_policy
{
    using node_type = Node;
    static constexpr Node* left(Node* node) noexcept { return node->left; }
    static constexpr void set_left(Node* node, Node* value) noexcept { node->left = value; }
    static constexpr Node* right(Node* node) noexcept { return node->right; }
    static constexpr void set_right(Node* node, Node* value) noexcept { node->right = value; }
    static constexpr Node* parent(Node* node) noexcept { return node->parent; }
    static constexpr void set_parent(Node* node, Node* value) noexcept { node->parent = value; }
    static constexpr unsigned char height(const Node* node) noexcept { return node->height; }
    static constexpr void set_height(Node* node, const unsigned char value) noexcept { node->height = value; }
};

template <typename Node>
constexpr Node* min_node_(Node* node) noexcept
{
    return tree_kernel::min_node(tree_node_policy<Node>{}, node);
}

template <typename Node>
constexpr Node* max_node_(Node* node) noexcept
{
    return tree_kernel::max_node(tree_node_policy<Node>{}, node);
}

template <typename Node>
constexpr Node* successor_node_(Node* node) noexcept
{
    return tree_kernel::next_node(tree_node_policy<Node>{}, node);
}

template <typename Node>
constexpr Node* predecessor_node_(Node* node) noexcept
{
    return tree_kernel::prev_node(tree_node_policy<Node>{}, node);
}

struct identity_key_of
{
    template <typename T>
    constexpr const T& operator()(const T& value) const noexcept { return value; }
};

struct first_key_of
{
    template <typename Pair>
    constexpr const auto& operator()(const Pair& value) const noexcept { return value.first; }
};

// MARK: tree_iterator_T
template <typename Tree, bool Const>
class tree_iterator_T final
{
public:
    using iterator_concept = std::bidirectional_iterator_tag;
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = typename Tree::value_type;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<Const, const value_type*, value_type*>;
    using reference = std::conditional_t<Const, const value_type&, value_type&>;
private:
    using node_type = typename Tree::node_type;
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
    using tree_pointer = std::conditional_t<Const, const Tree*, Tree*>;
private:
    node_pointer m_node { nullptr };
    tree_pointer m_tree { nullptr };
public:
    constexpr tree_iterator_T() noexcept = default;
    explicit constexpr tree_iterator_T(node_pointer node, tree_pointer tree) noexcept :
        m_node{ node }, m_tree{ tree } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr tree_iterator_T(const tree_iterator_T<Tree, OtherConst>& other) noexcept :
        m_node{ other.node() }, m_tree{ other.tree() } {}
public:
    constexpr reference operator*() const noexcept { return m_node->slot.value; }
    constexpr pointer operator->() const noexcept { return std::addressof(m_node->slot.value); }
    constexpr tree_iterator_T& operator++() noexcept
    {
        if (m_node != nullptr)
            m_node = successor_node_(m_node);
        return *this;
    }
    constexpr tree_iterator_T operator++(int) noexcept
    {
        tree_iterator_T temp = *this;
        ++(*this);
        return temp;
    }
    constexpr tree_iterator_T& operator--() noexcept
    {
        if (m_node == nullptr)
        {
            if (m_tree != nullptr)
                m_node = max_node_(m_tree->m_root);
        }
        else
            m_node = predecessor_node_(m_node);
        return *this;
    }
    constexpr tree_iterator_T operator--(int) noexcept
    {
        tree_iterator_T temp = *this;
        --(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
    constexpr tree_pointer tree() const noexcept { return m_tree; }
};

template <typename Tree, bool LhsConst, bool RhsConst>
constexpr bool operator==(
    const tree_iterator_T<Tree, LhsConst>& lhs,
    const tree_iterator_T<Tree, RhsConst>& rhs
) noexcept
{
    return lhs.node() == rhs.node();
}

// MARK: tree_T
template <typename Key, typename Value, typename KeyOfValue, typename Compare, bool Multi, size_t Capacity>
class tree_T
{
public:
    using key_type = Key;
    using value_type = Value;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using key_compare = Compare;
    using node_type = tree_node_T<Value>;
    using iterator = tree_iterator_T<tree_T, false>;
    using const_iterator = tree_iterator_T<tree_T, true>;
protected:
    template <typename, bool> friend class tree_iterator_T;
protected:
    node_type m_nodes[Capacity];
    node_type* m_free { nullptr };
    node_type* m_root { nullptr };
    size_type m_size { 0 };
    [[no_unique_address]] Compare m_comp{};
protected:
    static constexpr bool s_trivialDtor = std::is_trivially_destructible_v<value_type>;
protected:
    constexpr tree_T() noexcept { init_(); }
    explicit constexpr tree_T(const Compare& comp) : m_comp{ comp } { init_(); }
    tree_T(const tree_T&) = delete;
    tree_T(tree_T&&) = delete;
    tree_T& operator=(const tree_T&) = delete;
    tree_T& operator=(tree_T&&) = delete;
    constexpr ~tree_T() = default;
protected:
    constexpr void init_() noexcept
    {
        m_free = nullptr;
        m_root = nullptr;
        m_size = 0;
        for (size_type i = Capacity; i > 0; --i)
        {
            node_type* node = &m_nodes[i - 1];
            node->left = m_free;
            node->right = nullptr;
            node->parent = nullptr;
            node->height = 1;
            m_free = node;
        }
    }
    constexpr node_type* take_node_() noexcept
    {
        assert(m_free != nullptr && "fixed_tree_t: node pool exhausted");
        node_type* node = m_free;
        m_free = node->left;
        node->left = nullptr;
        return node;
    }
    constexpr void give_node_(node_type* node) noexcept
    {
        node->left = m_free;
        m_free = node;
    }
    template <typename... Args>
    constexpr node_type* create_node_(Args&&... args)
    {
        node_type* node = take_node_();
        try
        {
            std::construct_at(std::addressof(node->slot.value), std::forward<Args>(args)...);
        }
        catch (...)
        {
            give_node_(node);
            throw;
        }
        node->left = nullptr;
        node->right = nullptr;
        node->parent = nullptr;
        node->height = 1;
        return node;
    }
    static constexpr void destroy_value_(node_type* node) noexcept
    {
        if constexpr (s_trivialDtor)
        {
            (void)node;
        }
        else
        {
            std::destroy_at(std::addressof(node->slot.value));
        }
    }
    static constexpr void destroy_subtree_(node_type* node) noexcept
    {
        while (node != nullptr)
        {
            destroy_subtree_(node->left);
            node_type* right = node->right;
            std::destroy_at(std::addressof(node->slot.value));
            node = right;
        }
    }
    constexpr void clear_() noexcept
    {
        if constexpr (!s_trivialDtor)
            destroy_subtree_(m_root);
        init_();
    }
    static constexpr const key_type& key_of_(const value_type& value) noexcept { return KeyOfValue{}(value); }
    struct key_of_fn
    {
        constexpr const key_type& operator()(const node_type* node) const noexcept
        {
            return key_of_(node->slot.value);
        }
    };
    template <typename KeyArg, typename... Args>
    constexpr std::pair<node_type*, bool> insert_unique_(KeyArg&& key, Args&&... args)
    {
        const key_type& lookup = key;
        const auto location = tree_kernel::locate<true>(
            tree_node_policy<node_type>{}, m_root, lookup, m_comp, key_of_fn{}
        );
        if (location.duplicate != nullptr)
            return { location.duplicate, false };
        assert(m_size < Capacity && "fixed_tree_t::insert_unique_: capacity exceeded");
        node_type* node = create_node_(std::forward<Args>(args)...);
        ++m_size;
        tree_kernel::link_node(
            tree_node_policy<node_type>{}, m_root, node, location.parent, location.goLeft
        );
        return { node, true };
    }
    template <typename KeyArg, typename... Args>
    constexpr node_type* insert_multi_(KeyArg&& key, Args&&... args)
    {
        const key_type& lookup = key;
        const auto location = tree_kernel::locate<false>(
            tree_node_policy<node_type>{}, m_root, lookup, m_comp, key_of_fn{}
        );
        assert(m_size < Capacity && "fixed_tree_t::insert_multi_: capacity exceeded");
        node_type* node = create_node_(std::forward<Args>(args)...);
        ++m_size;
        tree_kernel::link_node(
            tree_node_policy<node_type>{}, m_root, node, location.parent, location.goLeft
        );
        return node;
    }
    constexpr void erase_(node_type* node) noexcept
    {
        assert(node != nullptr && "fixed_tree_t::erase_: invalid node");
        tree_kernel::erase(tree_node_policy<node_type>{}, m_root, node);
        destroy_value_(node);
        give_node_(node);
        --m_size;
    }
    constexpr size_type erase_key_(const key_type& key)
    {
        if constexpr (Multi)
        {
            size_type removed = 0;
            node_type* node = lower_bound_node_(key);
            while (node != nullptr && !m_comp(key, key_of_(node->slot.value)))
            {
                node_type* next = successor_node_(node);
                erase_(node);
                ++removed;
                node = next;
            }
            return removed;
        }
        else
        {
            node_type* node = find_node_(key);
            if (node == nullptr)
                return 0;
            erase_(node);
            return 1;
        }
    }
    constexpr node_type* lower_bound_node_(const key_type& key) const
    {
        return tree_kernel::lower_bound(
            tree_node_policy<node_type>{}, m_root, key, m_comp, key_of_fn{}
        );
    }
    constexpr node_type* upper_bound_node_(const key_type& key) const
    {
        return tree_kernel::upper_bound(
            tree_node_policy<node_type>{}, m_root, key, m_comp, key_of_fn{}
        );
    }
    constexpr node_type* find_node_(const key_type& key) const
    {
        return tree_kernel::find(tree_node_policy<node_type>{}, m_root, key, m_comp, key_of_fn{});
    }
    constexpr size_type count_key_(const key_type& key) const
    {
        if constexpr (Multi)
        {
            size_type result = 0;
            node_type* node = lower_bound_node_(key);
            while (node != nullptr && !m_comp(key, key_of_(node->slot.value)))
            {
                ++result;
                node = successor_node_(node);
            }
            return result;
        }
        else
        {
            return find_node_(key) != nullptr ? 1 : 0;
        }
    }
    constexpr iterator begin_() noexcept { return make_iterator_(min_node_(m_root)); }
    constexpr const_iterator begin_() const noexcept { return make_iterator_(min_node_(m_root)); }
    constexpr iterator end_() noexcept { return make_iterator_(nullptr); }
    constexpr const_iterator end_() const noexcept { return make_iterator_(nullptr); }
    constexpr iterator make_iterator_(node_type* node) noexcept { return iterator{ node, this }; }
    constexpr const_iterator make_iterator_(node_type* node) const noexcept { return const_iterator{ node, this }; }
    static constexpr node_type* node_of_(const_iterator position) noexcept
    {
        return const_cast<node_type*>(position.node());
    }
};

template <typename T, size_t Capacity, typename Compare>
using set_tree_T = tree_T<T, T, identity_key_of, Compare, false, Capacity>;
template <typename T, size_t Capacity, typename Compare>
using multiset_tree_T = tree_T<T, T, identity_key_of, Compare, true, Capacity>;
template <typename Key, typename T, size_t Capacity, typename Compare>
using map_tree_T = tree_T<Key, std::pair<const Key, T>, first_key_of, Compare, false, Capacity>;
template <typename Key, typename T, size_t Capacity, typename Compare>
using multimap_tree_T = tree_T<Key, std::pair<const Key, T>, first_key_of, Compare, true, Capacity>;
}
}

#endif
