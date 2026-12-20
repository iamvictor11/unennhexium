// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_INDEX_HXX
#define UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_INDEX_HXX
#include "../../unennhexium_config.hxx"
#include "./unennhexium_db_schema.hxx"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

namespace unennhexium_internal_db
{
// MARK: b_plus_tree
// B+ tree with stable values: unique keys, O(log n) lookup, leaves chained for ascending iteration.
// Erase only unlinks nodes that become empty; no borrowing/merging (rows are removed by the table).
template <typename Key, typename Value, typename Compare = std::less<>, size_t NodeCapacity = 8>
requires (NodeCapacity >= 3)
class b_plus_tree final
{
public:
    using key_type = Key;
    using value_type = Value;
    using compare_type = Compare;
    using size_type = size_t;
private:
    struct node_type final
    {
        bool leaf { true };
        std::vector<Key> keys {};
        std::vector<Value> values {};
        std::vector<node_type*> children {};
        node_type* next { nullptr };
        node_type* previous { nullptr };
    };
public:
    class iterator final
    {
        friend class b_plus_tree;
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = std::pair<Key, Value>;
        using difference_type = std::ptrdiff_t;
        using pointer = void;
        using reference = std::pair<const Key&, Value&>;
    public:
        iterator() noexcept = default;
        reference operator*() const noexcept
        {
            return reference{ m_node->keys[m_index], m_node->values[m_index] };
        }
        iterator& operator++() noexcept
        {
            if (m_node == nullptr)
                return *this;
            if (++m_index >= m_node->keys.size())
            {
                m_node = m_node->next;
                m_index = 0;
                while ((m_node != nullptr) && m_node->keys.empty())
                    m_node = m_node->next;
            }
            return *this;
        }
        iterator operator++(int) noexcept
        {
            iterator previous{ *this };
            ++*this;
            return previous;
        }
        [[nodiscard]]
        const Key& key() const noexcept
        {
            return m_node->keys[m_index];
        }
        [[nodiscard]]
        Value& value() const noexcept
        {
            return m_node->values[m_index];
        }
        bool operator==(const iterator&) const noexcept = default;
    private:
        iterator(node_type* node, const size_t index) noexcept :
            m_node{ node }, m_index{ index } {}
    private:
        node_type* m_node { nullptr };
        size_t m_index { 0 };
    };
    using const_iterator = iterator;
private:
    node_type* m_root { nullptr };
    node_type* m_head { nullptr };
    node_type* m_tail { nullptr };
    size_type m_size { 0 };
    [[no_unique_address]] compare_type m_compare {};
public:
    b_plus_tree() = default;
    explicit b_plus_tree(const compare_type& compare)
    noexcept (std::is_nothrow_copy_constructible_v<compare_type>) :
        m_compare{ compare } {}
    b_plus_tree(const b_plus_tree& other) :
        m_compare{ other.m_compare }
    {
        copy_from_(other);
    }
    b_plus_tree(b_plus_tree&& other)
    noexcept (std::is_nothrow_move_constructible_v<compare_type>) :
        m_root{ other.m_root }, m_head{ other.m_head }, m_tail{ other.m_tail }, m_size{ other.m_size },
        m_compare{ std::move(other.m_compare) }
    {
        other.m_root = nullptr;
        other.m_head = nullptr;
        other.m_tail = nullptr;
        other.m_size = 0;
    }
    b_plus_tree& operator=(const b_plus_tree& other)
    {
        if (this == std::addressof(other))
            return *this;
        clear();
        m_compare = other.m_compare;
        copy_from_(other);
        return *this;
    }
    b_plus_tree& operator=(b_plus_tree&& other)
    noexcept (std::is_nothrow_move_assignable_v<compare_type>)
    {
        if (this == std::addressof(other))
            return *this;
        clear();
        m_root = other.m_root;
        m_head = other.m_head;
        m_tail = other.m_tail;
        m_size = other.m_size;
        m_compare = std::move(other.m_compare);
        other.m_root = nullptr;
        other.m_head = nullptr;
        other.m_tail = nullptr;
        other.m_size = 0;
        return *this;
    }
    ~b_plus_tree() { clear(); }
public:
    [[nodiscard]]
    size_type size() const noexcept
    {
        return m_size;
    }
    [[nodiscard]]
    bool empty() const noexcept
    {
        return m_size == 0;
    }
    iterator begin() noexcept { return iterator{ m_head, 0 }; }
    iterator end() noexcept { return iterator{}; }
    const_iterator begin() const noexcept { return const_iterator{ m_head, 0 }; }
    const_iterator end() const noexcept { return const_iterator{}; }
    void clear() noexcept
    {
        s_release_nodes(m_root);
        m_root = nullptr;
        m_head = nullptr;
        m_tail = nullptr;
        m_size = 0;
    }
public:
    [[nodiscard]]
    Value* find(const Key& key) const noexcept
    {
        node_type* leaf = find_leaf_(key);
        if (leaf == nullptr)
            return nullptr;
        const auto position = std::lower_bound(leaf->keys.begin(), leaf->keys.end(), key, m_compare);
        if ((position == leaf->keys.end()) || m_compare(key, *position))
            return nullptr;
        return std::addressof(leaf->values[static_cast<size_t>(position - leaf->keys.begin())]);
    }
    // Lower bound with a different key type (e.g. an index prefix); Compare must accept both (SearchKey, Key) and (Key, SearchKey).
    template <typename SearchKey, typename SearchCompare>
    iterator lower_bound_as(const SearchKey& key, const SearchCompare& compare) const noexcept
    {
        node_type* node = m_root;
        while ((node != nullptr) && (!node->leaf))
        {
            const auto position = std::upper_bound(node->keys.begin(), node->keys.end(), key, compare);
            node = node->children[static_cast<size_t>(position - node->keys.begin())];
        }
        if (node == nullptr)
            return end();
        const auto position = std::lower_bound(node->keys.begin(), node->keys.end(), key, compare);
        size_t index = static_cast<size_t>(position - node->keys.begin());
        while ((node != nullptr) && (index >= node->keys.size()))
        {
            node = node->next;
            index = 0;
        }
        return (node == nullptr) ? end() : iterator{ node, index };
    }
    [[nodiscard]]
    bool contains(const Key& key) const noexcept
    {
        return find(key) != nullptr;
    }
    bool insert(const Key& key, const Value& value)
    {
        if (m_root == nullptr)
        {
            node_type* leaf = s_make_leaf();
            leaf->keys.push_back(key);
            leaf->values.push_back(value);
            m_root = leaf;
            m_head = leaf;
            m_tail = leaf;
            ++m_size;
            return true;
        }

        std::optional<Key> separator;
        node_type* right = nullptr;
        if (!insert_node_(m_root, key, value, separator, right))
            return false;

        ++m_size;
        if (right != nullptr)
        {
            node_type* root = s_make_internal();
            root->keys.push_back(std::move(*separator));
            root->children.push_back(m_root);
            root->children.push_back(right);
            m_root = root;
        }
        return true;
    }
    size_type erase(const Key& key)
    {
        if (m_root == nullptr)
            return 0;
        const size_type erased = erase_node_(m_root, key);
        if (erased == 0)
            return 0;

        m_size -= erased;

        while ((m_root != nullptr) && (!m_root->leaf) && (m_root->children.size() == 1))
        {
            node_type* child = m_root->children.front();
            m_root->children.clear();
            delete m_root;
            m_root = child;
        }
        if ((m_root != nullptr) && (!m_root->leaf) && m_root->children.empty())
        {
            delete m_root;
            m_root = nullptr;
        }
        if ((m_root != nullptr) && m_root->leaf && m_root->keys.empty())
        {
            unlink_leaf_(m_root);
            delete m_root;
            m_root = nullptr;
        }
        if (m_root == nullptr)
        {
            m_head = nullptr;
            m_tail = nullptr;
        }
        return erased;
    }
private:
    static node_type* s_make_leaf()
    {
        node_type* node = new node_type{};
        node->leaf = true;
        node->keys.reserve(NodeCapacity + 1);
        node->values.reserve(NodeCapacity + 1);
        return node;
    }
    static node_type* s_make_internal()
    {
        node_type* node = new node_type{};
        node->leaf = false;
        node->keys.reserve(NodeCapacity + 1);
        node->children.reserve(NodeCapacity + 2);
        return node;
    }
    static void s_release_nodes(node_type* node) noexcept
    {
        if (node == nullptr)
            return;
        if (!node->leaf)
            for (node_type* child : node->children)
                s_release_nodes(child);
        delete node;
    }
    [[nodiscard]]
    node_type* find_leaf_(const Key& key) const noexcept
    {
        node_type* node = m_root;
        while ((node != nullptr) && (!node->leaf))
        {
            const auto position = std::upper_bound(node->keys.begin(), node->keys.end(), key, m_compare);
            node = node->children[static_cast<size_t>(position - node->keys.begin())];
        }
        return node;
    }
    void split_leaf_(node_type* node, std::optional<Key>& separator, node_type*& right)
    {
        node_type* sibling = s_make_leaf();
        const size_t split = node->keys.size() / 2;
        sibling->keys.assign(
            std::make_move_iterator(node->keys.begin() + static_cast<std::ptrdiff_t>(split)),
            std::make_move_iterator(node->keys.end())
        );
        sibling->values.assign(
            std::make_move_iterator(node->values.begin() + static_cast<std::ptrdiff_t>(split)),
            std::make_move_iterator(node->values.end())
        );
        node->keys.erase(node->keys.begin() + static_cast<std::ptrdiff_t>(split), node->keys.end());
        node->values.erase(node->values.begin() + static_cast<std::ptrdiff_t>(split), node->values.end());

        separator = sibling->keys.front();
        sibling->next = node->next;
        sibling->previous = node;
        if (node->next != nullptr)
            node->next->previous = sibling;
        else
            m_tail = sibling;
        node->next = sibling;
        right = sibling;
    }
    void split_internal_(node_type* node, std::optional<Key>& separator, node_type*& right)
    {
        node_type* sibling = s_make_internal();
        const size_t middle = node->keys.size() / 2;
        separator = std::move(node->keys[middle]);
        sibling->keys.assign(
            std::make_move_iterator(node->keys.begin() + static_cast<std::ptrdiff_t>(middle + 1)),
            std::make_move_iterator(node->keys.end())
        );
        sibling->children.assign(
            node->children.begin() + static_cast<std::ptrdiff_t>(middle + 1),
            node->children.end()
        );
        node->keys.erase(node->keys.begin() + static_cast<std::ptrdiff_t>(middle), node->keys.end());
        node->children.erase(
            node->children.begin() + static_cast<std::ptrdiff_t>(middle + 1),
            node->children.end()
        );
        right = sibling;
    }
    bool insert_node_(node_type* node, const Key& key, const Value& value, std::optional<Key>& separator, node_type*& right)
    {
        if (node->leaf)
        {
            const auto position = std::lower_bound(node->keys.begin(), node->keys.end(), key, m_compare);
            if ((position != node->keys.end()) && (!m_compare(key, *position)))
                return false;

            const size_t index = static_cast<size_t>(position - node->keys.begin());
            node->keys.insert(node->keys.begin() + static_cast<std::ptrdiff_t>(index), key);
            node->values.insert(node->values.begin() + static_cast<std::ptrdiff_t>(index), value);
            if (node->keys.size() > NodeCapacity)
                split_leaf_(node, separator, right);
            return true;
        }

        const auto position = std::upper_bound(node->keys.begin(), node->keys.end(), key, m_compare);
        const size_t index = static_cast<size_t>(position - node->keys.begin());
        std::optional<Key> child_separator;
        node_type* child_right = nullptr;
        if (!insert_node_(node->children[index], key, value, child_separator, child_right))
            return false;
        if (child_right != nullptr)
        {
            node->keys.insert(node->keys.begin() + static_cast<std::ptrdiff_t>(index), std::move(*child_separator));
            node->children.insert(
                node->children.begin() + static_cast<std::ptrdiff_t>(index + 1),
                child_right
            );
            if (node->keys.size() > NodeCapacity)
                split_internal_(node, separator, right);
        }
        return true;
    }
    static const Key& s_first_key(const node_type& node) noexcept
    {
        const node_type* current = std::addressof(node);
        while (!current->leaf)
            current = current->children.front();
        return current->keys.front();
    }
    void unlink_leaf_(node_type* node) noexcept
    {
        if (!node->leaf)
            return;
        if (node->previous != nullptr)
            node->previous->next = node->next;
        else
            m_head = node->next;
        if (node->next != nullptr)
            node->next->previous = node->previous;
        else
            m_tail = node->previous;
        node->next = nullptr;
        node->previous = nullptr;
    }
    size_type erase_node_(node_type* node, const Key& key)
    {
        if (node->leaf)
        {
            const auto position = std::lower_bound(node->keys.begin(), node->keys.end(), key, m_compare);
            if ((position == node->keys.end()) || m_compare(key, *position))
                return 0;
            const size_t index = static_cast<size_t>(position - node->keys.begin());
            node->keys.erase(node->keys.begin() + static_cast<std::ptrdiff_t>(index));
            node->values.erase(node->values.begin() + static_cast<std::ptrdiff_t>(index));
            return 1;
        }

        const auto position = std::upper_bound(node->keys.begin(), node->keys.end(), key, m_compare);
        const size_t index = static_cast<size_t>(position - node->keys.begin());
        const size_type erased = erase_node_(node->children[index], key);
        if (erased == 0)
            return 0;

        node_type* child = node->children[index];
        // Collapse internal nodes left with a single child (no keys means 1 or 0 children).
        while ((!child->leaf) && child->keys.empty() && (child->children.size() == 1))
        {
            node_type* grandchild = child->children.front();
            child->children.clear();
            child->keys.clear();
            node->children[index] = grandchild;
            delete child;
            child = grandchild;
        }
        if (child->keys.empty())
        {
            node->children.erase(node->children.begin() + static_cast<std::ptrdiff_t>(index));
            if (index > 0)
                node->keys.erase(node->keys.begin() + static_cast<std::ptrdiff_t>(index - 1));
            else if (!node->keys.empty())
                node->keys.erase(node->keys.begin());
            unlink_leaf_(child);
            delete child;
        }
        else if (index > 0)
        {
            node->keys[index - 1] = s_first_key(*node->children[index]);
        }
        return erased;
    }
    void copy_from_(const b_plus_tree& other)
    {
        if (other.m_root == nullptr)
            return;
        node_type* root = s_clone_node(other.m_root);
        std::vector<node_type*> leaves;
UNENNHEXIUM_TRY
        {
            s_collect_leaves(root, leaves);
            node_type* previous = nullptr;
            for (node_type* leaf : leaves)
            {
                leaf->previous = previous;
                if (previous != nullptr)
                    previous->next = leaf;
                previous = leaf;
            }
        }
UNENNHEXIUM_CATCH_ALL
        {
            s_release_nodes(root);
UNENNHEXIUM_RETHROW;
        }
        m_root = root;
        m_head = leaves.front();
        m_tail = leaves.back();
        m_size = other.m_size;
    }
    static node_type* s_clone_node(const node_type* source)
    {
        node_type* node = new node_type{};
        node->leaf = source->leaf;
UNENNHEXIUM_TRY
        {
            node->keys = source->keys;
            node->values = source->values;
            if (!source->leaf)
            {
                node->children.reserve(source->children.size());
                for (const node_type* child : source->children)
                    node->children.push_back(s_clone_node(child));
            }
        }
UNENNHEXIUM_CATCH_ALL
        {
            s_release_nodes(node);
UNENNHEXIUM_RETHROW;
        }
        return node;
    }
    static void s_collect_leaves(node_type* node, std::vector<node_type*>& leaves)
    {
        if (node == nullptr)
            return;
        if (node->leaf)
        {
            leaves.push_back(node);
            return;
        }
        for (node_type* child : node->children)
            s_collect_leaves(child, leaves);
    }
};
// MARK: index_tree
// Runtime index: key -> bucket of row pointers (a non-unique index may hold several rows per key).
template <typename Schema, typename IndexDecl>
requires (
    is_schema_v<Schema> &&
    is_index_v<IndexDecl> &&
    std::is_same_v<typename IndexDecl::row_type, typename Schema::row_type>
)
class index_tree final
{
public:
    using schema_type = Schema;
    using index_type = IndexDecl;
    using row_type = typename Schema::row_type;
    using key_type = typename IndexDecl::key_type;
    template <size_t Prefix>
    using prefix_key_type = typename IndexDecl::template prefix_key_type<Prefix>;
    using bucket_type = std::vector<row_type*>;
    using tree_type = b_plus_tree<key_type, bucket_type>;
    using size_type = typename tree_type::size_type;
private:
    tree_type m_tree {};
public:
    void insert(row_type& row)
    {
        const key_type key = make_key(row);
        bucket_type* bucket = m_tree.find(key);
        if (bucket == nullptr)
        {
            bucket_type created {};
            created.push_back(std::addressof(row));
            m_tree.insert(key, created);
        }
        else
        {
            bucket->push_back(std::addressof(row));
        }
    }
    // Remove one row from the bucket of its key.
    void erase(const row_type& row)
    {
        const key_type key = make_key(row);
        bucket_type* bucket = m_tree.find(key);
        if (bucket == nullptr)
            return;
        const row_type* pointer = std::addressof(row);
        auto iterator = std::find_if(
            bucket->begin(),
            bucket->end(),
            [pointer](const row_type* item)
            {
                return item == pointer;
            }
        );
        if (iterator != bucket->end())
            bucket->erase(iterator);
        if (bucket->empty())
            m_tree.erase(key);
    }
    // Look up by all columns of the key.
    template <typename Function>
    void for_each_match(const key_type& key, Function&& function) const
    {
        for_each_prefix_match<IndexDecl::column_count>(key, std::forward<Function>(function));
    }
    // Look up by the first Prefix columns of the key (prefix use of a composite index).
    template <size_t Prefix, typename Function>
    void for_each_prefix_match(const prefix_key_type<Prefix>& prefix, Function&& function) const
    {
        const auto compare = prefix_compare<Prefix>{};
        auto iterator = m_tree.lower_bound_as(prefix, compare);
        while ((iterator != m_tree.end()) && (compare_prefix_<Prefix>(iterator.key(), prefix) == 0))
        {
            for (row_type* row : iterator.value())
                function(row);
            ++iterator;
        }
    }
    // Range scan over the first Prefix columns: keys whose prefix is in [low, high] (inclusive).
    template <size_t Prefix, typename Function>
    void for_each_prefix_range(const prefix_key_type<Prefix>& low, const prefix_key_type<Prefix>& high, Function&& function) const
    {
        const auto compare = prefix_compare<Prefix>{};
        auto iterator = m_tree.lower_bound_as(low, compare);
        while (iterator != m_tree.end())
        {
            if (compare_prefix_<Prefix>(iterator.key(), high) > 0)
                break;
            for (row_type* row : iterator.value())
                function(row);
            ++iterator;
        }
    }
    [[nodiscard]]
    size_type size() const noexcept
    {
        return m_tree.size();
    }
    [[nodiscard]]
    bool empty() const noexcept
    {
        return m_tree.empty();
    }
    void clear() noexcept
    {
        m_tree.clear();
    }
    static key_type make_key(const row_type& row)
    {
        return make_key_(row, std::make_index_sequence<IndexDecl::column_count>{});
    }
private:
    template <size_t Prefix>
    struct prefix_compare final
    {
        template <typename Left, typename Right>
        bool operator()(const Left& lhs, const Right& rhs) const
        {
            return compare_prefix_<Prefix>(lhs, rhs) < 0;
        }
    };
    template <size_t Prefix, typename Left, typename Right>
    static int compare_prefix_(const Left& lhs, const Right& rhs)
    {
        return compare_prefix_impl_(lhs, rhs, std::make_index_sequence<Prefix>{});
    }
    template <typename Left, typename Right, size_t... Indices>
    static int compare_prefix_impl_(const Left& lhs, const Right& rhs, std::index_sequence<Indices ...>)
    {
        int result = 0;
        auto compare_one = [&result](const auto& left, const auto& right)
        {
            if (result != 0)
                return;
            if (left < right)
                result = -1;
            else if (right < left)
                result = 1;
        };
        (compare_one(std::get<Indices>(lhs), std::get<Indices>(rhs)), ...);
        return result;
    }
    template <size_t... Indices>
    static key_type make_key_(const row_type& row, std::index_sequence<Indices ...>)
    {
        return key_type{ row.*std::get<Indices>(IndexDecl::members) ... };
    }
};
}

#endif
