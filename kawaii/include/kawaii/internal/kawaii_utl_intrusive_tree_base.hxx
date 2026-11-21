// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_INTERNAL_KAWAII_UTL_INTRUSIVE_TREE_BASE_HXX
#define KAWAII_INTERNAL_KAWAII_UTL_INTRUSIVE_TREE_BASE_HXX
#include "kawaii/internal/kawaii_utl_tree_kernel.hxx"
#include <cassert>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
class intrusive_set_node_T;

class intrusive_map_node_T;

namespace intrusive_set_detail
{
template <typename T, typename Compare, typename Node>
class set_base_T;
}

namespace intrusive_map_detail
{
template <typename T, typename KeyOfValue, typename Compare, typename Node>
class map_base_T;
}

template <typename Node>
struct intrusive_set_node_policy;

template <typename Node>
struct intrusive_map_node_policy;

// MARK: intrusive_set_node_T
class intrusive_set_node_T
{
    template <typename> friend struct intrusive_set_node_policy;
    template <typename, typename, typename> friend class intrusive_set_detail::set_base_T;
private:
    intrusive_set_node_T* m_intrusiveSetLeft { nullptr };
    intrusive_set_node_T* m_intrusiveSetRight { nullptr };
    intrusive_set_node_T* m_intrusiveSetParent { nullptr };
    unsigned char m_intrusiveSetHeight { 0 };
public:
    constexpr intrusive_set_node_T() noexcept = default;
};

using intrusive_multiset_node_T = intrusive_set_node_T;

// MARK: intrusive_set_node_policy
template <typename Node>
struct intrusive_set_node_policy
{
    using node_type = Node;
    static constexpr Node* left(Node* node) noexcept
    {
        return static_cast<Node*>(node->m_intrusiveSetLeft);
    }
    static constexpr void set_left(Node* node, Node* value) noexcept
    {
        node->m_intrusiveSetLeft = value;
    }
    static constexpr Node* right(Node* node) noexcept
    {
        return static_cast<Node*>(node->m_intrusiveSetRight);
    }
    static constexpr void set_right(Node* node, Node* value) noexcept
    {
        node->m_intrusiveSetRight = value;
    }
    static constexpr Node* parent(Node* node) noexcept
    {
        return static_cast<Node*>(node->m_intrusiveSetParent);
    }
    static constexpr void set_parent(Node* node, Node* value) noexcept
    {
        node->m_intrusiveSetParent = value;
    }
    static constexpr unsigned char height(const Node* node) noexcept
    {
        return node->m_intrusiveSetHeight;
    }
    static constexpr void set_height(Node* node, unsigned char value) noexcept
    {
        node->m_intrusiveSetHeight = value;
    }
};

// MARK: intrusive_set_detail
namespace intrusive_set_detail
{
template <typename Tree, bool Const>
class iterator_T final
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
    using policy_type = typename Tree::policy_type;
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
    using tree_pointer = std::conditional_t<Const, const Tree*, Tree*>;
private:
    node_pointer m_node { nullptr };
    tree_pointer m_tree { nullptr };
public:
    constexpr iterator_T() noexcept = default;
    explicit constexpr iterator_T(node_pointer node, tree_pointer tree) noexcept :
        m_node{ node }, m_tree{ tree } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr iterator_T(const iterator_T<Tree, OtherConst>& other) noexcept :
        m_node{ other.node() }, m_tree{ other.tree() } {}
public:
    constexpr reference operator*() const noexcept { return static_cast<reference>(*m_node); }
    constexpr pointer operator->() const noexcept { return static_cast<pointer>(m_node); }
    constexpr iterator_T& operator++() noexcept
    {
        if (m_node != nullptr)
            m_node = static_cast<node_pointer>(
                tree_kernel::next_node(policy_type{}, const_cast<node_type*>(m_node))
            );
        return *this;
    }
    constexpr iterator_T operator++(int) noexcept
    {
        iterator_T temp = *this;
        ++(*this);
        return temp;
    }
    constexpr iterator_T& operator--() noexcept
    {
        if (m_node == nullptr)
        {
            if (m_tree != nullptr)
                m_node = static_cast<node_pointer>(tree_kernel::max_node(policy_type{}, m_tree->m_root));
        }
        else
        {
            m_node = static_cast<node_pointer>(
                tree_kernel::prev_node(policy_type{}, const_cast<node_type*>(m_node))
            );
        }
        return *this;
    }
    constexpr iterator_T operator--(int) noexcept
    {
        iterator_T temp = *this;
        --(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
    constexpr tree_pointer tree() const noexcept { return m_tree; }
};

template <typename Tree, bool LhsConst, bool RhsConst>
constexpr bool operator==(
    const iterator_T<Tree, LhsConst>& lhs,
    const iterator_T<Tree, RhsConst>& rhs
) noexcept
{
    return lhs.node() == rhs.node();
}

// MARK: set_base_T
template <typename T, typename Compare, typename Node>
class set_base_T
{
    static_assert(std::derived_from<T, Node>, "intrusive_set_T: T must publicly derive from Node");
    static_assert(
        std::derived_from<Node, intrusive_set_node_T>,
        "intrusive_set_T: Node must derive from intrusive_set_node_T"
    );
    static_assert(!std::is_const_v<T>, "intrusive_set_T requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "intrusive_set_T requires an object type");
    static_assert(!std::is_const_v<Node>, "intrusive_set_T requires a non-const node type");
public:
    using key_type = T;
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using key_compare = Compare;
    using value_compare = Compare;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using node_type = Node;
    using policy_type = intrusive_set_node_policy<node_type>;
    using iterator = iterator_T<set_base_T, false>;
    using const_iterator = iterator_T<set_base_T, true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
private:
    node_type* m_root { nullptr };
    size_type m_size { 0 };
    [[no_unique_address]] Compare m_comp {};
private:
    template <typename, bool> friend class iterator_T;
    struct key_of_fn
    {
        constexpr const key_type& operator()(const node_type* node) const noexcept
        {
            return static_cast<const value_type&>(*node);
        }
    };
protected:
    constexpr set_base_T() noexcept = default;
    explicit constexpr set_base_T(const Compare& comp) : m_comp{ comp } {}
    set_base_T(const set_base_T&) = delete;
    set_base_T(set_base_T&&) = delete;
    set_base_T& operator=(const set_base_T&) = delete;
    set_base_T& operator=(set_base_T&&) = delete;
    constexpr ~set_base_T() = default;
public:
    constexpr iterator begin() noexcept { return iterator{ tree_kernel::min_node(policy_type{}, m_root), this }; }
    constexpr const_iterator begin() const noexcept
    {
        return const_iterator{ tree_kernel::min_node(policy_type{}, m_root), this };
    }
    constexpr const_iterator cbegin() const noexcept
    {
        return const_iterator{ tree_kernel::min_node(policy_type{}, m_root), this };
    }
    constexpr iterator end() noexcept { return iterator{ nullptr, this }; }
    constexpr const_iterator end() const noexcept { return const_iterator{ nullptr, this }; }
    constexpr const_iterator cend() const noexcept { return const_iterator{ nullptr, this }; }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator{ end() }; }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{ end() }; }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator{ cend() }; }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator{ cbegin() }; }
public:
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr size_type size() const noexcept { return m_size; }
    constexpr key_compare key_comp() const { return m_comp; }
    constexpr value_compare value_comp() const { return m_comp; }
public:
    constexpr void clear() noexcept
    {
        tree_kernel::clear(policy_type{}, m_root);
        m_size = 0;
    }
    constexpr iterator erase(const_iterator position)
    {
        node_type* node = node_of_(position);
        assert(node != nullptr && "intrusive_set_T::erase: invalid position");
        node_type* next = tree_kernel::next_node(policy_type{}, node);
        tree_kernel::erase(policy_type{}, m_root, node);
        --m_size;
        return iterator{ next, this };
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        node_type* stop = node_of_(last);
        node_type* node = node_of_(first);
        while (node != stop)
        {
            node_type* next = tree_kernel::next_node(policy_type{}, node);
            tree_kernel::erase(policy_type{}, m_root, node);
            --m_size;
            node = next;
        }
        return iterator{ stop, this };
    }
    constexpr size_type erase(const key_type& key)
    {
        size_type removed = 0;
        node_type* node = tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{});
        while (node != nullptr && !m_comp(key, key_of_fn{}(node)))
        {
            node_type* next = tree_kernel::next_node(policy_type{}, node);
            tree_kernel::erase(policy_type{}, m_root, node);
            --m_size;
            ++removed;
            node = next;
        }
        return removed;
    }
public:
    constexpr iterator find(const key_type& key)
    {
        return iterator{ tree_kernel::find(policy_type{}, m_root, key, m_comp, key_of_fn{}), this };
    }
    constexpr const_iterator find(const key_type& key) const
    {
        return const_iterator{ tree_kernel::find(policy_type{}, m_root, key, m_comp, key_of_fn{}), this };
    }
    constexpr bool contains(const key_type& key) const
    {
        return tree_kernel::find(policy_type{}, m_root, key, m_comp, key_of_fn{}) != nullptr;
    }
    constexpr size_type count(const key_type& key) const
    {
        size_type result = 0;
        node_type* node = tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{});
        while (node != nullptr && !m_comp(key, key_of_fn{}(node)))
        {
            ++result;
            node = tree_kernel::next_node(policy_type{}, node);
        }
        return result;
    }
    constexpr iterator lower_bound(const key_type& key)
    {
        return iterator{ tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this };
    }
    constexpr const_iterator lower_bound(const key_type& key) const
    {
        return const_iterator{
            tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this
        };
    }
    constexpr iterator upper_bound(const key_type& key)
    {
        return iterator{ tree_kernel::upper_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this };
    }
    constexpr const_iterator upper_bound(const key_type& key) const
    {
        return const_iterator{
            tree_kernel::upper_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this
        };
    }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key)
    {
        return
        {
            iterator{ tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this },
            iterator{ tree_kernel::upper_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this }
        };
    }
    constexpr std::pair<const_iterator, const_iterator> equal_range(const key_type& key) const
    {
        return
        {
            const_iterator{ tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this },
            const_iterator{ tree_kernel::upper_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this }
        };
    }
public:
    constexpr void swap(set_base_T& other) noexcept (std::is_nothrow_swappable_v<Compare>)
    {
        if (this == &other)
            return;
        using std::swap;
        swap(m_root, other.m_root);
        swap(m_size, other.m_size);
        swap(m_comp, other.m_comp);
    }
protected:
    constexpr std::pair<node_type*, bool> insert_node_unique_(reference value)
    {
        node_type* node = node_of_(value);
        assert(is_free_(node) && "intrusive_set_T::insert: element is already linked");
        const auto result = tree_kernel::insert_unique(policy_type{}, m_root, node, m_comp, key_of_fn{});
        if (result.second)
            ++m_size;
        return result;
    }
    constexpr node_type* insert_node_multi_(reference value)
    {
        node_type* node = node_of_(value);
        assert(is_free_(node) && "intrusive_set_T::insert: element is already linked");
        node_type* result = tree_kernel::insert_multi(policy_type{}, m_root, node, m_comp, key_of_fn{});
        ++m_size;
        return result;
    }
    constexpr iterator make_iterator_(node_type* node) noexcept { return iterator{ node, this }; }
    constexpr const_iterator make_iterator_(node_type* node) const noexcept
    {
        return const_iterator{ node, this };
    }
private:
    static constexpr node_type* node_of_(const_iterator position) noexcept
    {
        return const_cast<node_type*>(position.node());
    }
    static constexpr node_type* node_of_(reference value) noexcept
    {
        return static_cast<node_type*>(std::addressof(value));
    }
    static constexpr bool is_free_(const node_type* node) noexcept
    {
        return node != nullptr
            && node->m_intrusiveSetLeft == nullptr
            && node->m_intrusiveSetRight == nullptr
            && node->m_intrusiveSetParent == nullptr
            && node->m_intrusiveSetHeight == 0;
    }
};
}

// MARK: intrusive_map_node_T
class intrusive_map_node_T
{
public:
    constexpr intrusive_map_node_T() noexcept = default;
private:
    intrusive_map_node_T* m_intrusiveMapLeft{ nullptr };
    intrusive_map_node_T* m_intrusiveMapRight{ nullptr };
    intrusive_map_node_T* m_intrusiveMapParent{ nullptr };
    unsigned char m_intrusiveMapHeight{ 0 };
    template <typename> friend struct intrusive_map_node_policy;
    template <typename, typename, typename, typename> friend class intrusive_map_detail::map_base_T;
};

using intrusive_multimap_node_t = intrusive_map_node_T;

// MARK: intrusive_map_node_policy
template <typename Node>
struct intrusive_map_node_policy
{
    using node_type = Node;
    static constexpr Node* left(Node* node) noexcept
    {
        return static_cast<Node*>(node->m_intrusiveMapLeft);
    }
    static constexpr void set_left(Node* node, Node* value) noexcept
    {
        node->m_intrusiveMapLeft = value;
    }
    static constexpr Node* right(Node* node) noexcept
    {
        return static_cast<Node*>(node->m_intrusiveMapRight);
    }
    static constexpr void set_right(Node* node, Node* value) noexcept
    {
        node->m_intrusiveMapRight = value;
    }
    static constexpr Node* parent(Node* node) noexcept
    {
        return static_cast<Node*>(node->m_intrusiveMapParent);
    }
    static constexpr void set_parent(Node* node, Node* value) noexcept
    {
        node->m_intrusiveMapParent = value;
    }
    static constexpr unsigned char height(const Node* node) noexcept
    {
        return node->m_intrusiveMapHeight;
    }
    static constexpr void set_height(Node* node, unsigned char value) noexcept
    {
        node->m_intrusiveMapHeight = value;
    }
};

// MARK: intrusive_map_detail
namespace intrusive_map_detail
{
template <typename KeyOfValue, typename T, typename = void>
struct key_of_value_key
{
    using type = std::remove_cvref_t<std::invoke_result_t<KeyOfValue, const T&>>;
};

template <typename KeyOfValue, typename T>
struct key_of_value_key<KeyOfValue, T, std::void_t<typename KeyOfValue::key_type>>
{
    using type = typename KeyOfValue::key_type;
};

template <typename KeyOfValue, typename T>
using key_of_value_key_t = typename key_of_value_key<KeyOfValue, T>::type;

template <typename Tree, bool Const>
class iterator_T final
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
    using policy_type = typename Tree::policy_type;
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
    using tree_pointer = std::conditional_t<Const, const Tree*, Tree*>;
private:
    node_pointer m_node { nullptr };
    tree_pointer m_tree { nullptr };
public:
    constexpr iterator_T() noexcept = default;
    explicit constexpr iterator_T(node_pointer node, tree_pointer tree) noexcept :
        m_node{ node }, m_tree{ tree } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr iterator_T(const iterator_T<Tree, OtherConst>& other) noexcept :
        m_node{ other.node() }, m_tree{ other.tree() } {}
public:
    constexpr reference operator*() const noexcept { return static_cast<reference>(*m_node); }
    constexpr pointer operator->() const noexcept { return static_cast<pointer>(m_node); }
    constexpr iterator_T& operator++() noexcept
    {
        if (m_node != nullptr)
            m_node = static_cast<node_pointer>(
                tree_kernel::next_node(policy_type{}, const_cast<node_type*>(m_node))
            );
        return *this;
    }
    constexpr iterator_T operator++(int) noexcept
    {
        iterator_T temp = *this;
        ++(*this);
        return temp;
    }
    constexpr iterator_T& operator--() noexcept
    {
        if (m_node == nullptr)
        {
            if (m_tree != nullptr)
                m_node = static_cast<node_pointer>(tree_kernel::max_node(policy_type{}, m_tree->m_root));
        }
        else
        {
            m_node = static_cast<node_pointer>(
                tree_kernel::prev_node(policy_type{}, const_cast<node_type*>(m_node))
            );
        }
        return *this;
    }
    constexpr iterator_T operator--(int) noexcept
    {
        iterator_T temp = *this;
        --(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
    constexpr tree_pointer tree() const noexcept { return m_tree; }
};

template <typename Tree, bool LhsConst, bool RhsConst>
constexpr bool operator==(
    const iterator_T<Tree, LhsConst>& lhs,
    const iterator_T<Tree, RhsConst>& rhs
) noexcept
{
    return lhs.node() == rhs.node();
}

// MARK: map_base_T
template <typename T, typename KeyOfValue, typename Compare, typename Node>
class map_base_T
{
    static_assert(std::derived_from<T, Node>, "intrusive_map_T: T must publicly derive from Node");
    static_assert(
        std::derived_from<Node, intrusive_map_node_T>,
        "intrusive_map_T: Node must derive from intrusive_map_node_T"
    );
    static_assert(!std::is_const_v<T>, "intrusive_map_T requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "intrusive_map_T requires an object type");
    static_assert(!std::is_const_v<Node>, "intrusive_map_T requires a non-const node type");
public:
    using key_type = key_of_value_key_t<KeyOfValue, T>;
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using key_compare = Compare;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using node_type = Node;
    using policy_type = intrusive_map_node_policy<node_type>;
    using iterator = iterator_T<map_base_T, false>;
    using const_iterator = iterator_T<map_base_T, true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
private:
    node_type* m_root { nullptr };
    size_type m_size { 0 };
    [[no_unique_address]] Compare m_comp {};
private:
    template <typename, bool> friend class iterator_T;
    struct key_of_fn
    {
        constexpr decltype(auto) operator()(const node_type* node) const
        {
            return KeyOfValue{}(static_cast<const value_type&>(*node));
        }
    };
protected:
    constexpr map_base_T() noexcept = default;
    explicit constexpr map_base_T(const Compare& comp) : m_comp{ comp } {}
    map_base_T(const map_base_T&) = delete;
    map_base_T(map_base_T&&) = delete;
    map_base_T& operator=(const map_base_T&) = delete;
    map_base_T& operator=(map_base_T&&) = delete;
    constexpr ~map_base_T() = default;
public:
    constexpr iterator begin() noexcept { return iterator{ tree_kernel::min_node(policy_type{}, m_root), this }; }
    constexpr const_iterator begin() const noexcept
    {
        return const_iterator{ tree_kernel::min_node(policy_type{}, m_root), this };
    }
    constexpr const_iterator cbegin() const noexcept
    {
        return const_iterator{ tree_kernel::min_node(policy_type{}, m_root), this };
    }
    constexpr iterator end() noexcept { return iterator{ nullptr, this }; }
    constexpr const_iterator end() const noexcept { return const_iterator{ nullptr, this }; }
    constexpr const_iterator cend() const noexcept { return const_iterator{ nullptr, this }; }
    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator{ end() }; }
    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator{ end() }; }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator{ cend() }; }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator{ begin() }; }
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator{ cbegin() }; }
public:
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr size_type size() const noexcept { return m_size; }
    constexpr key_compare key_comp() const { return m_comp; }
public:
    constexpr void clear() noexcept
    {
        tree_kernel::clear(policy_type{}, m_root);
        m_size = 0;
    }
    constexpr iterator erase(const_iterator position)
    {
        node_type* node = node_of_(position);
        assert(node != nullptr && "intrusive_map_T::erase: invalid position");
        node_type* next = tree_kernel::next_node(policy_type{}, node);
        tree_kernel::erase(policy_type{}, m_root, node);
        --m_size;
        return iterator{ next, this };
    }
    constexpr iterator erase(const_iterator first, const_iterator last)
    {
        node_type* stop = node_of_(last);
        node_type* node = node_of_(first);
        while (node != stop)
        {
            node_type* next = tree_kernel::next_node(policy_type{}, node);
            tree_kernel::erase(policy_type{}, m_root, node);
            --m_size;
            node = next;
        }
        return iterator{ stop, this };
    }
    constexpr size_type erase(const key_type& key)
    {
        size_type removed = 0;
        node_type* node = tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{});
        while (node != nullptr && !m_comp(key, key_of_fn{}(node)))
        {
            node_type* next = tree_kernel::next_node(policy_type{}, node);
            tree_kernel::erase(policy_type{}, m_root, node);
            --m_size;
            ++removed;
            node = next;
        }
        return removed;
    }
public:
    constexpr iterator find(const key_type& key)
    {
        return iterator{ tree_kernel::find(policy_type{}, m_root, key, m_comp, key_of_fn{}), this };
    }
    constexpr const_iterator find(const key_type& key) const
    {
        return const_iterator{ tree_kernel::find(policy_type{}, m_root, key, m_comp, key_of_fn{}), this };
    }
    constexpr bool contains(const key_type& key) const
    {
        return tree_kernel::find(policy_type{}, m_root, key, m_comp, key_of_fn{}) != nullptr;
    }
    constexpr size_type count(const key_type& key) const
    {
        size_type result = 0;
        node_type* node = tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{});
        while (node != nullptr && !m_comp(key, key_of_fn{}(node)))
        {
            ++result;
            node = tree_kernel::next_node(policy_type{}, node);
        }
        return result;
    }
    constexpr iterator lower_bound(const key_type& key)
    {
        return iterator{ tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this };
    }
    constexpr const_iterator lower_bound(const key_type& key) const
    {
        return const_iterator{
            tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this
        };
    }
    constexpr iterator upper_bound(const key_type& key)
    {
        return iterator{ tree_kernel::upper_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this };
    }
    constexpr const_iterator upper_bound(const key_type& key) const
    {
        return const_iterator{
            tree_kernel::upper_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this
        };
    }
    constexpr std::pair<iterator, iterator> equal_range(const key_type& key)
    {
        return
        {
            iterator{ tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this },
            iterator{ tree_kernel::upper_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this }
        };
    }
    constexpr std::pair<const_iterator, const_iterator> equal_range(const key_type& key) const
    {
        return
        {
            const_iterator{ tree_kernel::lower_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this },
            const_iterator{ tree_kernel::upper_bound(policy_type{}, m_root, key, m_comp, key_of_fn{}), this }
        };
    }
public:
    constexpr void swap(map_base_T& other) noexcept (std::is_nothrow_swappable_v<Compare>)
    {
        if (this == &other)
            return;
        using std::swap;
        swap(m_root, other.m_root);
        swap(m_size, other.m_size);
        swap(m_comp, other.m_comp);
    }
protected:
    constexpr std::pair<node_type*, bool> insert_node_unique_(reference value)
    {
        node_type* node = node_of_(value);
        assert(is_free_(node) && "intrusive_map_T::insert: element is already linked");
        const auto result = tree_kernel::insert_unique(policy_type{}, m_root, node, m_comp, key_of_fn{});
        if (result.second)
            ++m_size;
        return result;
    }
    constexpr node_type* insert_node_multi_(reference value)
    {
        node_type* node = node_of_(value);
        assert(is_free_(node) && "intrusive_map_T::insert: element is already linked");
        node_type* result = tree_kernel::insert_multi(policy_type{}, m_root, node, m_comp, key_of_fn{});
        ++m_size;
        return result;
    }
    constexpr iterator make_iterator_(node_type* node) noexcept { return iterator{ node, this }; }
    constexpr const_iterator make_iterator_(node_type* node) const noexcept
    {
        return const_iterator{ node, this };
    }
private:
    static constexpr node_type* node_of_(const_iterator position) noexcept
    {
        return const_cast<node_type*>(position.node());
    }
    static constexpr node_type* node_of_(reference value) noexcept
    {
        return static_cast<node_type*>(std::addressof(value));
    }
    static constexpr bool is_free_(const node_type* node) noexcept
    {
        return node != nullptr &&
            node->m_intrusiveMapLeft == nullptr &&
            node->m_intrusiveMapRight == nullptr &&
            node->m_intrusiveMapParent == nullptr &&
            node->m_intrusiveMapHeight == 0;
    }
};
}
}

#endif
