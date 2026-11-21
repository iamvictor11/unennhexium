// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_INTERNAL_KAWAII_UTL_HIERARCHY_BASE_HXX
#define KAWAII_INTERNAL_KAWAII_UTL_HIERARCHY_BASE_HXX
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace kawaii_internal::utl
{
// MARK: hierarchy_node_handle_T
struct hierarchy_node_handle_T
{
    std::uint32_t index { 0 };
    std::uint32_t generation { 0 };
    friend constexpr bool operator==(const hierarchy_node_handle_T&, const hierarchy_node_handle_T&) noexcept = default;
};

// MARK: keyed
struct keyed final {};

// MARK: hierarchy_detail
namespace hierarchy_detail
{
inline constexpr std::uint32_t INVALID_INDEX = 0;
inline constexpr std::uint32_t FREE_INDEX = 0xFFFF'FFFFu;

template <typename Keyed>
inline constexpr bool is_keyed_v = std::is_same_v<Keyed, keyed>;

// MARK: storage_T
template <typename T>
union storage_T
{
public:
    T value;
    char empty;
public:
    constexpr storage_T() noexcept : empty{ '\0' } {}
    storage_T(const storage_T&) = delete;
    storage_T& operator=(const storage_T&) = delete;
    constexpr ~storage_T() {}
};

// MARK: name_holder_T
template <bool Keyed>
struct name_holder_T
{
    std::string name;
};

template <>
struct name_holder_T<false>
{
};

// MARK: node_T
template <typename T, bool Keyed>
struct node_T
{
public:
    std::uint32_t parent { FREE_INDEX };
    std::uint32_t first_child { INVALID_INDEX };
    std::uint32_t last_child { INVALID_INDEX };
    std::uint32_t prev_sibling { INVALID_INDEX };
    std::uint32_t next_sibling { INVALID_INDEX };
    std::uint32_t generation { 1 };
    storage_T<T> storage;
    [[no_unique_address]] name_holder_T<Keyed> name;
public:
    constexpr node_T() noexcept : storage{} {}
    node_T(const node_T&) = delete;
    node_T& operator=(const node_T&) = delete;
    node_T(node_T&&) = delete;
    node_T& operator=(node_T&&) = delete;
    constexpr ~node_T() = default;
};

// MARK: node_name_of
template <typename T, bool Keyed>
constexpr auto node_name_of(const node_T<T, Keyed>& node) noexcept -> std::string_view
{
    if constexpr (Keyed)
        return std::string_view{ node.name.name.data(), node.name.name.size() };
    else
    {
        (void)node;
        return std::string_view{};
    }
}

// MARK: clear_name_of
template <typename T, bool Keyed>
constexpr void clear_name_of(node_T<T, Keyed>& node) noexcept
{
    if constexpr (Keyed)
        node.name.name.clear();
    else
        (void)node;
}

// MARK: move_name_of
template <typename T, bool Keyed>
constexpr void move_name_of(node_T<T, Keyed>& target, node_T<T, Keyed>& source)
{
    if constexpr (Keyed)
        target.name.name = std::move(source.name.name);
    else
    {
        (void)target;
        (void)source;
    }
}

// MARK: node_iterator_T
template <typename Arena>
class node_iterator_T final
{
public:
    using iterator_concept = std::forward_iterator_tag;
    using iterator_category = std::forward_iterator_tag;
    using value_type = hierarchy_node_handle_T;
    using difference_type = std::ptrdiff_t;
    using reference = hierarchy_node_handle_T;
    using pointer = void;
private:
    const Arena* m_owner { nullptr };
    std::uint32_t m_index { INVALID_INDEX };
public:
    constexpr node_iterator_T() noexcept = default;
    constexpr node_iterator_T(const Arena* owner, std::uint32_t index) noexcept :
        m_owner{ owner },
        m_index{ index } {}
public:
    constexpr auto operator*() const noexcept -> hierarchy_node_handle_T
    {
        assert(m_owner != nullptr && m_index != INVALID_INDEX && "hierarchy: dereference of end iterator");
        return m_owner->handle_of_(m_index);
    }
    constexpr auto operator++() noexcept -> node_iterator_T&
    {
        assert(m_owner != nullptr && m_index != INVALID_INDEX && "hierarchy: increment of end iterator");
        m_index = m_owner->slot_(m_index).next_sibling;
        return *this;
    }
    constexpr auto operator++(int) noexcept -> node_iterator_T
    {
        node_iterator_T temp{ *this };
        ++(*this);
        return temp;
    }
    friend constexpr bool operator==(const node_iterator_T&, const node_iterator_T&) noexcept = default;
};

// MARK: node_range_T
template <typename Iterator>
class node_range_T final
{
public:
    using iterator = Iterator;
    using const_iterator = Iterator;
private:
    iterator m_begin {};
    iterator m_end {};
public:
    constexpr node_range_T() noexcept = default;
    constexpr node_range_T(iterator first, iterator last) noexcept :
        m_begin{ first },
        m_end{ last } {}
public:
    constexpr auto begin() const noexcept -> iterator
    {
        return m_begin;
    }
    constexpr auto end() const noexcept -> iterator
    {
        return m_end;
    }
    constexpr bool empty() const noexcept
    {
        return m_begin == m_end;
    }
};

// MARK: dynamic_slots_T
template <typename T, bool Keyed>
class dynamic_slots_T final
{
public:
    using value_type = T;
    using node_type = node_T<T, Keyed>;
    static constexpr bool s_keyed = Keyed;
    static constexpr bool s_inline_slots = false;
    static constexpr bool s_stealable = true;
private:
    using node_allocator = std::allocator<node_type>;
    node_type* m_nodes { nullptr };
    std::uint32_t m_capacity { 0 };
public:
    constexpr dynamic_slots_T() noexcept = default;
    dynamic_slots_T(const dynamic_slots_T&) = delete;
    dynamic_slots_T& operator=(const dynamic_slots_T&) = delete;
    dynamic_slots_T(dynamic_slots_T&&) = delete;
    dynamic_slots_T& operator=(dynamic_slots_T&&) = delete;
    constexpr ~dynamic_slots_T() = default;
public:
    constexpr auto capacity() const noexcept -> std::uint32_t
    {
        return m_capacity;
    }
    constexpr auto slot(std::uint32_t index) noexcept -> node_type&
    {
        return m_nodes[index];
    }
    constexpr auto slot(std::uint32_t index) const noexcept -> const node_type&
    {
        return m_nodes[index];
    }
public:
    constexpr void ensure_capacity(std::uint32_t used, std::uint32_t required)
    {
        if (required <= m_capacity)
            return;
        assert(m_capacity < 0x8000'0000u && "hierarchy: slot index overflow");
        std::uint32_t new_capacity = m_capacity == 0 ? 4 : m_capacity * 2;
        while (new_capacity < required)
        {
            assert(new_capacity < 0x8000'0000u && "hierarchy: slot index overflow");
            new_capacity *= 2;
        }
        node_type* new_nodes = allocate_nodes_(new_capacity);
        std::uint32_t constructed = 0;
        bool node_pending = false;
        bool value_pending = false;
        try
        {
            while (constructed < used)
            {
                std::construct_at(new_nodes + constructed);
                node_pending = true;
                node_type& target = new_nodes[constructed];
                node_type& source = m_nodes[constructed];
                if (constructed != INVALID_INDEX && source.parent != FREE_INDEX)
                {
                    std::construct_at(
                        std::addressof(target.storage.value),
                        std::move_if_noexcept(source.storage.value)
                    );
                    value_pending = true;
                }
                target.parent = source.parent;
                target.first_child = source.first_child;
                target.last_child = source.last_child;
                target.prev_sibling = source.prev_sibling;
                target.next_sibling = source.next_sibling;
                target.generation = source.generation;
                move_name_of(target, source);
                value_pending = false;
                node_pending = false;
                ++constructed;
            }
        }
        catch (...)
        {
            if (node_pending)
            {
                if (value_pending)
                    std::destroy_at(std::addressof(new_nodes[constructed].storage.value));
                std::destroy_at(new_nodes + constructed);
            }
            for (std::uint32_t index = 0; index < constructed; ++index)
            {
                if (index != INVALID_INDEX && new_nodes[index].parent != FREE_INDEX)
                    std::destroy_at(std::addressof(new_nodes[index].storage.value));
                std::destroy_at(new_nodes + index);
            }
            deallocate_nodes_(new_nodes, new_capacity);
            throw;
        }
        for (std::uint32_t index = 0; index < used; ++index)
        {
            if (index != INVALID_INDEX && m_nodes[index].parent != FREE_INDEX)
                std::destroy_at(std::addressof(m_nodes[index].storage.value));
            std::destroy_at(m_nodes + index);
        }
        deallocate_nodes_(m_nodes, m_capacity);
        m_nodes = new_nodes;
        m_capacity = new_capacity;
    }
    constexpr void prepare_slot(std::uint32_t index)
    {
        assert(index < m_capacity && "hierarchy: slot out of capacity");
        std::construct_at(m_nodes + index);
    }
    constexpr void release_slots(std::uint32_t count) noexcept
    {
        if (m_nodes == nullptr)
            return;
        for (std::uint32_t index = 0; index < count; ++index)
            std::destroy_at(m_nodes + index);
        deallocate_nodes_(m_nodes, m_capacity);
        m_nodes = nullptr;
        m_capacity = 0;
    }
    constexpr void steal_from(dynamic_slots_T& other) noexcept
    {
        m_nodes = other.m_nodes;
        m_capacity = other.m_capacity;
        other.m_nodes = nullptr;
        other.m_capacity = 0;
    }
    constexpr void swap_with(dynamic_slots_T& other) noexcept
    {
        node_type* nodes = m_nodes;
        m_nodes = other.m_nodes;
        other.m_nodes = nodes;
        const std::uint32_t capacity_value = m_capacity;
        m_capacity = other.m_capacity;
        other.m_capacity = capacity_value;
    }
private:
    static constexpr void deallocate_nodes_(node_type* nodes, std::uint32_t capacity) noexcept
    {
        if (nodes == nullptr)
            return;
        node_allocator allocator{};
        std::allocator_traits<node_allocator>::deallocate(allocator, nodes, capacity);
    }
    static constexpr auto allocate_nodes_(std::uint32_t capacity) -> node_type*
    {
        node_allocator allocator{};
        return std::allocator_traits<node_allocator>::allocate(allocator, capacity);
    }
};

// MARK: fixed_slots_T
template <typename T, std::size_t SlotCount, bool Keyed>
class fixed_slots_T final
{
public:
    using value_type = T;
    using node_type = node_T<T, Keyed>;
    static constexpr bool s_keyed = Keyed;
    static constexpr bool s_inline_slots = true;
    static constexpr bool s_stealable = false;
private:
    node_type m_slots[SlotCount] {};
public:
    constexpr fixed_slots_T() noexcept = default;
    fixed_slots_T(const fixed_slots_T&) = delete;
    fixed_slots_T& operator=(const fixed_slots_T&) = delete;
    fixed_slots_T(fixed_slots_T&&) = delete;
    fixed_slots_T& operator=(fixed_slots_T&&) = delete;
    constexpr ~fixed_slots_T() = default;
public:
    constexpr auto capacity() const noexcept -> std::uint32_t
    {
        return static_cast<std::uint32_t>(SlotCount);
    }
    constexpr auto slot(std::uint32_t index) noexcept -> node_type&
    {
        return m_slots[index];
    }
    constexpr auto slot(std::uint32_t index) const noexcept -> const node_type&
    {
        return m_slots[index];
    }
public:
    constexpr void ensure_capacity(std::uint32_t, std::uint32_t required) noexcept
    {
        assert(required <= SlotCount && "fixed_hierarchy: capacity exceeded");
    }
    constexpr void prepare_slot(std::uint32_t) noexcept
    {
    }
    constexpr void release_slots(std::uint32_t) noexcept
    {
    }
};

// MARK: hierarchy_arena_T
template <typename Policy, typename Keyed>
class hierarchy_arena_T
{
    static_assert(
        std::is_same_v<Keyed, void> || std::is_same_v<Keyed, keyed>,
        "hierarchy requires void or keyed as the second template argument"
    );
    static_assert(Policy::s_keyed == is_keyed_v<Keyed>, "hierarchy policy keyed mode mismatch");
public:
    using value_type = typename Policy::value_type;
    using keyed_type = Keyed;
    using handle_type = hierarchy_node_handle_T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
private:
    static constexpr bool s_keyed = is_keyed_v<Keyed>;
    using node_type = typename Policy::node_type;
    static_assert(std::is_destructible_v<value_type>, "hierarchy requires a destructible element type");
    static_assert(!std::is_const_v<value_type>, "hierarchy requires a non-const element type");
    static_assert(!std::is_reference_v<value_type>, "hierarchy requires an object type");
public:
    using child_iterator = node_iterator_T<hierarchy_arena_T>;
    using const_child_iterator = child_iterator;
    using child_range = node_range_T<child_iterator>;
    using const_child_range = child_range;
    using root_iterator = child_iterator;
    using root_range = child_range;
private:
    template <typename IteratedArena> friend class node_iterator_T;
    Policy m_storage;
    std::uint32_t m_slot_count { 0 };
    std::uint32_t m_free_head { INVALID_INDEX };
    std::uint32_t m_first_root { INVALID_INDEX };
    std::uint32_t m_last_root { INVALID_INDEX };
    size_type m_size { 0 };
public:
    constexpr hierarchy_arena_T() noexcept
    {
        if constexpr (Policy::s_inline_slots)
            initialize_inline_slots_();
    }
    hierarchy_arena_T(const hierarchy_arena_T&) = delete;
    hierarchy_arena_T& operator=(const hierarchy_arena_T&) = delete;
    hierarchy_arena_T(hierarchy_arena_T&&) = delete;
    hierarchy_arena_T& operator=(hierarchy_arena_T&&) = delete;
    constexpr ~hierarchy_arena_T()
    {
        destroy_storage_();
    }
public:
    constexpr auto size() const noexcept -> size_type
    {
        return m_size;
    }
    constexpr bool empty() const noexcept
    {
        return m_size == 0;
    }
    constexpr auto roots() const noexcept -> root_range
    {
        return root_range{ root_iterator{ this, m_first_root }, root_iterator{ this, INVALID_INDEX } };
    }
public:
    constexpr auto contains(hierarchy_node_handle_T node_handle) const noexcept -> bool
    {
        if (node_handle.index == INVALID_INDEX || node_handle.index >= m_slot_count)
            return false;
        const node_type& node = slot_(node_handle.index);
        return node.generation == node_handle.generation && node.parent != FREE_INDEX;
    }
    constexpr auto get(hierarchy_node_handle_T node_handle) noexcept -> reference
    {
        assert(contains(node_handle) && "hierarchy::get: invalid handle");
        return value_of_(node_handle.index);
    }
    constexpr auto get(hierarchy_node_handle_T node_handle) const noexcept -> const_reference
    {
        assert(contains(node_handle) && "hierarchy::get: invalid handle");
        return value_of_(node_handle.index);
    }
    constexpr auto parent(hierarchy_node_handle_T node_handle) const noexcept -> hierarchy_node_handle_T
    {
        assert(contains(node_handle) && "hierarchy::parent: invalid handle");
        return handle_of_(slot_(node_handle.index).parent);
    }
    constexpr auto is_root(hierarchy_node_handle_T node_handle) const noexcept -> bool
    {
        assert(contains(node_handle) && "hierarchy::is_root: invalid handle");
        return slot_(node_handle.index).parent == INVALID_INDEX;
    }
    constexpr auto count_children(hierarchy_node_handle_T node_handle) const noexcept -> size_type
    {
        assert(contains(node_handle) && "hierarchy::count_children: invalid handle");
        size_type count = 0;
        for (std::uint32_t child = slot_(node_handle.index).first_child; child != INVALID_INDEX; child = slot_(child).next_sibling)
            ++count;
        return count;
    }
    constexpr auto children(hierarchy_node_handle_T node_handle) const noexcept -> child_range
    {
        assert(contains(node_handle) && "hierarchy::children: invalid handle");
        return child_range{
            child_iterator{ this, slot_(node_handle.index).first_child },
            child_iterator{ this, INVALID_INDEX }
        };
    }
public:
    template <typename... Args>
    constexpr auto emplace_back(hierarchy_node_handle_T parent_handle, Args&&... args) -> hierarchy_node_handle_T
    {
        assert(
            (parent_handle.index == INVALID_INDEX || contains(parent_handle)) &&
            "hierarchy::emplace_back: invalid parent handle"
        );
        const std::uint32_t index = create_node_(std::forward<Args>(args)...);
        if (parent_handle.index == INVALID_INDEX)
            link_root_back_(index);
        else
            link_child_back_(parent_handle.index, index);
        ++m_size;
        return handle_of_(index);
    }
    template <typename... Args>
    constexpr auto emplace_front(hierarchy_node_handle_T parent_handle, Args&&... args) -> hierarchy_node_handle_T
    {
        assert(
            (parent_handle.index == INVALID_INDEX || contains(parent_handle)) &&
            "hierarchy::emplace_front: invalid parent handle"
        );
        const std::uint32_t index = create_node_(std::forward<Args>(args)...);
        if (parent_handle.index == INVALID_INDEX)
            link_root_front_(index);
        else
            link_child_front_(parent_handle.index, index);
        ++m_size;
        return handle_of_(index);
    }
    template <typename... Args>
    constexpr auto insert(hierarchy_node_handle_T pos, hierarchy_node_handle_T parent_handle, Args&&... args) -> hierarchy_node_handle_T
    {
        assert(
            (parent_handle.index == INVALID_INDEX || contains(parent_handle)) &&
            "hierarchy::insert: invalid parent handle"
        );
        if (pos.index != INVALID_INDEX)
        {
            assert(contains(pos) && "hierarchy::insert: invalid position handle");
            if (parent_handle.index == INVALID_INDEX)
                assert(slot_(pos.index).parent == INVALID_INDEX && "hierarchy::insert: position is not a root");
            else
                assert(slot_(pos.index).parent == parent_handle.index && "hierarchy::insert: position is not a child of parent");
        }
        const std::uint32_t index = create_node_(std::forward<Args>(args)...);
        if (pos.index == INVALID_INDEX)
        {
            if (parent_handle.index == INVALID_INDEX)
                link_root_back_(index);
            else
                link_child_back_(parent_handle.index, index);
        }
        else
            link_before_(pos.index, index);
        ++m_size;
        return handle_of_(index);
    }
    template <typename U>
    constexpr auto push_back(hierarchy_node_handle_T parent_handle, U&& value) -> hierarchy_node_handle_T
    {
        return emplace_back(parent_handle, std::forward<U>(value));
    }
    template <typename U>
    constexpr auto push_front(hierarchy_node_handle_T parent_handle, U&& value) -> hierarchy_node_handle_T
    {
        return emplace_front(parent_handle, std::forward<U>(value));
    }
public:
    constexpr auto erase(hierarchy_node_handle_T node_handle) -> size_type
    {
        assert(contains(node_handle) && "hierarchy::erase: invalid handle");
        detach_(node_handle.index);
        const size_type removed = destroy_subtree_(node_handle.index);
        m_size -= removed;
        return removed;
    }
    constexpr auto erase_promote(hierarchy_node_handle_T node_handle) -> hierarchy_node_handle_T
    {
        assert(contains(node_handle) && "hierarchy::erase_promote: invalid handle");
        const std::uint32_t index = node_handle.index;
        const std::uint32_t parent_index = slot_(index).parent;
        const std::uint32_t prev = slot_(index).prev_sibling;
        const std::uint32_t next = slot_(index).next_sibling;
        const std::uint32_t first = slot_(index).first_child;
        const std::uint32_t last = slot_(index).last_child;
        if (first != INVALID_INDEX)
        {
            for (std::uint32_t child = first; child != INVALID_INDEX; child = slot_(child).next_sibling)
                slot_(child).parent = parent_index;
            slot_(first).prev_sibling = prev;
            slot_(last).next_sibling = next;
            if (prev != INVALID_INDEX)
                slot_(prev).next_sibling = first;
            else if (parent_index != INVALID_INDEX)
                slot_(parent_index).first_child = first;
            else
                m_first_root = first;
            if (next != INVALID_INDEX)
                slot_(next).prev_sibling = last;
            else if (parent_index != INVALID_INDEX)
                slot_(parent_index).last_child = last;
            else
                m_last_root = last;
        }
        else
        {
            if (prev != INVALID_INDEX)
                slot_(prev).next_sibling = next;
            else if (parent_index != INVALID_INDEX)
                slot_(parent_index).first_child = next;
            else
                m_first_root = next;
            if (next != INVALID_INDEX)
                slot_(next).prev_sibling = prev;
            else if (parent_index != INVALID_INDEX)
                slot_(parent_index).last_child = prev;
            else
                m_last_root = prev;
        }
        std::destroy_at(std::addressof(slot_(index).storage.value));
        release_slot_(index);
        --m_size;
        return handle_of_(parent_index);
    }
    constexpr auto extract(hierarchy_node_handle_T node_handle) -> hierarchy_node_handle_T
    {
        assert(contains(node_handle) && "hierarchy::extract: invalid handle");
        if (slot_(node_handle.index).parent == INVALID_INDEX)
            return node_handle;
        detach_(node_handle.index);
        link_root_back_(node_handle.index);
        return node_handle;
    }
    constexpr auto extract_children(hierarchy_node_handle_T node_handle) -> hierarchy_node_handle_T
    {
        assert(contains(node_handle) && "hierarchy::extract_children: invalid handle");
        const std::uint32_t index = node_handle.index;
        const std::uint32_t first = slot_(index).first_child;
        if (first == INVALID_INDEX)
            return node_handle;
        const std::uint32_t last = slot_(index).last_child;
        const std::uint32_t parent_index = slot_(index).parent;
        const std::uint32_t next = slot_(index).next_sibling;
        for (std::uint32_t child = first; child != INVALID_INDEX; child = slot_(child).next_sibling)
            slot_(child).parent = parent_index;
        slot_(first).prev_sibling = index;
        slot_(last).next_sibling = next;
        slot_(index).next_sibling = first;
        slot_(index).first_child = INVALID_INDEX;
        slot_(index).last_child = INVALID_INDEX;
        if (next != INVALID_INDEX)
            slot_(next).prev_sibling = last;
        else if (parent_index != INVALID_INDEX)
            slot_(parent_index).last_child = last;
        else
            m_last_root = last;
        return node_handle;
    }
    constexpr void clear() noexcept
    {
        for (std::uint32_t index = 1; index < m_slot_count; ++index)
        {
            node_type& node = slot_(index);
            if (node.parent == FREE_INDEX)
                continue;
            std::destroy_at(std::addressof(node.storage.value));
            clear_name_of(node);
            assert(node.generation != 0xFFFF'FFFFu && "hierarchy: generation overflow");
            ++node.generation;
            node.parent = FREE_INDEX;
            node.first_child = INVALID_INDEX;
            node.last_child = INVALID_INDEX;
            node.prev_sibling = INVALID_INDEX;
            node.next_sibling = m_free_head;
            m_free_head = index;
        }
        m_first_root = INVALID_INDEX;
        m_last_root = INVALID_INDEX;
        m_size = 0;
    }
public:
    template <typename Fn>
    constexpr void for_each_preorder(Fn&& fn)
    {
        auto& callable = fn;
        for (std::uint32_t root = m_first_root; root != INVALID_INDEX; root = slot_(root).next_sibling)
            preorder_(root, callable);
    }
    template <typename Fn>
    constexpr void for_each_preorder(Fn&& fn) const
    {
        auto& callable = fn;
        for (std::uint32_t root = m_first_root; root != INVALID_INDEX; root = slot_(root).next_sibling)
            preorder_const_(root, callable);
    }
    template <typename Fn>
    constexpr void for_each_postorder(Fn&& fn)
    {
        auto& callable = fn;
        for (std::uint32_t root = m_first_root; root != INVALID_INDEX; root = slot_(root).next_sibling)
            postorder_(root, callable);
    }
    template <typename Fn>
    constexpr void for_each_postorder(Fn&& fn) const
    {
        auto& callable = fn;
        for (std::uint32_t root = m_first_root; root != INVALID_INDEX; root = slot_(root).next_sibling)
            postorder_const_(root, callable);
    }
    template <typename Fn>
    constexpr void for_each_breadth_first(Fn&& fn)
    {
        auto& callable = fn;
        for (size_type depth = 0; ; ++depth)
        {
            bool visited = false;
            for (std::uint32_t root = m_first_root; root != INVALID_INDEX; root = slot_(root).next_sibling)
            {
                if (visit_depth_(root, depth, 0, callable))
                    visited = true;
            }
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
            for (std::uint32_t root = m_first_root; root != INVALID_INDEX; root = slot_(root).next_sibling)
            {
                if (visit_depth_const_(root, depth, 0, callable))
                    visited = true;
            }
            if (!visited)
                break;
        }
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
        sort_root_chain_(compare);
        for (std::uint32_t root = m_first_root; root != INVALID_INDEX; root = slot_(root).next_sibling)
            sort_subtree_(root, compare);
    }
    constexpr void sort(hierarchy_node_handle_T parent_handle)
    {
        sort(parent_handle, std::less<value_type>{});
    }
    template <typename Compare>
    requires (std::predicate<Compare&, value_type&, value_type&>)
    constexpr void sort(hierarchy_node_handle_T parent_handle, Compare&& cmp)
    {
        auto& compare = cmp;
        if (parent_handle.index == INVALID_INDEX)
        {
            sort_root_chain_(compare);
            return;
        }
        assert(contains(parent_handle) && "hierarchy::sort: invalid parent handle");
        sort_child_chain_(parent_handle.index, compare);
    }
public:
    constexpr auto operator==(const hierarchy_arena_T& other) const -> bool
    {
        if (m_size != other.m_size)
            return false;
        return equal_chain_(m_first_root, other, other.m_first_root);
    }
    constexpr auto operator!=(const hierarchy_arena_T& other) const -> bool
    {
        return !(*this == other);
    }
public:
    template <typename KeyedT = Keyed>
    requires (std::is_same_v<KeyedT, keyed>)
    constexpr auto name(hierarchy_node_handle_T node_handle) const noexcept -> std::string_view
    {
        assert(contains(node_handle) && "hierarchy::name: invalid handle");
        return node_name_of(slot_(node_handle.index));
    }
    template <typename KeyedT = Keyed>
    requires (std::is_same_v<KeyedT, keyed>)
    constexpr void set_name(hierarchy_node_handle_T node_handle, std::string_view value)
    {
        assert(contains(node_handle) && "hierarchy::set_name: invalid handle");
        assert(value.find('/') == std::string_view::npos && "hierarchy::set_name: node name must not contain '/'");
        node_type& node = slot_(node_handle.index);
        node.name.name.clear();
        if (!value.empty())
            node.name.name.assign(value.data(), value.size());
    }
    template <typename KeyedT = Keyed>
    requires (std::is_same_v<KeyedT, keyed>)
    constexpr auto find(std::string_view path) const noexcept -> hierarchy_node_handle_T
    {
        return find_relative_(INVALID_INDEX, path);
    }
    template <typename KeyedT = Keyed>
    requires (std::is_same_v<KeyedT, keyed>)
    constexpr auto find(hierarchy_node_handle_T parent_handle, std::string_view path) const noexcept
-> hierarchy_node_handle_T
    {
        assert(contains(parent_handle) && "hierarchy::find: invalid parent handle");
        return find_relative_(parent_handle.index, path);
    }
    template <typename KeyedT = Keyed>
    requires (std::is_same_v<KeyedT, keyed>)
    constexpr auto find_or_null(std::string_view path) const noexcept -> hierarchy_node_handle_T
    {
        return find(path);
    }
    template <typename KeyedT = Keyed>
    requires (std::is_same_v<KeyedT, keyed>)
    constexpr auto find_or_null(hierarchy_node_handle_T parent_handle, std::string_view path) const noexcept -> hierarchy_node_handle_T
    {
        return find(parent_handle, path);
    }
protected:
    constexpr void destroy_storage_() noexcept
    {
        destroy_values_();
        m_storage.release_slots(m_slot_count);
        m_slot_count = 0;
        m_free_head = INVALID_INDEX;
        m_first_root = INVALID_INDEX;
        m_last_root = INVALID_INDEX;
        m_size = 0;
    }
    constexpr void steal_storage_(hierarchy_arena_T& other) noexcept
    {
        static_assert(Policy::s_stealable, "hierarchy: storage policy does not support stealing");
        m_storage.steal_from(other.m_storage);
        m_slot_count = other.m_slot_count;
        m_free_head = other.m_free_head;
        m_first_root = other.m_first_root;
        m_last_root = other.m_last_root;
        m_size = other.m_size;
        other.m_slot_count = 0;
        other.m_free_head = INVALID_INDEX;
        other.m_first_root = INVALID_INDEX;
        other.m_last_root = INVALID_INDEX;
        other.m_size = 0;
    }
    constexpr void swap_storage_(hierarchy_arena_T& other) noexcept
    {
        static_assert(Policy::s_stealable, "hierarchy: storage policy does not support swapping");
        m_storage.swap_with(other.m_storage);
        std::uint32_t value = m_slot_count;
        m_slot_count = other.m_slot_count;
        other.m_slot_count = value;
        value = m_free_head;
        m_free_head = other.m_free_head;
        other.m_free_head = value;
        value = m_first_root;
        m_first_root = other.m_first_root;
        other.m_first_root = value;
        value = m_last_root;
        m_last_root = other.m_last_root;
        other.m_last_root = value;
        const size_type size_value = m_size;
        m_size = other.m_size;
        other.m_size = size_value;
    }
    template <bool Move, typename Source>
    constexpr void clone_from_(Source& other)
    {
        clear();
        for (std::uint32_t root = other.m_first_root; root != INVALID_INDEX; root = other.slot_(root).next_sibling)
            this->template clone_subtree_<Move>(other, root, hierarchy_node_handle_T{});
    }
    template <typename Source>
    constexpr void move_inline_slots_(Source& other)
    {
        static_assert(Policy::s_inline_slots, "hierarchy: inline slot transfer requires an inline policy");
        const std::uint32_t capacity = m_storage.capacity();
        assert(capacity == other.m_storage.capacity() && "fixed_hierarchy: capacity mismatch");
        for (std::uint32_t index = 1; index < capacity; ++index)
        {
            node_type& target = slot_(index);
            auto& source = other.slot_(index);
            if (source.parent != FREE_INDEX)
                std::construct_at(std::addressof(target.storage.value), std::move(source.storage.value));
            target.parent = source.parent;
            target.first_child = source.first_child;
            target.last_child = source.last_child;
            target.prev_sibling = source.prev_sibling;
            target.next_sibling = source.next_sibling;
            target.generation = source.generation;
            if constexpr (s_keyed)
                target.name.name = std::move(source.name.name);
        }
        m_slot_count = other.m_slot_count;
        m_free_head = other.m_free_head;
        m_first_root = other.m_first_root;
        m_last_root = other.m_last_root;
        m_size = other.m_size;
    }
private:
    template <bool Move, typename Source>
    constexpr auto clone_subtree_(Source& other, std::uint32_t index, hierarchy_node_handle_T parent_handle) -> hierarchy_node_handle_T
    {
        hierarchy_node_handle_T copied{};
        if constexpr (Move)
            copied = emplace_back(parent_handle, std::move(other.value_of_(index)));
        else
            copied = emplace_back(parent_handle, other.value_of_(index));
        if constexpr (s_keyed)
        {
            if constexpr (Move)
                slot_(copied.index).name.name = std::move(other.slot_(index).name.name);
            else
                slot_(copied.index).name.name = other.slot_(index).name.name;
        }
        for (std::uint32_t child = other.slot_(index).first_child; child != INVALID_INDEX; child = other.slot_(child).next_sibling)
            this->template clone_subtree_<Move>(other, child, copied);
        return copied;
    }
    constexpr void initialize_inline_slots_() noexcept
    {
        const std::uint32_t capacity = m_storage.capacity();
        assert(capacity >= 2 && "fixed_hierarchy: at least one usable slot plus the sentinel is required");
        node_type& sentinel = slot_(0);
        sentinel.parent = INVALID_INDEX;
        sentinel.first_child = INVALID_INDEX;
        sentinel.last_child = INVALID_INDEX;
        sentinel.prev_sibling = INVALID_INDEX;
        sentinel.next_sibling = INVALID_INDEX;
        sentinel.generation = 1;
        for (std::uint32_t index = 1; index < capacity; ++index)
        {
            node_type& node = slot_(index);
            node.parent = FREE_INDEX;
            node.first_child = INVALID_INDEX;
            node.last_child = INVALID_INDEX;
            node.prev_sibling = INVALID_INDEX;
            node.next_sibling = index + 1 < capacity ? index + 1 : INVALID_INDEX;
            node.generation = 1;
        }
        m_slot_count = capacity;
        m_free_head = 1;
        m_first_root = INVALID_INDEX;
        m_last_root = INVALID_INDEX;
        m_size = 0;
    }
    constexpr void destroy_values_() noexcept
    {
        for (std::uint32_t index = 1; index < m_slot_count; ++index)
        {
            node_type& node = slot_(index);
            if (node.parent != FREE_INDEX)
                std::destroy_at(std::addressof(node.storage.value));
        }
    }
    constexpr auto slot_(std::uint32_t index) noexcept -> node_type&
    {
        return m_storage.slot(index);
    }
    constexpr auto slot_(std::uint32_t index) const noexcept -> const node_type&
    {
        return m_storage.slot(index);
    }
    constexpr auto value_of_(std::uint32_t index) noexcept -> value_type&
    {
        return slot_(index).storage.value;
    }
    constexpr auto value_of_(std::uint32_t index) const noexcept -> const value_type&
    {
        return slot_(index).storage.value;
    }
    constexpr auto handle_of_(std::uint32_t index) const noexcept -> hierarchy_node_handle_T
    {
        if (index == INVALID_INDEX)
            return hierarchy_node_handle_T{};
        return hierarchy_node_handle_T{ index, slot_(index).generation };
    }
    constexpr void ensure_sentinel_()
    {
        if (m_slot_count != 0)
            return;
        m_storage.ensure_capacity(0, 1);
        m_storage.prepare_slot(0);
        ++m_slot_count;
        node_type& sentinel = slot_(0);
        sentinel.parent = INVALID_INDEX;
        sentinel.first_child = INVALID_INDEX;
        sentinel.last_child = INVALID_INDEX;
        sentinel.prev_sibling = INVALID_INDEX;
        sentinel.next_sibling = INVALID_INDEX;
        sentinel.generation = 1;
    }
    constexpr auto acquire_slot_() -> std::uint32_t
    {
        ensure_sentinel_();
        std::uint32_t index = INVALID_INDEX;
        if (m_free_head != INVALID_INDEX)
        {
            index = m_free_head;
            node_type& node = slot_(index);
            m_free_head = node.next_sibling;
            node.parent = INVALID_INDEX;
            node.first_child = INVALID_INDEX;
            node.last_child = INVALID_INDEX;
            node.prev_sibling = INVALID_INDEX;
            node.next_sibling = INVALID_INDEX;
            clear_name_of(node);
        }
        else
        {
            index = m_slot_count;
            m_storage.ensure_capacity(m_slot_count, m_slot_count + 1);
            m_storage.prepare_slot(index);
            ++m_slot_count;
            node_type& node = slot_(index);
            node.parent = INVALID_INDEX;
            node.first_child = INVALID_INDEX;
            node.last_child = INVALID_INDEX;
            node.prev_sibling = INVALID_INDEX;
            node.next_sibling = INVALID_INDEX;
            node.generation = 1;
        }
        return index;
    }
    constexpr void release_slot_(std::uint32_t index) noexcept
    {
        assert(index != INVALID_INDEX && "hierarchy: release of sentinel slot");
        assert(index < m_slot_count && "hierarchy: release of unknown slot");
        node_type& node = slot_(index);
        assert(node.generation != 0xFFFF'FFFFu && "hierarchy: generation overflow");
        ++node.generation;
        clear_name_of(node);
        node.parent = FREE_INDEX;
        node.first_child = INVALID_INDEX;
        node.last_child = INVALID_INDEX;
        node.prev_sibling = INVALID_INDEX;
        node.next_sibling = m_free_head;
        m_free_head = index;
    }
    template <typename... Args>
    constexpr auto create_node_(Args&&... args) -> std::uint32_t
    {
        const std::uint32_t index = acquire_slot_();
        try
        {
            std::construct_at(std::addressof(slot_(index).storage.value), std::forward<Args>(args)...);
        }
        catch (...)
        {
            release_slot_(index);
            throw;
        }
        return index;
    }
    constexpr void link_root_back_(std::uint32_t index) noexcept
    {
        node_type& node = slot_(index);
        node.parent = INVALID_INDEX;
        node.prev_sibling = m_last_root;
        node.next_sibling = INVALID_INDEX;
        if (m_last_root != INVALID_INDEX)
            slot_(m_last_root).next_sibling = index;
        else
            m_first_root = index;
        m_last_root = index;
    }
    constexpr void link_root_front_(std::uint32_t index) noexcept
    {
        node_type& node = slot_(index);
        node.parent = INVALID_INDEX;
        node.prev_sibling = INVALID_INDEX;
        node.next_sibling = m_first_root;
        if (m_first_root != INVALID_INDEX)
            slot_(m_first_root).prev_sibling = index;
        else
            m_last_root = index;
        m_first_root = index;
    }
    constexpr void link_child_back_(std::uint32_t parent_index, std::uint32_t index) noexcept
    {
        node_type& node = slot_(index);
        node.parent = parent_index;
        node.prev_sibling = slot_(parent_index).last_child;
        node.next_sibling = INVALID_INDEX;
        if (slot_(parent_index).last_child != INVALID_INDEX)
            slot_(slot_(parent_index).last_child).next_sibling = index;
        else
            slot_(parent_index).first_child = index;
        slot_(parent_index).last_child = index;
    }
    constexpr void link_child_front_(std::uint32_t parent_index, std::uint32_t index) noexcept
    {
        node_type& node = slot_(index);
        node.parent = parent_index;
        node.prev_sibling = INVALID_INDEX;
        node.next_sibling = slot_(parent_index).first_child;
        if (slot_(parent_index).first_child != INVALID_INDEX)
            slot_(slot_(parent_index).first_child).prev_sibling = index;
        else
            slot_(parent_index).last_child = index;
        slot_(parent_index).first_child = index;
    }
    constexpr void link_before_(std::uint32_t pos, std::uint32_t index) noexcept
    {
        node_type& node = slot_(index);
        const std::uint32_t parent_index = slot_(pos).parent;
        const std::uint32_t prev = slot_(pos).prev_sibling;
        node.parent = parent_index;
        node.prev_sibling = prev;
        node.next_sibling = pos;
        if (prev != INVALID_INDEX)
            slot_(prev).next_sibling = index;
        else if (parent_index != INVALID_INDEX)
            slot_(parent_index).first_child = index;
        else
            m_first_root = index;
        slot_(pos).prev_sibling = index;
    }
    constexpr void detach_(std::uint32_t index) noexcept
    {
        node_type& node = slot_(index);
        const std::uint32_t parent_index = node.parent;
        const std::uint32_t prev = node.prev_sibling;
        const std::uint32_t next = node.next_sibling;
        if (parent_index != INVALID_INDEX)
        {
            if (prev != INVALID_INDEX)
                slot_(prev).next_sibling = next;
            else
                slot_(parent_index).first_child = next;
            if (next != INVALID_INDEX)
                slot_(next).prev_sibling = prev;
            else
                slot_(parent_index).last_child = prev;
        }
        else
        {
            if (prev != INVALID_INDEX)
                slot_(prev).next_sibling = next;
            else
                m_first_root = next;
            if (next != INVALID_INDEX)
                slot_(next).prev_sibling = prev;
            else
                m_last_root = prev;
        }
        node.parent = INVALID_INDEX;
        node.prev_sibling = INVALID_INDEX;
        node.next_sibling = INVALID_INDEX;
    }
    constexpr auto destroy_subtree_(std::uint32_t index) -> size_type
    {
        size_type removed = 0;
        std::uint32_t child = slot_(index).first_child;
        while (child != INVALID_INDEX)
        {
            const std::uint32_t next = slot_(child).next_sibling;
            removed += destroy_subtree_(child);
            child = next;
        }
        std::destroy_at(std::addressof(slot_(index).storage.value));
        release_slot_(index);
        return removed + 1;
    }
private:
    template <typename Compare>
    constexpr void sort_root_chain_(Compare& compare)
    {
        if (m_first_root == INVALID_INDEX || slot_(m_first_root).next_sibling == INVALID_INDEX)
            return;
        const std::uint32_t sorted = merge_sort_(m_first_root, compare);
        std::uint32_t previous = INVALID_INDEX;
        for (std::uint32_t node = sorted; node != INVALID_INDEX; node = slot_(node).next_sibling)
        {
            slot_(node).prev_sibling = previous;
            previous = node;
        }
        m_first_root = sorted;
        m_last_root = previous;
    }
    template <typename Compare>
    constexpr void sort_child_chain_(std::uint32_t parent_index, Compare& compare)
    {
        const std::uint32_t first = slot_(parent_index).first_child;
        if (first == INVALID_INDEX || slot_(first).next_sibling == INVALID_INDEX)
            return;
        const std::uint32_t sorted = merge_sort_(first, compare);
        std::uint32_t previous = INVALID_INDEX;
        for (std::uint32_t node = sorted; node != INVALID_INDEX; node = slot_(node).next_sibling)
        {
            slot_(node).prev_sibling = previous;
            previous = node;
        }
        slot_(parent_index).first_child = sorted;
        slot_(parent_index).last_child = previous;
    }
    template <typename Compare>
    constexpr auto merge_sort_(std::uint32_t head, Compare& compare) -> std::uint32_t
    {
        if (head == INVALID_INDEX || slot_(head).next_sibling == INVALID_INDEX)
            return head;
        std::uint32_t slow = head;
        std::uint32_t fast = slot_(head).next_sibling;
        while (fast != INVALID_INDEX && slot_(fast).next_sibling != INVALID_INDEX)
        {
            slow = slot_(slow).next_sibling;
            fast = slot_(slot_(fast).next_sibling).next_sibling;
        }
        const std::uint32_t right_head = slot_(slow).next_sibling;
        slot_(slow).next_sibling = INVALID_INDEX;
        const std::uint32_t left = merge_sort_(head, compare);
        const std::uint32_t right = merge_sort_(right_head, compare);
        return merge_(left, right, compare);
    }
    template <typename Compare>
    constexpr auto merge_(std::uint32_t left, std::uint32_t right, Compare& compare) -> std::uint32_t
    {
        std::uint32_t merged = INVALID_INDEX;
        std::uint32_t last = INVALID_INDEX;
        while (left != INVALID_INDEX && right != INVALID_INDEX)
        {
            std::uint32_t chosen = INVALID_INDEX;
            if (compare(value_of_(right), value_of_(left)))
            {
                chosen = right;
                right = slot_(right).next_sibling;
            }
            else
            {
                chosen = left;
                left = slot_(left).next_sibling;
            }
            if (last != INVALID_INDEX)
                slot_(last).next_sibling = chosen;
            else
                merged = chosen;
            last = chosen;
        }
        const std::uint32_t rest = left != INVALID_INDEX ? left : right;
        if (last != INVALID_INDEX)
            slot_(last).next_sibling = rest;
        else
            merged = rest;
        return merged;
    }
    template <typename Compare>
    constexpr void sort_subtree_(std::uint32_t index, Compare& compare)
    {
        sort_child_chain_(index, compare);
        for (std::uint32_t child = slot_(index).first_child; child != INVALID_INDEX; child = slot_(child).next_sibling)
            sort_subtree_(child, compare);
    }
private:
    template <typename Fn>
    constexpr void preorder_(std::uint32_t index, Fn& fn)
    {
        fn(handle_of_(index), value_of_(index));
        for (std::uint32_t child = slot_(index).first_child; child != INVALID_INDEX; child = slot_(child).next_sibling)
            preorder_(child, fn);
    }
    template <typename Fn>
    constexpr void preorder_const_(std::uint32_t index, Fn& fn) const
    {
        fn(handle_of_(index), value_of_(index));
        for (std::uint32_t child = slot_(index).first_child; child != INVALID_INDEX; child = slot_(child).next_sibling)
            preorder_const_(child, fn);
    }
    template <typename Fn>
    constexpr void postorder_(std::uint32_t index, Fn& fn)
    {
        for (std::uint32_t child = slot_(index).first_child; child != INVALID_INDEX; child = slot_(child).next_sibling)
            postorder_(child, fn);
        fn(handle_of_(index), value_of_(index));
    }
    template <typename Fn>
    constexpr void postorder_const_(std::uint32_t index, Fn& fn) const
    {
        for (std::uint32_t child = slot_(index).first_child; child != INVALID_INDEX; child = slot_(child).next_sibling)
            postorder_const_(child, fn);
        fn(handle_of_(index), value_of_(index));
    }
    template <typename Fn>
    constexpr auto visit_depth_(std::uint32_t index, size_type target, size_type depth, Fn& fn) -> bool
    {
        if (depth == target)
        {
            fn(handle_of_(index), value_of_(index));
            return true;
        }
        bool visited = false;
        for (std::uint32_t child = slot_(index).first_child; child != INVALID_INDEX; child = slot_(child).next_sibling)
        {
            if (visit_depth_(child, target, depth + 1, fn))
                visited = true;
        }
        return visited;
    }
    template <typename Fn>
    constexpr auto visit_depth_const_(std::uint32_t index, size_type target, size_type depth, Fn& fn) const -> bool
    {
        if (depth == target)
        {
            fn(handle_of_(index), value_of_(index));
            return true;
        }
        bool visited = false;
        for (std::uint32_t child = slot_(index).first_child; child != INVALID_INDEX; child = slot_(child).next_sibling)
        {
            if (visit_depth_const_(child, target, depth + 1, fn))
                visited = true;
        }
        return visited;
    }
private:
    constexpr auto equal_chain_(std::uint32_t left, const hierarchy_arena_T& other, std::uint32_t right) const -> bool
    {
        while (left != INVALID_INDEX && right != INVALID_INDEX)
        {
            if (!(value_of_(left) == other.value_of_(right)))
                return false;
            if (!equal_chain_(slot_(left).first_child, other, other.slot_(right).first_child))
                return false;
            left = slot_(left).next_sibling;
            right = other.slot_(right).next_sibling;
        }
        return left == INVALID_INDEX && right == INVALID_INDEX;
    }
    constexpr auto find_relative_(std::uint32_t parent_index, std::string_view path) const noexcept -> hierarchy_node_handle_T
    {
        std::size_t position = 0;
        std::uint32_t current = parent_index;
        bool matched = false;
        while (true)
        {
            while (position < path.size() && path[position] == '/')
                ++position;
            if (position == path.size())
                break;
            const std::size_t start = position;
            while (position < path.size() && path[position] != '/')
                ++position;
            const std::string_view segment = path.substr(start, position - start);
            std::uint32_t child = current == INVALID_INDEX ? m_first_root : slot_(current).first_child;
            std::uint32_t found = INVALID_INDEX;
            while (child != INVALID_INDEX)
            {
                const std::string_view child_name = node_name_of(slot_(child));
                if (!child_name.empty() && child_name == segment)
                {
                    found = child;
                    break;
                }
                child = slot_(child).next_sibling;
            }
            if (found == INVALID_INDEX)
                return hierarchy_node_handle_T{};
            current = found;
            matched = true;
        }
        if (!matched || current == INVALID_INDEX)
            return hierarchy_node_handle_T{};
        return handle_of_(current);
    }
};
}
}
namespace kawaii::utl
{
using ::kawaii_internal::utl::keyed;
using hierarchy_node_handle = ::kawaii_internal::utl::hierarchy_node_handle_T;
}

#endif
