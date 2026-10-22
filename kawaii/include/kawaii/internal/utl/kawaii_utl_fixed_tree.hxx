// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
// MARK: fixed_tree_detail
namespace fixed_tree_detail
{
template <typename T>
struct tree_node_t
{
    tree_node_t* left{ nullptr };
    tree_node_t* right{ nullptr };
    tree_node_t* parent{ nullptr };
    unsigned char height{ 1 };
    union slot_t
    {
        T value;
        constexpr slot_t() {}
        constexpr ~slot_t() {}
    } slot;
};

template <typename Node>
constexpr Node* min_node_(Node* node) noexcept
{
    if (node == nullptr)
        return nullptr;
    while (node->left != nullptr)
        node = node->left;
    return node;
}

template <typename Node>
constexpr Node* max_node_(Node* node) noexcept
{
    if (node == nullptr)
        return nullptr;
    while (node->right != nullptr)
        node = node->right;
    return node;
}

template <typename Node>
constexpr Node* successor_node_(Node* node) noexcept
{
    if (node->right != nullptr)
        return min_node_(node->right);
    Node* parent = node->parent;
    while (parent != nullptr && node == parent->right)
    {
        node = parent;
        parent = parent->parent;
    }
    return parent;
}

template <typename Node>
constexpr Node* predecessor_node_(Node* node) noexcept
{
    if (node->left != nullptr)
        return max_node_(node->left);
    Node* parent = node->parent;
    while (parent != nullptr && node == parent->left)
    {
        node = parent;
        parent = parent->parent;
    }
    return parent;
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

// MARK: tree_iterator_t
template <typename Tree, bool Const>
class tree_iterator_t final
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
    node_pointer m_node{ nullptr };
    tree_pointer m_tree{ nullptr };
public:
    constexpr tree_iterator_t() noexcept = default;
    explicit constexpr tree_iterator_t(node_pointer node, tree_pointer tree) noexcept :
        m_node{ node }, m_tree{ tree } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr tree_iterator_t(const tree_iterator_t<Tree, OtherConst>& other) noexcept :
        m_node{ other.node() }, m_tree{ other.tree() } {}
public:
    constexpr reference operator*() const noexcept { return m_node->slot.value; }
    constexpr pointer operator->() const noexcept { return std::addressof(m_node->slot.value); }
    constexpr tree_iterator_t& operator++() noexcept
    {
        if (m_node != nullptr)
            m_node = successor_node_(m_node);
        return *this;
    }
    constexpr tree_iterator_t operator++(int) noexcept
    {
        tree_iterator_t temp = *this;
        ++(*this);
        return temp;
    }
    constexpr tree_iterator_t& operator--() noexcept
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
    constexpr tree_iterator_t operator--(int) noexcept
    {
        tree_iterator_t temp = *this;
        --(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
    constexpr tree_pointer tree() const noexcept { return m_tree; }
};

template <typename Tree, bool LhsConst, bool RhsConst>
constexpr bool operator==(
    const tree_iterator_t<Tree, LhsConst>& lhs,
    const tree_iterator_t<Tree, RhsConst>& rhs
) noexcept
{
    return lhs.node() == rhs.node();
}

// MARK: tree_t
template <typename Key, typename Value, typename KeyOfValue, typename Compare, bool Multi, size_t Capacity>
class tree_t
{
public:
    using key_type = Key;
    using value_type = Value;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;
    using key_compare = Compare;
    using node_type = tree_node_t<Value>;
    using iterator = tree_iterator_t<tree_t, false>;
    using const_iterator = tree_iterator_t<tree_t, true>;
protected:
    template <typename, bool> friend class tree_iterator_t;
protected:
    node_type m_nodes[Capacity];
    node_type* m_free{ nullptr };
    node_type* m_root{ nullptr };
    size_type m_size{ 0 };
    [[no_unique_address]] Compare m_comp{};
protected:
    static constexpr bool s_trivialDtor = std::is_trivially_destructible_v<value_type>;
protected:
    constexpr tree_t() noexcept { init_(); }
    explicit constexpr tree_t(const Compare& comp) : m_comp{ comp } { init_(); }
    tree_t(const tree_t&) = delete;
    tree_t(tree_t&&) = delete;
    tree_t& operator=(const tree_t&) = delete;
    tree_t& operator=(tree_t&&) = delete;
    constexpr ~tree_t() = default;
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
    static constexpr int height_of_(const node_type* node) noexcept
    {
        return node != nullptr ? static_cast<int>(node->height) : 0;
    }
    static constexpr void update_height_(node_type* node) noexcept
    {
        const int left = height_of_(node->left);
        const int right = height_of_(node->right);
        node->height = static_cast<unsigned char>(1 + (left > right ? left : right));
    }
    static constexpr int balance_of_(const node_type* node) noexcept
    {
        return height_of_(node->left) - height_of_(node->right);
    }
    constexpr void replace_child_(node_type* parent, node_type* old_child, node_type* new_child) noexcept
    {
        if (parent == nullptr)
        {
            m_root = new_child;
            return;
        }
        if (parent->left == old_child)
        {
            parent->left = new_child;
            return;
        }
        assert(parent->right == old_child && "fixed_tree_t: broken parent link");
        parent->right = new_child;
    }
    constexpr node_type* rotate_left_(node_type* node) noexcept
    {
        node_type* pivot = node->right;
        node_type* bridge = pivot->left;
        pivot->parent = node->parent;
        replace_child_(node->parent, node, pivot);
        pivot->left = node;
        node->parent = pivot;
        node->right = bridge;
        if (bridge != nullptr)
            bridge->parent = node;
        update_height_(node);
        update_height_(pivot);
        return pivot;
    }
    constexpr node_type* rotate_right_(node_type* node) noexcept
    {
        node_type* pivot = node->left;
        node_type* bridge = pivot->right;
        pivot->parent = node->parent;
        replace_child_(node->parent, node, pivot);
        pivot->right = node;
        node->parent = pivot;
        node->left = bridge;
        if (bridge != nullptr)
            bridge->parent = node;
        update_height_(node);
        update_height_(pivot);
        return pivot;
    }
    constexpr void rebalance_up_(node_type* node) noexcept
    {
        while (node != nullptr)
        {
            update_height_(node);
            const int balance = balance_of_(node);
            if (balance > 1)
            {
                if (balance_of_(node->left) < 0)
                    rotate_left_(node->left);
                node = rotate_right_(node);
            }
            else if (balance < -1)
            {
                if (balance_of_(node->right) > 0)
                    rotate_right_(node->right);
                node = rotate_left_(node);
            }
            node = node->parent;
        }
    }
    constexpr void link_node_(node_type* node, node_type* parent, const bool go_left) noexcept
    {
        node->parent = parent;
        if (parent == nullptr)
            m_root = node;
        else if (go_left)
            parent->left = node;
        else
            parent->right = node;
        ++m_size;
        rebalance_up_(parent);
    }
    static constexpr const key_type& key_of_(const value_type& value) noexcept { return KeyOfValue{}(value); }
    template <typename KeyArg, typename... Args>
    constexpr std::pair<node_type*, bool> insert_unique_(KeyArg&& key, Args&&... args)
    {
        const key_type& lookup = key;
        node_type* parent = nullptr;
        node_type* position = m_root;
        bool go_left = false;
        while (position != nullptr)
        {
            parent = position;
            const key_type& other = key_of_(position->slot.value);
            if (m_comp(lookup, other))
            {
                go_left = true;
                position = position->left;
            }
            else if (m_comp(other, lookup))
            {
                go_left = false;
                position = position->right;
            }
            else
            {
                return { position, false };
            }
        }
        assert(m_size < Capacity && "fixed_tree_t::insert_unique_: capacity exceeded");
        node_type* node = create_node_(std::forward<Args>(args)...);
        link_node_(node, parent, go_left);
        return { node, true };
    }
    template <typename KeyArg, typename... Args>
    constexpr node_type* insert_multi_(KeyArg&& key, Args&&... args)
    {
        const key_type& lookup = key;
        node_type* parent = nullptr;
        node_type* position = m_root;
        bool go_left = false;
        while (position != nullptr)
        {
            parent = position;
            go_left = m_comp(lookup, key_of_(position->slot.value));
            position = go_left ? position->left : position->right;
        }
        assert(m_size < Capacity && "fixed_tree_t::insert_multi_: capacity exceeded");
        node_type* node = create_node_(std::forward<Args>(args)...);
        link_node_(node, parent, go_left);
        return node;
    }
    constexpr void erase_(node_type* node) noexcept
    {
        assert(node != nullptr && "fixed_tree_t::erase_: invalid node");
        node_type* start = nullptr;
        if (node->left == nullptr || node->right == nullptr)
        {
            node_type* child = node->left != nullptr ? node->left : node->right;
            node_type* parent = node->parent;
            replace_child_(parent, node, child);
            if (child != nullptr)
                child->parent = parent;
            start = parent;
        }
        else
        {
            node_type* successor = min_node_(node->right);
            if (successor->parent == node)
            {
                start = successor;
            }
            else
            {
                successor->parent->left = successor->right;
                if (successor->right != nullptr)
                    successor->right->parent = successor->parent;
                start = successor->parent;
                successor->right = node->right;
                successor->right->parent = successor;
            }
            successor->left = node->left;
            successor->left->parent = successor;
            successor->parent = node->parent;
            replace_child_(node->parent, node, successor);
        }
        node->left = nullptr;
        node->right = nullptr;
        node->parent = nullptr;
        destroy_value_(node);
        give_node_(node);
        --m_size;
        rebalance_up_(start);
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
        node_type* result = nullptr;
        node_type* node = m_root;
        while (node != nullptr)
        {
            if (!m_comp(key_of_(node->slot.value), key))
            {
                result = node;
                node = node->left;
            }
            else
            {
                node = node->right;
            }
        }
        return result;
    }
    constexpr node_type* upper_bound_node_(const key_type& key) const
    {
        node_type* result = nullptr;
        node_type* node = m_root;
        while (node != nullptr)
        {
            if (m_comp(key, key_of_(node->slot.value)))
            {
                result = node;
                node = node->left;
            }
            else
            {
                node = node->right;
            }
        }
        return result;
    }
    constexpr node_type* find_node_(const key_type& key) const
    {
        node_type* node = lower_bound_node_(key);
        if (node != nullptr && !m_comp(key, key_of_(node->slot.value)))
            return node;
        return nullptr;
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
using set_tree_t = tree_t<T, T, identity_key_of, Compare, false, Capacity>;

template <typename T, size_t Capacity, typename Compare>
using multiset_tree_t = tree_t<T, T, identity_key_of, Compare, true, Capacity>;

template <typename Key, typename T, size_t Capacity, typename Compare>
using map_tree_t = tree_t<Key, std::pair<const Key, T>, first_key_of, Compare, false, Capacity>;

template <typename Key, typename T, size_t Capacity, typename Compare>
using multimap_tree_t = tree_t<Key, std::pair<const Key, T>, first_key_of, Compare, true, Capacity>;
}

// MARK: fixed_set_t
template <typename T, size_t Capacity, typename Compare = std::less<T> >
class fixed_set_t final : private fixed_tree_detail::set_tree_t<T, Capacity, Compare>
{
    using base_type = fixed_tree_detail::set_tree_t<T, Capacity, Compare>;
    static_assert(Capacity > 0, "fixed_set_t capacity must be greater than 0");
    static_assert(std::destructible<T>, "fixed_set_t requires a destructible element type");
    static_assert(!std::is_const_v<T>, "fixed_set_t requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "fixed_set_t requires an object type");
public:
    using key_type = typename base_type::key_type;
    using value_type = typename base_type::value_type;
    using size_type = typename base_type::size_type;
    using difference_type = typename base_type::difference_type;
    using key_compare = typename base_type::key_compare;
    using value_compare = Compare;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = typename base_type::iterator;
    using const_iterator = typename base_type::const_iterator;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
private:
    using node_type = typename base_type::node_type;
    static constexpr bool s_nothrowMove = std::is_nothrow_move_constructible_v<value_type>;
public:
    constexpr fixed_set_t() noexcept = default;
    explicit constexpr fixed_set_t(const Compare& comp) : base_type{ comp } {}
    template <std::input_iterator InputIt>
    constexpr fixed_set_t(InputIt first, InputIt last)
    {
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    template <std::input_iterator InputIt>
    constexpr fixed_set_t(InputIt first, InputIt last, const Compare& comp) : base_type{ comp }
    {
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    constexpr fixed_set_t(std::initializer_list<value_type> values) : fixed_set_t(values.begin(), values.end()) {}
    constexpr fixed_set_t(std::initializer_list<value_type> values, const Compare& comp)
        : fixed_set_t(values.begin(), values.end(), comp) {}
    constexpr fixed_set_t(const fixed_set_t& other)
    requires (std::copy_constructible<value_type>) : base_type{ other.m_comp }
    {
        try
        {
            insert(other.begin(), other.end());
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    constexpr fixed_set_t(fixed_set_t&& other) noexcept (s_nothrowMove) : base_type{ other.m_comp }
    {
        if constexpr (!s_nothrowMove)
        {
            try
            {
                move_from_(other);
            }
            catch (...)
            {
                this->clear_();
                throw;
            }
        }
        else
        {
            move_from_(other);
        }
    }
    constexpr ~fixed_set_t()
    {
        if constexpr (!std::is_trivially_destructible_v<value_type>)
            this->clear_();
    }
public:
    constexpr fixed_set_t& operator=(const fixed_set_t& other)
    requires (std::copy_constructible<value_type>)
    {
        if (this != &other)
        {
            this->clear_();
            this->m_comp = other.m_comp;
            try
            {
                insert(other.begin(), other.end());
            }
            catch (...)
            {
                this->clear_();
                throw;
            }
        }
        return *this;
    }
    constexpr fixed_set_t& operator=(fixed_set_t&& other) noexcept (s_nothrowMove)
    {
        if (this != &other)
        {
            this->clear_();
            this->m_comp = other.m_comp;
            if constexpr (!s_nothrowMove)
            {
                try
                {
                    move_from_(other);
                }
                catch (...)
                {
                    this->clear_();
                    throw;
                }
            }
            else
            {
                move_from_(other);
            }
        }
        return *this;
    }
public:
    constexpr iterator begin() noexcept { return this->begin_(); }
    constexpr const_iterator begin() const noexcept { return this->begin_(); }
    constexpr const_iterator cbegin() const noexcept { return this->begin_(); }
    constexpr iterator end() noexcept { return this->end_(); }
    constexpr const_iterator end() const noexcept { return this->end_(); }
    constexpr const_iterator cend() const noexcept { return this->end_(); }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator{ end() }; }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{ end() }; }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator{ cend() }; }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator{ cbegin() }; }
public:
    constexpr bool empty() const noexcept { return this->m_size == 0; }
    constexpr size_type size() const noexcept { return this->m_size; }
    constexpr size_type capacity() const noexcept { return Capacity; }
    constexpr size_type max_size() const noexcept { return Capacity; }
    constexpr key_compare key_comp() const { return this->m_comp; }
    constexpr value_compare value_comp() const { return this->m_comp; }
public:
    constexpr void clear() noexcept { this->clear_(); }
    constexpr std::pair<iterator, bool> insert(const_reference value)
    {
        const auto result = this->insert_unique_(value, value);
        return { this->make_iterator_(result.first), result.second };
    }
    constexpr std::pair<iterator, bool> insert(value_type&& value)
    {
        const auto result = this->insert_unique_(value, std::move(value));
        return { this->make_iterator_(result.first), result.second };
    }
    template <std::input_iterator InputIt>
    constexpr void insert(InputIt first, InputIt last)
    {
        for (; first != last; ++first)
            insert(*first);
    }
    constexpr void insert(std::initializer_list<value_type> values) { insert(values.begin(), values.end()); }
    template <typename... Args>
    constexpr std::pair<iterator, bool> emplace(Args&&... args)
    {
        auto value = value_type(std::forward<Args>(args)...);
        return insert(std::move(value));
    }
    constexpr iterator erase(const_iterator position)
    {
        node_type* node = this->node_of_(position);
        assert(node != nullptr && "fixed_set_t::erase: invalid position");
        node_type* next = fixed_tree_detail::successor_node_(node);
        this->erase_(node);
        return this->make_iterator_(next);
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        node_type* stop = this->node_of_(last);
        node_type* node = this->node_of_(first);
        while (node != stop)
        {
            node_type* next = fixed_tree_detail::successor_node_(node);
            this->erase_(node);
            node = next;
        }
        return this->make_iterator_(stop);
    }
    constexpr size_type erase(const key_type& key) { return this->erase_key_(key); }
public:
    constexpr iterator find(const key_type& key) { return this->make_iterator_(this->find_node_(key)); }
    constexpr const_iterator find(const key_type& key) const { return this->make_iterator_(this->find_node_(key)); }
    constexpr bool contains(const key_type& key) const { return this->find_node_(key) != nullptr; }
    constexpr size_type count(const key_type& key) const { return this->count_key_(key); }
    constexpr iterator lower_bound(const key_type& key) { return this->make_iterator_(this->lower_bound_node_(key)); }
    constexpr const_iterator lower_bound(const key_type& key) const
    {
        return this->make_iterator_(this->lower_bound_node_(key));
    }
    constexpr iterator upper_bound(const key_type& key) { return this->make_iterator_(this->upper_bound_node_(key)); }
    constexpr const_iterator upper_bound(const key_type& key) const
    {
        return this->make_iterator_(this->upper_bound_node_(key));
    }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key)
    {
        return
        {
            this->make_iterator_(this->lower_bound_node_(key)),
            this->make_iterator_(this->upper_bound_node_(key))
        };
    }
    constexpr std::pair<const_iterator, const_iterator> equal_range(const key_type& key) const
    {
        return
        {
            this->make_iterator_(this->lower_bound_node_(key)),
            this->make_iterator_(this->upper_bound_node_(key))
        };
    }
public:
    constexpr void swap(fixed_set_t& other) noexcept (s_nothrowMove)
    {
        if (this == &other)
            return;
        fixed_set_t temp{ std::move(other) };
        other = std::move(*this);
        *this = std::move(temp);
    }
private:
    constexpr void move_from_(fixed_set_t& other)
    {
        for (iterator it = other.begin(); it != other.end(); ++it)
            insert(std::move(*it));
        other.clear();
    }
};

template <typename T, size_t Capacity, typename Compare>
constexpr bool operator==(
    const fixed_set_t<T, Capacity, Compare>& lhs,
    const fixed_set_t<T, Capacity, Compare>& rhs
)
{
    if (lhs.size() != rhs.size())
        return false;
    return std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

template <typename T, size_t Capacity, typename Compare>
requires (requires (const T& a, const T& b) { a <=> b; })
constexpr auto operator<=>(
    const fixed_set_t<T, Capacity, Compare>& lhs,
    const fixed_set_t<T, Capacity, Compare>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, size_t Capacity, typename Compare>
constexpr void swap(fixed_set_t<T, Capacity, Compare>& lhs, fixed_set_t<T, Capacity, Compare>& rhs)
noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

// MARK: fixed_multiset_t
template <typename T, size_t Capacity, typename Compare = std::less<T> >
class fixed_multiset_t final : private fixed_tree_detail::multiset_tree_t<T, Capacity, Compare>
{
    using base_type = fixed_tree_detail::multiset_tree_t<T, Capacity, Compare>;
    static_assert(Capacity > 0, "fixed_multiset_t capacity must be greater than 0");
    static_assert(std::destructible<T>, "fixed_multiset_t requires a destructible element type");
    static_assert(!std::is_const_v<T>, "fixed_multiset_t requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "fixed_multiset_t requires an object type");
public:
    using key_type = typename base_type::key_type;
    using value_type = typename base_type::value_type;
    using size_type = typename base_type::size_type;
    using difference_type = typename base_type::difference_type;
    using key_compare = typename base_type::key_compare;
    using value_compare = Compare;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = typename base_type::iterator;
    using const_iterator = typename base_type::const_iterator;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
private:
    using node_type = typename base_type::node_type;
    static constexpr bool s_nothrowMove = std::is_nothrow_move_constructible_v<value_type>;
public:
    constexpr fixed_multiset_t() noexcept = default;
    explicit constexpr fixed_multiset_t(const Compare& comp) : base_type{ comp } {}
    template <std::input_iterator InputIt>
    constexpr fixed_multiset_t(InputIt first, InputIt last)
    {
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    template <std::input_iterator InputIt>
    constexpr fixed_multiset_t(InputIt first, InputIt last, const Compare& comp) : base_type{ comp }
    {
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    constexpr fixed_multiset_t(std::initializer_list<value_type> values) : fixed_multiset_t(values.begin(), values.end()) {}
    constexpr fixed_multiset_t(std::initializer_list<value_type> values, const Compare& comp)
        : fixed_multiset_t(values.begin(), values.end(), comp) {}
    constexpr fixed_multiset_t(const fixed_multiset_t& other)
    requires (std::copy_constructible<value_type>) : base_type{ other.m_comp }
    {
        try
        {
            insert(other.begin(), other.end());
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    constexpr fixed_multiset_t(fixed_multiset_t&& other) noexcept (s_nothrowMove) : base_type{ other.m_comp }
    {
        if constexpr (!s_nothrowMove)
        {
            try
            {
                move_from_(other);
            }
            catch (...)
            {
                this->clear_();
                throw;
            }
        }
        else
        {
            move_from_(other);
        }
    }
    constexpr ~fixed_multiset_t()
    {
        if constexpr (!std::is_trivially_destructible_v<value_type>)
            this->clear_();
    }
public:
    constexpr fixed_multiset_t& operator=(const fixed_multiset_t& other)
    requires (std::copy_constructible<value_type>)
    {
        if (this != &other)
        {
            this->clear_();
            this->m_comp = other.m_comp;
            try
            {
                insert(other.begin(), other.end());
            }
            catch (...)
            {
                this->clear_();
                throw;
            }
        }
        return *this;
    }
    constexpr fixed_multiset_t& operator=(fixed_multiset_t&& other) noexcept (s_nothrowMove)
    {
        if (this != &other)
        {
            this->clear_();
            this->m_comp = other.m_comp;
            if constexpr (!s_nothrowMove)
            {
                try
                {
                    move_from_(other);
                }
                catch (...)
                {
                    this->clear_();
                    throw;
                }
            }
            else
            {
                move_from_(other);
            }
        }
        return *this;
    }
public:
    constexpr iterator begin() noexcept { return this->begin_(); }
    constexpr const_iterator begin() const noexcept { return this->begin_(); }
    constexpr const_iterator cbegin() const noexcept { return this->begin_(); }
    constexpr iterator end() noexcept { return this->end_(); }
    constexpr const_iterator end() const noexcept { return this->end_(); }
    constexpr const_iterator cend() const noexcept { return this->end_(); }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator{ end() }; }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{ end() }; }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator{ cend() }; }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator{ cbegin() }; }
public:
    constexpr bool empty() const noexcept { return this->m_size == 0; }
    constexpr size_type size() const noexcept { return this->m_size; }
    constexpr size_type capacity() const noexcept { return Capacity; }
    constexpr size_type max_size() const noexcept { return Capacity; }
    constexpr key_compare key_comp() const { return this->m_comp; }
    constexpr value_compare value_comp() const { return this->m_comp; }
public:
    constexpr void clear() noexcept { this->clear_(); }
    constexpr iterator insert(const_reference value) { return this->make_iterator_(this->insert_multi_(value, value)); }
    constexpr iterator insert(value_type&& value)
    {
        return this->make_iterator_(this->insert_multi_(value, std::move(value)));
    }
    template <std::input_iterator InputIt>
    constexpr void insert(InputIt first, InputIt last)
    {
        for (; first != last; ++first)
            insert(*first);
    }
    constexpr void insert(std::initializer_list<value_type> values) { insert(values.begin(), values.end()); }
    template <typename... Args>
    constexpr iterator emplace(Args&&... args)
    {
        auto value = value_type(std::forward<Args>(args)...);
        return insert(std::move(value));
    }
    constexpr iterator erase(const_iterator position)
    {
        node_type* node = this->node_of_(position);
        assert(node != nullptr && "fixed_multiset_t::erase: invalid position");
        node_type* next = fixed_tree_detail::successor_node_(node);
        this->erase_(node);
        return this->make_iterator_(next);
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        node_type* stop = this->node_of_(last);
        node_type* node = this->node_of_(first);
        while (node != stop)
        {
            node_type* next = fixed_tree_detail::successor_node_(node);
            this->erase_(node);
            node = next;
        }
        return this->make_iterator_(stop);
    }
    constexpr size_type erase(const key_type& key) { return this->erase_key_(key); }
public:
    constexpr iterator find(const key_type& key) { return this->make_iterator_(this->find_node_(key)); }
    constexpr const_iterator find(const key_type& key) const { return this->make_iterator_(this->find_node_(key)); }
    constexpr bool contains(const key_type& key) const { return this->find_node_(key) != nullptr; }
    constexpr size_type count(const key_type& key) const { return this->count_key_(key); }
    constexpr iterator lower_bound(const key_type& key) { return this->make_iterator_(this->lower_bound_node_(key)); }
    constexpr const_iterator lower_bound(const key_type& key) const
    {
        return this->make_iterator_(this->lower_bound_node_(key));
    }
    constexpr iterator upper_bound(const key_type& key) { return this->make_iterator_(this->upper_bound_node_(key)); }
    constexpr const_iterator upper_bound(const key_type& key) const
    {
        return this->make_iterator_(this->upper_bound_node_(key));
    }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key)
    {
        return
        {
            this->make_iterator_(this->lower_bound_node_(key)),
            this->make_iterator_(this->upper_bound_node_(key))
        };
    }
    constexpr std::pair<const_iterator, const_iterator> equal_range(const key_type& key) const
    {
        return
        {
            this->make_iterator_(this->lower_bound_node_(key)),
            this->make_iterator_(this->upper_bound_node_(key))
        };
    }
public:
    constexpr void swap(fixed_multiset_t& other) noexcept (s_nothrowMove)
    {
        if (this == &other)
            return;
        fixed_multiset_t temp{ std::move(other) };
        other = std::move(*this);
        *this = std::move(temp);
    }
private:
    constexpr void move_from_(fixed_multiset_t& other)
    {
        for (iterator it = other.begin(); it != other.end(); ++it)
            insert(std::move(*it));
        other.clear();
    }
};

template <typename T, size_t Capacity, typename Compare>
constexpr bool operator==(
    const fixed_multiset_t<T, Capacity, Compare>& lhs,
    const fixed_multiset_t<T, Capacity, Compare>& rhs
)
{
    if (lhs.size() != rhs.size())
        return false;
    return std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

template <typename T, size_t Capacity, typename Compare>
requires (requires (const T& a, const T& b) { a <=> b; })
constexpr auto operator<=>(
    const fixed_multiset_t<T, Capacity, Compare>& lhs,
    const fixed_multiset_t<T, Capacity, Compare>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename T, size_t Capacity, typename Compare>
constexpr void swap(fixed_multiset_t<T, Capacity, Compare>& lhs, fixed_multiset_t<T, Capacity, Compare>& rhs)
noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

// MARK: fixed_map_t
template <typename Key, typename T, size_t Capacity, typename Compare = std::less<Key> >
class fixed_map_t final : private fixed_tree_detail::map_tree_t<Key, T, Capacity, Compare>
{
    using base_type = fixed_tree_detail::map_tree_t<Key, T, Capacity, Compare>;
    static_assert(Capacity > 0, "fixed_map_t capacity must be greater than 0");
    static_assert(
        std::destructible<Key> && std::destructible<T>,
        "fixed_map_t requires destructible key and mapped types"
    );
    static_assert(!std::is_const_v<Key>, "fixed_map_t requires a non-const key type");
    static_assert(!std::is_reference_v<Key> && !std::is_reference_v<T>, "fixed_map_t requires object types");
public:
    using key_type = Key;
    using mapped_type = T;
    using value_type = std::pair<const Key, T>;
    using size_type = typename base_type::size_type;
    using difference_type = typename base_type::difference_type;
    using key_compare = typename base_type::key_compare;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = typename base_type::iterator;
    using const_iterator = typename base_type::const_iterator;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    class value_compare
    {
        friend class fixed_map_t;
    private:
        Compare m_comp;
        explicit constexpr value_compare(const Compare& comp) : m_comp{ comp } {}
    public:
        constexpr bool operator()(const value_type& lhs, const value_type& rhs) const
        {
            return m_comp(lhs.first, rhs.first);
        }
    };
private:
    using node_type = typename base_type::node_type;
    static constexpr bool s_nothrowMove = std::is_nothrow_move_constructible_v<value_type>;
public:
    constexpr fixed_map_t() noexcept = default;
    explicit constexpr fixed_map_t(const Compare& comp) : base_type{ comp } {}
    template <std::input_iterator InputIt>
    constexpr fixed_map_t(InputIt first, InputIt last)
    {
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    template <std::input_iterator InputIt>
    constexpr fixed_map_t(InputIt first, InputIt last, const Compare& comp) : base_type{ comp }
    {
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    constexpr fixed_map_t(std::initializer_list<value_type> values) : fixed_map_t(values.begin(), values.end()) {}
    constexpr fixed_map_t(std::initializer_list<value_type> values, const Compare& comp)
        : fixed_map_t(values.begin(), values.end(), comp) {}
    constexpr fixed_map_t(const fixed_map_t& other)
    requires (std::copy_constructible<value_type>) : base_type{ other.m_comp }
    {
        try
        {
            insert(other.begin(), other.end());
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    constexpr fixed_map_t(fixed_map_t&& other) noexcept (s_nothrowMove) : base_type{ other.m_comp }
    {
        if constexpr (!s_nothrowMove)
        {
            try
            {
                move_from_(other);
            }
            catch (...)
            {
                this->clear_();
                throw;
            }
        }
        else
        {
            move_from_(other);
        }
    }
    constexpr ~fixed_map_t()
    {
        if constexpr (!std::is_trivially_destructible_v<value_type>)
            this->clear_();
    }
public:
    constexpr fixed_map_t& operator=(const fixed_map_t& other)
    requires (std::copy_constructible<value_type>)
    {
        if (this != &other)
        {
            this->clear_();
            this->m_comp = other.m_comp;
            try
            {
                insert(other.begin(), other.end());
            }
            catch (...)
            {
                this->clear_();
                throw;
            }
        }
        return *this;
    }
    constexpr fixed_map_t& operator=(fixed_map_t&& other) noexcept (s_nothrowMove)
    {
        if (this != &other)
        {
            this->clear_();
            this->m_comp = other.m_comp;
            if constexpr (!s_nothrowMove)
            {
                try
                {
                    move_from_(other);
                }
                catch (...)
                {
                    this->clear_();
                    throw;
                }
            }
            else
            {
                move_from_(other);
            }
        }
        return *this;
    }
public:
    constexpr iterator begin() noexcept { return this->begin_(); }
    constexpr const_iterator begin() const noexcept { return this->begin_(); }
    constexpr const_iterator cbegin() const noexcept { return this->begin_(); }
    constexpr iterator end() noexcept { return this->end_(); }
    constexpr const_iterator end() const noexcept { return this->end_(); }
    constexpr const_iterator cend() const noexcept { return this->end_(); }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator{ end() }; }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{ end() }; }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator{ cend() }; }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator{ cbegin() }; }
public:
    constexpr bool empty() const noexcept { return this->m_size == 0; }
    constexpr size_type size() const noexcept { return this->m_size; }
    constexpr size_type capacity() const noexcept { return Capacity; }
    constexpr size_type max_size() const noexcept { return Capacity; }
    constexpr key_compare key_comp() const { return this->m_comp; }
    constexpr value_compare value_comp() const { return value_compare{ this->m_comp }; }
public:
    constexpr void clear() noexcept { this->clear_(); }
    constexpr std::pair<iterator, bool> insert(const_reference value)
    {
        const auto result = this->insert_unique_(value.first, value);
        return { this->make_iterator_(result.first), result.second };
    }
    constexpr std::pair<iterator, bool> insert(value_type&& value)
    {
        const auto result = this->insert_unique_(value.first, std::move(value));
        return { this->make_iterator_(result.first), result.second };
    }
    template <std::input_iterator InputIt>
    constexpr void insert(InputIt first, InputIt last)
    {
        for (; first != last; ++first)
            insert(*first);
    }
    constexpr void insert(std::initializer_list<value_type> values) { insert(values.begin(), values.end()); }
    template <typename... Args>
    constexpr std::pair<iterator, bool> emplace(Args&&... args)
    {
        auto value = value_type(std::forward<Args>(args)...);
        return insert(std::move(value));
    }
    template <typename... Args>
    constexpr std::pair<iterator, bool> try_emplace(const key_type& key, Args&&... args)
    {
        return try_emplace_impl_(key, std::forward<Args>(args)...);
    }
    template <typename... Args>
    constexpr std::pair<iterator, bool> try_emplace(key_type&& key, Args&&... args)
    {
        return try_emplace_impl_(std::move(key), std::forward<Args>(args)...);
    }
    template <typename M>
    requires (std::is_assignable_v<mapped_type&, M&&>)
    constexpr std::pair<iterator, bool> insert_or_assign(const key_type& key, M&& obj)
    {
        return insert_or_assign_impl_(key, std::forward<M>(obj));
    }
    template <typename M>
    requires (std::is_assignable_v<mapped_type&, M&&>)
    constexpr std::pair<iterator, bool> insert_or_assign(key_type&& key, M&& obj)
    {
        return insert_or_assign_impl_(std::move(key), std::forward<M>(obj));
    }
    constexpr mapped_type& operator[](const key_type& key)
    requires (std::default_initializable<mapped_type>)
    {
        node_type* node = this->find_node_(key);
        if (node != nullptr)
            return node->slot.value.second;
        const auto result = this->insert_unique_(
            key,
            std::piecewise_construct,
            std::forward_as_tuple(key),
            std::tuple<>{}
        );
        return result.first->slot.value.second;
    }
    constexpr mapped_type& operator[](key_type&& key)
    requires (std::default_initializable<mapped_type>)
    {
        node_type* node = this->find_node_(key);
        if (node != nullptr)
            return node->slot.value.second;
        const auto result = this->insert_unique_(
            key,
            std::piecewise_construct,
            std::forward_as_tuple(std::move(key)),
            std::tuple<>{}
        );
        return result.first->slot.value.second;
    }
    constexpr mapped_type& at(const key_type& key)
    {
        node_type* node = this->find_node_(key);
        if (node == nullptr)
            throw std::out_of_range("fixed_map_t::at: key not found");
        return node->slot.value.second;
    }
    constexpr const mapped_type& at(const key_type& key) const
    {
        node_type* node = this->find_node_(key);
        if (node == nullptr)
            throw std::out_of_range("fixed_map_t::at: key not found");
        return node->slot.value.second;
    }
    constexpr iterator erase(const_iterator position)
    {
        node_type* node = this->node_of_(position);
        assert(node != nullptr && "fixed_map_t::erase: invalid position");
        node_type* next = fixed_tree_detail::successor_node_(node);
        this->erase_(node);
        return this->make_iterator_(next);
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        node_type* stop = this->node_of_(last);
        node_type* node = this->node_of_(first);
        while (node != stop)
        {
            node_type* next = fixed_tree_detail::successor_node_(node);
            this->erase_(node);
            node = next;
        }
        return this->make_iterator_(stop);
    }
    constexpr size_type erase(const key_type& key) { return this->erase_key_(key); }
public:
    constexpr iterator find(const key_type& key) { return this->make_iterator_(this->find_node_(key)); }
    constexpr const_iterator find(const key_type& key) const { return this->make_iterator_(this->find_node_(key)); }
    constexpr bool contains(const key_type& key) const { return this->find_node_(key) != nullptr; }
    constexpr size_type count(const key_type& key) const { return this->count_key_(key); }
    constexpr iterator lower_bound(const key_type& key) { return this->make_iterator_(this->lower_bound_node_(key)); }
    constexpr const_iterator lower_bound(const key_type& key) const
    {
        return this->make_iterator_(this->lower_bound_node_(key));
    }
    constexpr iterator upper_bound(const key_type& key) { return this->make_iterator_(this->upper_bound_node_(key)); }
    constexpr const_iterator upper_bound(const key_type& key) const
    {
        return this->make_iterator_(this->upper_bound_node_(key));
    }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key)
    {
        return
        {
            this->make_iterator_(this->lower_bound_node_(key)),
            this->make_iterator_(this->upper_bound_node_(key))
        };
    }
    constexpr std::pair<const_iterator, const_iterator> equal_range(const key_type& key) const
    {
        return
        {
            this->make_iterator_(this->lower_bound_node_(key)),
            this->make_iterator_(this->upper_bound_node_(key))
        };
    }
public:
    constexpr void swap(fixed_map_t& other) noexcept (s_nothrowMove)
    {
        if (this == &other)
            return;
        fixed_map_t temp{ std::move(other) };
        other = std::move(*this);
        *this = std::move(temp);
    }
private:
    template <typename KeyArg, typename... Args>
    constexpr std::pair<iterator, bool> try_emplace_impl_(KeyArg&& key, Args&&... args)
    {
        node_type* node = this->find_node_(key);
        if (node != nullptr)
            return { this->make_iterator_(node), false };
        const auto result = this->insert_unique_(
            key,
            std::piecewise_construct,
            std::forward_as_tuple(std::forward<KeyArg>(key)),
            std::forward_as_tuple(std::forward<Args>(args)...)
        );
        return { this->make_iterator_(result.first), result.second };
    }
    template <typename KeyArg, typename M>
    constexpr std::pair<iterator, bool> insert_or_assign_impl_(KeyArg&& key, M&& obj)
    {
        node_type* node = this->find_node_(key);
        if (node != nullptr)
        {
            node->slot.value.second = std::forward<M>(obj);
            return { this->make_iterator_(node), false };
        }
        const auto result = this->insert_unique_(
            key,
            std::piecewise_construct,
            std::forward_as_tuple(std::forward<KeyArg>(key)),
            std::forward_as_tuple(std::forward<M>(obj))
        );
        return { this->make_iterator_(result.first), result.second };
    }
    constexpr void move_from_(fixed_map_t& other)
    {
        for (iterator it = other.begin(); it != other.end(); ++it)
            insert(std::move(*it));
        other.clear();
    }
};

template <typename Key, typename T, size_t Capacity, typename Compare>
constexpr bool operator==(
    const fixed_map_t<Key, T, Capacity, Compare>& lhs,
    const fixed_map_t<Key, T, Capacity, Compare>& rhs
)
{
    if (lhs.size() != rhs.size())
        return false;
    return std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

template <typename Key, typename T, size_t Capacity, typename Compare>
requires (requires (const std::pair<const Key, T>& a, const std::pair<const Key, T>& b) { a <=> b; })
constexpr auto operator<=>(
    const fixed_map_t<Key, T, Capacity, Compare>& lhs,
    const fixed_map_t<Key, T, Capacity, Compare>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename Key, typename T, size_t Capacity, typename Compare>
constexpr void swap(
    fixed_map_t<Key, T, Capacity, Compare>& lhs,
    fixed_map_t<Key, T, Capacity, Compare>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

// MARK: fixed_multimap_t
template <typename Key, typename T, size_t Capacity, typename Compare = std::less<Key> >
class fixed_multimap_t final : private fixed_tree_detail::multimap_tree_t<Key, T, Capacity, Compare>
{
    using base_type = fixed_tree_detail::multimap_tree_t<Key, T, Capacity, Compare>;
    static_assert(Capacity > 0, "fixed_multimap_t capacity must be greater than 0");
    static_assert(
        std::destructible<Key> && std::destructible<T>,
        "fixed_multimap_t requires destructible key and mapped types"
    );
    static_assert(!std::is_const_v<Key>, "fixed_multimap_t requires a non-const key type");
    static_assert(!std::is_reference_v<Key> && !std::is_reference_v<T>, "fixed_multimap_t requires object types");
public:
    using key_type = Key;
    using mapped_type = T;
    using value_type = std::pair<const Key, T>;
    using size_type = typename base_type::size_type;
    using difference_type = typename base_type::difference_type;
    using key_compare = typename base_type::key_compare;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = typename base_type::iterator;
    using const_iterator = typename base_type::const_iterator;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    class value_compare
    {
        friend class fixed_multimap_t;
    private:
        Compare m_comp;
        explicit constexpr value_compare(const Compare& comp) : m_comp{ comp } {}
    public:
        constexpr bool operator()(const value_type& lhs, const value_type& rhs) const
        {
            return m_comp(lhs.first, rhs.first);
        }
    };
private:
    using node_type = typename base_type::node_type;
    static constexpr bool s_nothrowMove = std::is_nothrow_move_constructible_v<value_type>;
public:
    constexpr fixed_multimap_t() noexcept = default;
    explicit constexpr fixed_multimap_t(const Compare& comp) : base_type{ comp } {}
    template <std::input_iterator InputIt>
    constexpr fixed_multimap_t(InputIt first, InputIt last)
    {
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    template <std::input_iterator InputIt>
    constexpr fixed_multimap_t(InputIt first, InputIt last, const Compare& comp) : base_type{ comp }
    {
        try
        {
            insert(first, last);
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    constexpr fixed_multimap_t(std::initializer_list<value_type> values)
        : fixed_multimap_t(values.begin(), values.end()) {}
    constexpr fixed_multimap_t(std::initializer_list<value_type> values, const Compare& comp)
        : fixed_multimap_t(values.begin(), values.end(), comp) {}
    constexpr fixed_multimap_t(const fixed_multimap_t& other)
    requires (std::copy_constructible<value_type>) : base_type{ other.m_comp }
    {
        try
        {
            insert(other.begin(), other.end());
        }
        catch (...)
        {
            this->clear_();
            throw;
        }
    }
    constexpr fixed_multimap_t(fixed_multimap_t&& other) noexcept (s_nothrowMove) : base_type{ other.m_comp }
    {
        if constexpr (!s_nothrowMove)
        {
            try
            {
                move_from_(other);
            }
            catch (...)
            {
                this->clear_();
                throw;
            }
        }
        else
        {
            move_from_(other);
        }
    }
    constexpr ~fixed_multimap_t()
    {
        if constexpr (!std::is_trivially_destructible_v<value_type>)
            this->clear_();
    }
public:
    constexpr fixed_multimap_t& operator=(const fixed_multimap_t& other)
    requires (std::copy_constructible<value_type>)
    {
        if (this != &other)
        {
            this->clear_();
            this->m_comp = other.m_comp;
            try
            {
                insert(other.begin(), other.end());
            }
            catch (...)
            {
                this->clear_();
                throw;
            }
        }
        return *this;
    }
    constexpr fixed_multimap_t& operator=(fixed_multimap_t&& other) noexcept (s_nothrowMove)
    {
        if (this != &other)
        {
            this->clear_();
            this->m_comp = other.m_comp;
            if constexpr (!s_nothrowMove)
            {
                try
                {
                    move_from_(other);
                }
                catch (...)
                {
                    this->clear_();
                    throw;
                }
            }
            else
            {
                move_from_(other);
            }
        }
        return *this;
    }
public:
    constexpr iterator begin() noexcept { return this->begin_(); }
    constexpr const_iterator begin() const noexcept { return this->begin_(); }
    constexpr const_iterator cbegin() const noexcept { return this->begin_(); }
    constexpr iterator end() noexcept { return this->end_(); }
    constexpr const_iterator end() const noexcept { return this->end_(); }
    constexpr const_iterator cend() const noexcept { return this->end_(); }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator{ end() }; }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{ end() }; }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator{ cend() }; }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator{ cbegin() }; }
public:
    constexpr bool empty() const noexcept { return this->m_size == 0; }
    constexpr size_type size() const noexcept { return this->m_size; }
    constexpr size_type capacity() const noexcept { return Capacity; }
    constexpr size_type max_size() const noexcept { return Capacity; }
    constexpr key_compare key_comp() const { return this->m_comp; }
    constexpr value_compare value_comp() const { return value_compare{ this->m_comp }; }
public:
    constexpr void clear() noexcept { this->clear_(); }
    constexpr iterator insert(const_reference value)
    {
        return this->make_iterator_(this->insert_multi_(value.first, value));
    }
    constexpr iterator insert(value_type&& value)
    {
        return this->make_iterator_(this->insert_multi_(value.first, std::move(value)));
    }
    template <std::input_iterator InputIt>
    constexpr void insert(InputIt first, InputIt last)
    {
        for (; first != last; ++first)
            insert(*first);
    }
    constexpr void insert(std::initializer_list<value_type> values) { insert(values.begin(), values.end()); }
    template <typename... Args>
    constexpr iterator emplace(Args&&... args)
    {
        auto value = value_type(std::forward<Args>(args)...);
        return insert(std::move(value));
    }
    constexpr iterator erase(const_iterator position)
    {
        node_type* node = this->node_of_(position);
        assert(node != nullptr && "fixed_multimap_t::erase: invalid position");
        node_type* next = fixed_tree_detail::successor_node_(node);
        this->erase_(node);
        return this->make_iterator_(next);
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        node_type* stop = this->node_of_(last);
        node_type* node = this->node_of_(first);
        while (node != stop)
        {
            node_type* next = fixed_tree_detail::successor_node_(node);
            this->erase_(node);
            node = next;
        }
        return this->make_iterator_(stop);
    }
    constexpr size_type erase(const key_type& key) { return this->erase_key_(key); }
public:
    constexpr iterator find(const key_type& key) { return this->make_iterator_(this->find_node_(key)); }
    constexpr const_iterator find(const key_type& key) const { return this->make_iterator_(this->find_node_(key)); }
    constexpr bool contains(const key_type& key) const { return this->find_node_(key) != nullptr; }
    constexpr size_type count(const key_type& key) const { return this->count_key_(key); }
    constexpr iterator lower_bound(const key_type& key) { return this->make_iterator_(this->lower_bound_node_(key)); }
    constexpr const_iterator lower_bound(const key_type& key) const
    {
        return this->make_iterator_(this->lower_bound_node_(key));
    }
    constexpr iterator upper_bound(const key_type& key) { return this->make_iterator_(this->upper_bound_node_(key)); }
    constexpr const_iterator upper_bound(const key_type& key) const
    {
        return this->make_iterator_(this->upper_bound_node_(key));
    }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key)
    {
        return
        {
            this->make_iterator_(this->lower_bound_node_(key)),
            this->make_iterator_(this->upper_bound_node_(key))
        };
    }
    constexpr std::pair<const_iterator, const_iterator> equal_range(const key_type& key) const
    {
        return
        {
            this->make_iterator_(this->lower_bound_node_(key)),
            this->make_iterator_(this->upper_bound_node_(key))
        };
    }
public:
    constexpr void swap(fixed_multimap_t& other) noexcept (s_nothrowMove)
    {
        if (this == &other)
            return;
        fixed_multimap_t temp{ std::move(other) };
        other = std::move(*this);
        *this = std::move(temp);
    }
private:
    constexpr void move_from_(fixed_multimap_t& other)
    {
        for (iterator it = other.begin(); it != other.end(); ++it)
            insert(std::move(*it));
        other.clear();
    }
};

template <typename Key, typename T, size_t Capacity, typename Compare>
constexpr bool operator==(
    const fixed_multimap_t<Key, T, Capacity, Compare>& lhs,
    const fixed_multimap_t<Key, T, Capacity, Compare>& rhs
)
{
    if (lhs.size() != rhs.size())
        return false;
    return std::equal(lhs.begin(), lhs.end(), rhs.begin());
}

template <typename Key, typename T, size_t Capacity, typename Compare>
requires (requires (const std::pair<const Key, T>& a, const std::pair<const Key, T>& b) { a <=> b; })
constexpr auto operator<=>(
    const fixed_multimap_t<Key, T, Capacity, Compare>& lhs,
    const fixed_multimap_t<Key, T, Capacity, Compare>& rhs
)
{
    return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <typename Key, typename T, size_t Capacity, typename Compare>
constexpr void swap(
    fixed_multimap_t<Key, T, Capacity, Compare>& lhs,
    fixed_multimap_t<Key, T, Capacity, Compare>& rhs
) noexcept (noexcept (lhs.swap(rhs)))
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename T, size_t Capacity, typename Compare = std::less<T> >
using fixed_set = ::kawaii_internal::utl::fixed_set_t<T, Capacity, Compare>;
template <typename T, size_t Capacity, typename Compare = std::less<T> >
using fixed_multiset = ::kawaii_internal::utl::fixed_multiset_t<T, Capacity, Compare>;
template <typename Key, typename T, size_t Capacity, typename Compare = std::less<Key> >
using fixed_map = ::kawaii_internal::utl::fixed_map_t<Key, T, Capacity, Compare>;
template <typename Key, typename T, size_t Capacity, typename Compare = std::less<Key> >
using fixed_multimap = ::kawaii_internal::utl::fixed_multimap_t<Key, T, Capacity, Compare>;
}
