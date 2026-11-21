// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_TRIE_HXX
#define KAWAII_UTL_KAWAII_UTL_TRIE_HXX
#include <bit>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace kawaii_internal::utl
{
namespace trie_detail
{
// MARK: trie_base_T
class trie_base_T
{
protected:
    using int_allocator = std::allocator<int32_t>;
    using terminal_allocator = std::allocator<std::uint8_t>;
    using word_allocator = std::allocator<std::uint64_t>;
    static constexpr int32_t s_initialCapacity { 64 };
    static constexpr int32_t s_noNode { -1 };
    static constexpr int32_t s_noSlot { -1 };
    static constexpr size_t s_noPending { std::string_view::npos };
    static constexpr int32_t s_maxCapacity { std::numeric_limits<int32_t>::max() / 2 };
    static constexpr int32_t s_maxAttempts { 24 };
    static constexpr int32_t s_wordBits { 64 };
    static constexpr int32_t s_compressFloor { 64 };
    static constexpr std::uint64_t s_allFreeBits { std::numeric_limits<std::uint64_t>::max() };
    static constexpr std::uint64_t s_oneBit { 1 };
protected:
    int32_t* m_base { nullptr };
    int32_t* m_check { nullptr };
    std::uint8_t* m_terminal { nullptr };
    std::uint64_t* m_freeBits { nullptr };
    int32_t m_firstFree { s_noSlot };
    int32_t m_capacity { 0 };
    int32_t m_used { 0 };
    int32_t m_keyCount { 0 };
private:
    static constexpr int32_t words_for_(const int32_t capacity) noexcept
    {
        return (capacity + s_wordBits - 1) / s_wordBits;
    }
    static constexpr int32_t* allocate_ints_(const int32_t count)
    {
        int_allocator allocator{};
        return std::allocator_traits<int_allocator>::allocate(allocator, static_cast<size_t>(count));
    }
    static constexpr void deallocate_ints_(int32_t* values, const int32_t count) noexcept
    {
        if (values == nullptr)
            return;
        int_allocator allocator{};
        std::allocator_traits<int_allocator>::deallocate(allocator, values, static_cast<size_t>(count));
    }
    static constexpr std::uint8_t* allocate_terminals_(const int32_t count)
    {
        terminal_allocator allocator{};
        return std::allocator_traits<terminal_allocator>::allocate(allocator, static_cast<size_t>(count));
    }
    static constexpr void deallocate_terminals_(std::uint8_t* values, const int32_t count) noexcept
    {
        if (values == nullptr)
            return;
        terminal_allocator allocator{};
        std::allocator_traits<terminal_allocator>::deallocate(allocator, values, static_cast<size_t>(count));
    }
    static constexpr std::uint64_t* allocate_words_(const int32_t count)
    {
        word_allocator allocator{};
        return std::allocator_traits<word_allocator>::allocate(allocator, static_cast<size_t>(count));
    }
    static constexpr void deallocate_words_(std::uint64_t* values, const int32_t count) noexcept
    {
        if (values == nullptr)
            return;
        word_allocator allocator{};
        std::allocator_traits<word_allocator>::deallocate(allocator, values, static_cast<size_t>(count));
    }
    static constexpr void reset_storage_(
        int32_t* base, int32_t* check, std::uint8_t* terminal, std::uint64_t* freeBits, const int32_t capacity
    ) noexcept
    {
        for (int32_t i = 0; i < capacity; ++i)
        {
            base[i] = 0;
            check[i] = -1;
            terminal[i] = 0;
        }
        const int32_t words = words_for_(capacity);
        for (int32_t i = 0; i < words; ++i)
            freeBits[i] = s_allFreeBits;
        const int32_t tail = capacity % s_wordBits;
        if (tail != 0)
            freeBits[words - 1] = (s_oneBit << tail) - 1;
        freeBits[0] &= ~s_oneBit;
    }
    constexpr bool is_free_(const int32_t slot) const noexcept
    {
        return ((m_freeBits[slot / s_wordBits] >> (slot % s_wordBits)) & s_oneBit) != 0;
    }
    constexpr void set_free_(const int32_t slot) noexcept
    {
        m_freeBits[slot / s_wordBits] |= (s_oneBit << (slot % s_wordBits));
    }
    constexpr void clear_free_(const int32_t slot) noexcept
    {
        m_freeBits[slot / s_wordBits] &= ~(s_oneBit << (slot % s_wordBits));
    }
    constexpr int32_t next_free_from_(const int32_t start) const noexcept
    {
        if (start >= m_capacity)
            return s_noSlot;
        const int32_t begin = start < 0 ? 0 : start;
        int32_t word = begin / s_wordBits;
        std::uint64_t bits = m_freeBits[word] & (s_allFreeBits << (begin % s_wordBits));
        const int32_t words = words_for_(m_capacity);
        while (bits == 0)
        {
            ++word;
            if (word >= words)
                return s_noSlot;
            bits = m_freeBits[word];
        }
        const int32_t slot = word * s_wordBits + static_cast<int32_t>(std::countr_zero(bits));
        return slot < m_capacity ? slot : s_noSlot;
    }
    constexpr void occupy_slot_(const int32_t slot) noexcept
    {
        assert(slot > 0 && slot < m_capacity && "trie: slot out of range");
        assert(is_free_(slot) && "trie: slot already occupied");
        clear_free_(slot);
        if (slot == m_firstFree)
            m_firstFree = next_free_from_(slot + 1);
    }
    constexpr void release_slot_(const int32_t slot) noexcept
    {
        assert(slot > 0 && slot < m_capacity && "trie: slot out of range");
        assert(!is_free_(slot) && "trie: slot already free");
        set_free_(slot);
        if (m_firstFree < 0 || slot < m_firstFree)
            m_firstFree = slot;
    }
private:
    struct array_owner_T final
    {
    public:
        int32_t* base { nullptr };
        int32_t* check { nullptr };
        std::uint8_t* terminal { nullptr };
        std::uint64_t* freeBits { nullptr };
        int32_t capacity { 0 };
    public:
        constexpr ~array_owner_T() { reset(); }
    public:
        constexpr void reset() noexcept
        {
            deallocate_terminals_(terminal, capacity);
            deallocate_words_(freeBits, words_for_(capacity));
            deallocate_ints_(check, capacity);
            deallocate_ints_(base, capacity);
            base = nullptr;
            check = nullptr;
            terminal = nullptr;
            freeBits = nullptr;
            capacity = 0;
        }
    };
    struct int_array_owner_T final
    {
    public:
        int32_t* data { nullptr };
        int32_t count { 0 };
    public:
        constexpr ~int_array_owner_T() { deallocate_ints_(data, count); }
    };
protected:
    constexpr trie_base_T() = default;
    trie_base_T(const trie_base_T&) = delete;
    trie_base_T(trie_base_T&&) = delete;
    trie_base_T& operator=(const trie_base_T&) = delete;
    trie_base_T& operator=(trie_base_T&&) = delete;
    constexpr ~trie_base_T() { release_arrays_(); }
public:
    constexpr bool search(const std::string_view key) const noexcept
    {
        const int32_t node = find_node_(key);
        return node != s_noNode && m_terminal[node];
    }
    constexpr bool contains(const std::string_view key) const noexcept { return search(key); }
    constexpr bool with(const std::string_view prefix) const noexcept
    {
        const int32_t node = find_node_(prefix);
        return node != s_noNode && has_terminal_below_(node);
    }
    constexpr bool empty() const noexcept { return m_keyCount == 0; }
    constexpr size_t size() const noexcept { return static_cast<size_t>(m_keyCount); }
    constexpr size_t capacity() const noexcept { return static_cast<size_t>(m_capacity); }
    constexpr size_t used() const noexcept { return static_cast<size_t>(m_used); }
    constexpr void clear()
    {
        if (m_capacity == 0)
        {
            m_used = 0;
            m_keyCount = 0;
            m_firstFree = s_noSlot;
            return;
        }
        reset_storage_(m_base, m_check, m_terminal, m_freeBits, m_capacity);
        m_used = 1;
        m_firstFree = m_capacity > 1 ? 1 : s_noSlot;
        m_keyCount = 0;
    }
protected:
    constexpr int32_t find_node_(const std::string_view key) const noexcept
    {
        if (m_capacity == 0)
            return s_noNode;
        int32_t node = 0;
        for (const char raw : key)
        {
            const int32_t nodeBase = m_base[node];
            if (nodeBase == 0)
                return s_noNode;
            const int32_t next = nodeBase + static_cast<int32_t>(static_cast<unsigned char>(raw));
            if (next >= m_capacity || m_check[next] != node)
                return s_noNode;
            node = next;
        }
        return node;
    }
    constexpr bool has_terminal_below_(const int32_t node) const noexcept
    {
        if (m_capacity == 0)
            return false;
        if (m_terminal[node])
            return true;
        if (m_base[node] == 0)
            return false;
        for (int32_t c = 0; c < 256; ++c)
        {
            const int32_t child = m_base[node] + c;
            if (child < m_capacity && m_check[child] == node && has_terminal_below_(child))
                return true;
        }
        return false;
    }
    template <typename Fn>
    constexpr void for_each_terminal_below_(
        const int32_t node, std::string& buffer, Fn&& fn
    ) const
    {
        if (m_terminal[node])
        {
            const std::string_view key = buffer.empty()
                ? std::string_view{}
                : std::string_view{ buffer.data(), buffer.size() };
            fn(node, key);
        }
        if (m_capacity == 0 || m_base[node] == 0)
            return;
        for (int32_t c = 0; c < 256; ++c)
        {
            const int32_t child = m_base[node] + c;
            if (child < m_capacity && m_check[child] == node)
            {
                buffer.push_back(static_cast<char>(static_cast<unsigned char>(c)));
                for_each_terminal_below_(child, buffer, fn);
                buffer.pop_back();
            }
        }
    }
    constexpr void collect_terminals_below_(const int32_t node, std::vector<int32_t>& nodes) const
    {
        if (m_terminal[node])
            nodes.push_back(node);
        if (m_capacity == 0 || m_base[node] == 0)
            return;
        for (int32_t c = 0; c < 256; ++c)
        {
            const int32_t child = m_base[node] + c;
            if (child < m_capacity && m_check[child] == node)
                collect_terminals_below_(child, nodes);
        }
    }
    constexpr std::string_view longest_prefix_view_(const std::string_view text) const noexcept
    {
        if (m_capacity == 0)
            return {};
        int32_t node = 0;
        size_t best = std::string_view::npos;
        if (m_terminal[0])
            best = 0;
        for (size_t i = 0; i < text.size(); ++i)
        {
            if (m_base[node] == 0)
                break;
            const int32_t next = m_base[node] + static_cast<int32_t>(static_cast<unsigned char>(text[i]));
            if (next >= m_capacity || m_check[next] != node)
                break;
            node = next;
            if (m_terminal[node])
                best = i + 1;
        }
        return best == std::string_view::npos ? std::string_view{} : text.substr(0, best);
    }
    constexpr void swap_members_(trie_base_T& other) noexcept
    {
        int32_t* base = m_base;
        int32_t* check = m_check;
        std::uint8_t* terminal = m_terminal;
        std::uint64_t* freeBits = m_freeBits;
        int32_t firstFree = m_firstFree;
        int32_t capacity = m_capacity;
        int32_t used = m_used;
        int32_t keyCount = m_keyCount;
        m_base = other.m_base;
        m_check = other.m_check;
        m_terminal = other.m_terminal;
        m_freeBits = other.m_freeBits;
        m_firstFree = other.m_firstFree;
        m_capacity = other.m_capacity;
        m_used = other.m_used;
        m_keyCount = other.m_keyCount;
        other.m_base = base;
        other.m_check = check;
        other.m_terminal = terminal;
        other.m_freeBits = freeBits;
        other.m_firstFree = firstFree;
        other.m_capacity = capacity;
        other.m_used = used;
        other.m_keyCount = keyCount;
    }
    constexpr void steal_members_(trie_base_T& other) noexcept
    {
        m_base = other.m_base;
        m_check = other.m_check;
        m_terminal = other.m_terminal;
        m_freeBits = other.m_freeBits;
        m_firstFree = other.m_firstFree;
        m_capacity = other.m_capacity;
        m_used = other.m_used;
        m_keyCount = other.m_keyCount;
        other.m_base = nullptr;
        other.m_check = nullptr;
        other.m_terminal = nullptr;
        other.m_freeBits = nullptr;
        other.m_firstFree = s_noSlot;
        other.m_capacity = 0;
        other.m_used = 0;
        other.m_keyCount = 0;
    }
    constexpr void ensure_arrays_()
    {
        if (m_capacity == 0)
            acquire_arrays_(s_initialCapacity);
    }
    template <typename Policy>
    constexpr int32_t acquire_node_(const std::string_view key, Policy& policy)
    {
        ensure_arrays_();
        for (int32_t attempt = 0; attempt < s_maxAttempts; ++attempt)
        {
            const int32_t node = try_acquire_node_(key, policy);
            if (node != s_noNode)
                return node;
            policy.rebind();
            if (!rebuild_(policy, key))
                break;
        }
        assert(false && "trie: unable to place the key");
        return s_noNode;
    }
    static constexpr int32_t next_capacity_(
        const int32_t capacity, const int32_t used, const int32_t pending
    ) noexcept
    {
        const int32_t doubled = capacity > s_maxCapacity / 2 ? s_maxCapacity : capacity * 2;
        const int64_t needed = static_cast<int64_t>(used) + static_cast<int64_t>(pending) + 8;
        const int32_t wanted = needed >= static_cast<int64_t>(s_maxCapacity)
            ? s_maxCapacity
            : static_cast<int32_t>(needed);
        const int32_t grown = wanted > doubled ? wanted : doubled;
        return grown > s_maxCapacity ? s_maxCapacity : grown;
    }
    constexpr int32_t compress_target_() const noexcept
    {
        int64_t needed = static_cast<int64_t>(m_used) + 8;
        if (needed < static_cast<int64_t>(s_compressFloor))
            needed = s_compressFloor;
        int32_t target = s_compressFloor;
        while (static_cast<int64_t>(target) < needed)
        {
            if (target > s_maxCapacity / 2)
                return s_maxCapacity;
            target *= 2;
        }
        return target;
    }
    template <typename Policy>
    constexpr bool compress_with_(Policy& policy)
    {
        if (m_capacity == 0)
            return true;
        const int32_t target = compress_target_();
        if (target >= m_capacity)
            return true;
        return rebuild_(policy, std::string_view{}, target);
    }
    constexpr void set_terminal_(const int32_t node)
    {
        assert(!m_terminal[node] && "trie: terminal already set");
        m_terminal[node] = 1;
        ++m_keyCount;
    }
    constexpr void reset_terminal_(const int32_t node)
    {
        assert(m_terminal[node] && "trie: terminal not set");
        m_terminal[node] = 0;
        --m_keyCount;
    }
    constexpr void release_arrays_() noexcept
    {
        deallocate_terminals_(m_terminal, m_capacity);
        deallocate_words_(m_freeBits, words_for_(m_capacity));
        deallocate_ints_(m_check, m_capacity);
        deallocate_ints_(m_base, m_capacity);
        m_base = nullptr;
        m_check = nullptr;
        m_terminal = nullptr;
        m_freeBits = nullptr;
        m_firstFree = s_noSlot;
        m_capacity = 0;
        m_used = 0;
        m_keyCount = 0;
    }
    constexpr void copy_from_(const trie_base_T& other)
    {
        const int32_t sourceCapacity = other.m_capacity;
        const int32_t capacity = sourceCapacity == 0
            ? s_initialCapacity
            : (sourceCapacity <= std::numeric_limits<int32_t>::max() / 2 ? sourceCapacity * 2 : sourceCapacity);
        acquire_arrays_(capacity);
        if (sourceCapacity == 0)
            return;
        for (int32_t i = 0; i < sourceCapacity; ++i)
        {
            m_base[i] = other.m_base[i];
            m_check[i] = other.m_check[i];
            m_terminal[i] = other.m_terminal[i];
        }
        m_used = other.m_used;
        m_keyCount = other.m_keyCount;
        for (int32_t i = 1; i < sourceCapacity; ++i)
        {
            if (other.m_check[i] == -1)
                set_free_(i);
            else
                clear_free_(i);
        }
        m_firstFree = next_free_from_(1);
    }
private:
    constexpr void attach_child_(const int32_t parent, const int32_t child) noexcept
    {
        assert(parent >= 0 && parent < m_capacity && "trie: parent out of range");
        assert(child > 0 && child < m_capacity && "trie: child out of range");
        m_check[child] = parent;
        m_base[child] = 0;
        m_terminal[child] = 0;
        occupy_slot_(child);
        ++m_used;
    }
    template <typename Policy>
    constexpr int32_t try_acquire_node_(const std::string_view key, Policy& policy)
    {
        int32_t node = 0;
        for (const char raw : key)
        {
            const int32_t c = static_cast<int32_t>(static_cast<unsigned char>(raw));
            const int32_t nodeBase = m_base[node];
            if (nodeBase == 0)
            {
                const int32_t base = find_base_(&c, 1);
                if (base == s_noSlot)
                    return s_noNode;
                m_base[node] = base;
                const int32_t child = base + c;
                attach_child_(node, child);
                node = child;
                continue;
            }
            const int32_t next = nodeBase + c;
            if (next < m_capacity)
            {
                if (m_check[next] == node)
                {
                    node = next;
                    continue;
                }
                if (is_free_(next))
                {
                    attach_child_(node, next);
                    node = next;
                    continue;
                }
            }
            if (!relocate_node_(node, c, policy))
                return s_noNode;
            const int32_t relocated = m_base[node] + c;
            if (relocated >= m_capacity || !is_free_(relocated))
                return s_noNode;
            attach_child_(node, relocated);
            node = relocated;
        }
        return node;
    }
    template <typename Policy>
    constexpr bool relocate_node_(const int32_t node, const int32_t pendingChar, Policy& policy)
    {
        const int32_t oldBase = m_base[node];
        if (oldBase == 0)
            return false;
        int32_t chars[256]{};
        int32_t existing = 0;
        for (int32_t c = 0; c < 256; ++c)
        {
            const int32_t child = oldBase + c;
            if (child < m_capacity && m_check[child] == node)
                chars[existing++] = c;
        }
        int32_t search = existing;
        if (pendingChar >= 0)
        {
            bool present = false;
            for (int32_t i = 0; i < existing; ++i)
            {
                if (chars[i] == pendingChar)
                {
                    present = true;
                    break;
                }
            }
            if (!present)
                chars[search++] = pendingChar;
        }
        if (search == 0)
            return false;
        const int32_t newBase = find_base_(chars, search);
        if (newBase == s_noSlot || newBase == oldBase)
            return false;
        for (int32_t i = 0; i < existing; ++i)
        {
            const int32_t oldChild = oldBase + chars[i];
            const int32_t newChild = newBase + chars[i];
            move_child_(node, oldChild, newChild, policy);
        }
        m_base[node] = newBase;
        return true;
    }
    template <typename Policy>
    constexpr void move_child_(
        const int32_t parent, const int32_t oldChild, const int32_t newChild, Policy& policy
    )
    {
        assert(oldChild != newChild && "trie: relocation target must differ");
        assert(oldChild > 0 && oldChild < m_capacity && "trie: source slot out of range");
        assert(newChild > 0 && newChild < m_capacity && "trie: target slot out of range");
        assert(!is_free_(oldChild) && "trie: source slot must be occupied");
        assert(is_free_(newChild) && "trie: target slot must be free");
        const int32_t childBase = m_base[oldChild];
        const bool terminal = m_terminal[oldChild] != 0;
        m_check[newChild] = parent;
        m_base[newChild] = childBase;
        m_terminal[newChild] = terminal ? 1 : 0;
        m_check[oldChild] = -1;
        m_base[oldChild] = 0;
        m_terminal[oldChild] = 0;
        occupy_slot_(newChild);
        release_slot_(oldChild);
        if (terminal)
            policy.move_value(oldChild, newChild);
        if (childBase == 0)
            return;
        for (int32_t d = 0; d < 256; ++d)
        {
            const int32_t grandChild = childBase + d;
            if (grandChild < m_capacity && m_check[grandChild] == oldChild)
                m_check[grandChild] = newChild;
        }
    }
    constexpr int32_t find_base_(const int32_t* chars, const int32_t count) const noexcept
    {
        if (count <= 0 || m_firstFree < 0)
            return s_noSlot;
        int32_t anchor = chars[0];
        int32_t maxChar = chars[0];
        for (int32_t i = 1; i < count; ++i)
        {
            if (chars[i] < anchor)
                anchor = chars[i];
            if (chars[i] > maxChar)
                maxChar = chars[i];
        }
        if (maxChar >= m_capacity)
            return s_noSlot;
        const int32_t limit = m_capacity - 1 - maxChar;
        int32_t anchorSlot = anchor + 1;
        if (anchorSlot < m_firstFree)
            anchorSlot = m_firstFree;
        while (true)
        {
            const int32_t slot = next_free_from_(anchorSlot);
            if (slot == s_noSlot)
                return s_noSlot;
            const int32_t base = slot - anchor;
            if (base > limit)
                return s_noSlot;
            if (base < 1)
            {
                anchorSlot = slot + 1;
                continue;
            }
            bool fits = true;
            for (int32_t i = 0; i < count; ++i)
            {
                if (chars[i] == anchor)
                    continue;
                if (!is_free_(base + chars[i]))
                {
                    fits = false;
                    break;
                }
            }
            if (fits)
                return base;
            anchorSlot = slot + 1;
        }
    }
protected:
    constexpr void prune_from_(int32_t node)
    {
        while (node > 0)
        {
            if (m_terminal[node] != 0 || m_base[node] != 0)
                return;
            const int32_t parent = m_check[node];
            if (parent < 0)
                return;
            const int32_t parentBase = m_base[parent];
            if (parentBase == 0)
            {
                m_base[node] = 0;
                m_terminal[node] = 0;
                m_check[node] = -1;
                release_slot_(node);
                --m_used;
                return;
            }
            bool sibling = false;
            for (int32_t d = 0; d < 256; ++d)
            {
                const int32_t slot = parentBase + d;
                if (slot != node && slot < m_capacity && m_check[slot] == parent)
                {
                    sibling = true;
                    break;
                }
            }
            m_base[node] = 0;
            m_terminal[node] = 0;
            m_check[node] = -1;
            release_slot_(node);
            --m_used;
            if (sibling)
                return;
            m_base[parent] = 0;
            node = parent;
        }
    }
private:
    template <typename Policy>
    constexpr bool rebuild_(Policy& policy, const std::string_view pending, const int32_t requested = 0)
    {
        const int32_t oldCapacity = m_capacity;
        const int32_t oldUsed = m_used;
        const int32_t oldFirstFree = m_firstFree;
        int32_t* const oldBase = m_base;
        int32_t* const oldCheck = m_check;
        std::uint8_t* const oldTerminal = m_terminal;
        std::uint64_t* const oldFreeBits = m_freeBits;
        const int32_t pendingNodes = pending.size() > static_cast<size_t>(s_maxCapacity)
            ? s_maxCapacity
            : static_cast<int32_t>(pending.size());
        int_array_owner_T mapping{};
        mapping.data = allocate_ints_(oldCapacity);
        mapping.count = oldCapacity;
        array_owner_T owner{};
        int32_t target = requested > 0 ? requested : oldCapacity;
        if (target < 1)
            target = s_initialCapacity;
        for (int32_t attempt = 0; attempt < s_maxAttempts; ++attempt)
        {
            owner.capacity = target;
            owner.base = allocate_ints_(target);
            owner.check = allocate_ints_(target);
            owner.terminal = allocate_terminals_(target);
            owner.freeBits = allocate_words_(words_for_(target));
            reset_storage_(owner.base, owner.check, owner.terminal, owner.freeBits, target);
            policy.prepare(target);
            for (int32_t i = 0; i < oldCapacity; ++i)
                mapping.data[i] = -1;
            m_base = owner.base;
            m_check = owner.check;
            m_terminal = owner.terminal;
            m_freeBits = owner.freeBits;
            m_capacity = target;
            m_used = 1;
            m_firstFree = target > 1 ? 1 : s_noSlot;
            if (oldTerminal[0] != 0)
            {
                m_terminal[0] = 1;
                mapping.data[0] = 0;
            }
            const size_t pendingPos = pending.empty() ? s_noPending : 0;
            const bool ok = replant_node_(
                0, 0, oldBase, oldCheck, oldTerminal, oldCapacity, pending, pendingPos, mapping.data
            );
            if (ok)
            {
                for (int32_t i = 0; i < oldCapacity; ++i)
                {
                    if (mapping.data[i] != -1)
                        policy.relocate(i, mapping.data[i]);
                }
                policy.finish();
                deallocate_ints_(oldBase, oldCapacity);
                deallocate_ints_(oldCheck, oldCapacity);
                deallocate_terminals_(oldTerminal, oldCapacity);
                deallocate_words_(oldFreeBits, words_for_(oldCapacity));
                owner.base = nullptr;
                owner.check = nullptr;
                owner.terminal = nullptr;
                owner.freeBits = nullptr;
                return true;
            }
            m_base = oldBase;
            m_check = oldCheck;
            m_terminal = oldTerminal;
            m_freeBits = oldFreeBits;
            m_capacity = oldCapacity;
            m_used = oldUsed;
            m_firstFree = oldFirstFree;
            policy.cancel();
            owner.reset();
            if (requested > 0 || target >= s_maxCapacity)
                break;
            target = next_capacity_(target, oldUsed, pendingNodes);
        }
        return false;
    }
    constexpr bool replant_node_(
        const int32_t oldNode,
        const int32_t newNode,
        const int32_t* oldBase,
        const int32_t* oldCheck,
        const std::uint8_t* oldTerminal,
        const int32_t oldCapacity,
        const std::string_view pending,
        const size_t pendingPos,
        int32_t* mapping
    )
    {
        int32_t chars[256]{};
        int32_t count = 0;
        for (int32_t c = 0; c < 256; ++c)
        {
            const int32_t oldChild = oldBase[oldNode] + c;
            if (oldChild >= 0 && oldChild < oldCapacity && oldCheck[oldChild] == oldNode)
                chars[count++] = c;
        }
        const bool pendingHere = pendingPos != s_noPending && pendingPos < pending.size();
        const int32_t pendingChar = pendingHere
            ? static_cast<int32_t>(static_cast<unsigned char>(pending[pendingPos]))
            : -1;
        if (pendingHere)
        {
            bool found = false;
            for (int32_t i = 0; i < count; ++i)
            {
                if (chars[i] == pendingChar)
                {
                    found = true;
                    break;
                }
            }
            if (!found)
                chars[count++] = pendingChar;
        }
        if (count == 0)
            return true;
        const int32_t base = find_base_(chars, count);
        if (base == s_noSlot)
            return false;
        m_base[newNode] = base;
        for (int32_t i = 0; i < count; ++i)
        {
            const int32_t c = chars[i];
            const int32_t newChild = base + c;
            attach_child_(newNode, newChild);
            const int32_t candidate = oldBase[oldNode] + c;
            const int32_t oldChild = candidate >= 0 && candidate < oldCapacity && oldCheck[candidate] == oldNode
                ? candidate
                : s_noNode;
            if (oldChild != s_noNode && oldTerminal[oldChild] != 0)
            {
                m_terminal[newChild] = 1;
                mapping[oldChild] = newChild;
            }
        }
        for (int32_t i = 0; i < count; ++i)
        {
            const int32_t c = chars[i];
            const int32_t newChild = base + c;
            const int32_t candidate = oldBase[oldNode] + c;
            const int32_t oldChild = candidate >= 0 && candidate < oldCapacity && oldCheck[candidate] == oldNode
                ? candidate
                : s_noNode;
            if (oldChild != s_noNode)
            {
                const size_t nextPos = pendingHere && c == pendingChar
                    ? (pendingPos + 1 < pending.size() ? pendingPos + 1 : s_noPending)
                    : s_noPending;
                if (!replant_node_(
                        oldChild, newChild, oldBase, oldCheck, oldTerminal, oldCapacity, pending, nextPos, mapping
                    ))
                {
                    return false;
                }
            }
            else if (!create_pending_path_(newChild, pending, pendingHere ? pendingPos + 1 : s_noPending))
            {
                return false;
            }
        }
        return true;
    }
    constexpr bool create_pending_path_(int32_t node, const std::string_view pending, size_t pos)
    {
        while (pos < pending.size())
        {
            const int32_t c = static_cast<int32_t>(static_cast<unsigned char>(pending[pos]));
            const int32_t base = find_base_(&c, 1);
            if (base == s_noSlot)
                return false;
            const int32_t child = base + c;
            m_base[node] = base;
            attach_child_(node, child);
            node = child;
            ++pos;
        }
        return true;
    }
    constexpr void acquire_arrays_(const int32_t capacity)
    {
        assert(capacity > 0 && "trie: capacity must be positive");
        array_owner_T owner{};
        owner.capacity = capacity;
        owner.base = allocate_ints_(capacity);
        owner.check = allocate_ints_(capacity);
        owner.terminal = allocate_terminals_(capacity);
        owner.freeBits = allocate_words_(words_for_(capacity));
        reset_storage_(owner.base, owner.check, owner.terminal, owner.freeBits, capacity);
        m_base = owner.base;
        m_check = owner.check;
        m_terminal = owner.terminal;
        m_freeBits = owner.freeBits;
        m_capacity = capacity;
        m_used = 1;
        m_firstFree = capacity > 1 ? 1 : s_noSlot;
        m_keyCount = 0;
        owner.base = nullptr;
        owner.check = nullptr;
        owner.terminal = nullptr;
        owner.freeBits = nullptr;
    }
};
}

// MARK: trie_T<T>
template <typename T>
class trie_T final : public trie_detail::trie_base_T
{
    static_assert(std::destructible<T>, "trie requires a destructible element type");
    static_assert(!std::is_const_v<T>, "trie requires a non-const element type");
    static_assert(!std::is_reference_v<T>, "trie requires an object type");
private:
    static constexpr T* allocate_values_(const int32_t count)
    {
        std::allocator<T> allocator{};
        return std::allocator_traits<std::allocator<T>>::allocate(allocator, static_cast<size_t>(count));
    }
    static constexpr void deallocate_values_(T* values, const int32_t count) noexcept
    {
        if (values == nullptr)
            return;
        std::allocator<T> allocator{};
        std::allocator_traits<std::allocator<T>>::deallocate(allocator, values, static_cast<size_t>(count));
    }
private:
    struct value_policy
    {
        trie_T* self{ nullptr };
        T* oldValues{ nullptr };
        T* newValues{ nullptr };
        int32_t oldCapacity{ 0 };
        int32_t newCapacity{ 0 };
        constexpr void rebind() noexcept
        {
            oldValues = self->m_values;
            oldCapacity = self->m_capacity;
        }
        constexpr void prepare(const int32_t capacity)
        {
            newCapacity = capacity;
            newValues = self->allocate_values_(capacity);
        }
        constexpr void cancel() noexcept
        {
            if (newValues != nullptr)
                self->deallocate_values_(newValues, newCapacity);
            newValues = nullptr;
        }
        constexpr void relocate(const int32_t oldNode, const int32_t newNode)
        {
            std::construct_at(newValues + newNode, std::move_if_noexcept(oldValues[oldNode]));
            std::destroy_at(oldValues + oldNode);
        }
        constexpr void move_value(const int32_t oldNode, const int32_t newNode)
        {
            std::construct_at(self->m_values + newNode, std::move_if_noexcept(self->m_values[oldNode]));
            std::destroy_at(self->m_values + oldNode);
        }
        constexpr void finish()
        {
            if (oldValues != nullptr)
                self->deallocate_values_(oldValues, oldCapacity);
            self->m_values = newValues;
            newValues = nullptr;
            oldValues = nullptr;
        }
    };
    struct value_copy_guard
    {
        trie_T* self{ nullptr };
        int32_t constructed{ 0 };
        bool release{ true };
        constexpr ~value_copy_guard()
        {
            if (!release)
                return;
            int32_t remaining = constructed;
            for (int32_t i = 0; i < self->m_capacity && remaining > 0; ++i)
            {
                if (self->m_terminal[i])
                {
                    std::destroy_at(self->m_values + i);
                    --remaining;
                }
            }
            deallocate_values_(self->m_values, self->m_capacity);
            self->m_values = nullptr;
        }
    };
private:
    T* m_values{ nullptr };
public:
    constexpr trie_T() { ensure_storage_(); }
    constexpr trie_T(const trie_T& other)
    {
        this->copy_from_(other);
        copy_values_from_(other);
    }
    constexpr trie_T(trie_T&& other) noexcept
    {
        this->steal_members_(other);
        m_values = other.m_values;
        other.m_values = nullptr;
    }
    constexpr ~trie_T()
    {
        release_values_();
        this->release_arrays_();
    }
public:
    constexpr trie_T& operator=(const trie_T& other)
    {
        if (this != &other)
        {
            trie_T temp{ other };
            swap(temp);
        }
        return *this;
    }
    constexpr trie_T& operator=(trie_T&& other) noexcept
    {
        if (this != &other)
        {
            trie_T temp{ std::move(other) };
            swap(temp);
        }
        return *this;
    }
    constexpr void swap(trie_T& other) noexcept
    {
        this->swap_members_(other);
        T* values = m_values;
        m_values = other.m_values;
        other.m_values = values;
    }
public:
    constexpr bool compress()
    {
        value_policy policy{ make_value_policy_() };
        return this->compress_with_(policy);
    }
    constexpr bool shrink_to_fit() { return compress(); }
public:
    constexpr T& operator[](const std::string_view key)
    {
        ensure_storage_();
        value_policy policy{ make_value_policy_() };
        const int32_t node = this->acquire_node_(key, policy);
        if (!this->m_terminal[node])
        {
            std::construct_at(m_values + node);
            this->set_terminal_(node);
        }
        return m_values[node];
    }
    constexpr const T& operator[](const std::string_view key) const noexcept { return get(key); }
public:
    constexpr T& get(const std::string_view key) noexcept
    {
        const int32_t node = this->find_node_(key);
        assert(node != trie_detail::trie_base_T::s_noNode && "trie::get: key not found");
        assert(this->m_terminal[node] && "trie::get: key not found");
        return m_values[node];
    }
    constexpr const T& get(const std::string_view key) const noexcept
    {
        const int32_t node = this->find_node_(key);
        assert(node != trie_detail::trie_base_T::s_noNode && "trie::get: key not found");
        assert(this->m_terminal[node] && "trie::get: key not found");
        return m_values[node];
    }
    constexpr void set(const std::string_view key, const T& value)
    {
        ensure_storage_();
        const T copy{ value };
        value_policy policy{ make_value_policy_() };
        const int32_t node = this->acquire_node_(key, policy);
        if (this->m_terminal[node])
        {
            m_values[node] = copy;
            return;
        }
        std::construct_at(m_values + node, copy);
        this->set_terminal_(node);
    }
public:
    template <typename... Args>
    constexpr void emplace(const std::string_view key, Args&&... args)
    {
        ensure_storage_();
        value_policy policy{ make_value_policy_() };
        const int32_t node = this->acquire_node_(key, policy);
        if (this->m_terminal[node])
        {
            std::destroy_at(m_values + node);
            this->reset_terminal_(node);
        }
        std::construct_at(m_values + node, std::forward<Args>(args)...);
        this->set_terminal_(node);
    }
    constexpr void insert(const std::string_view key, const T& value) { set(key, value); }
    constexpr void erase(const std::string_view key)
    {
        const int32_t node = this->find_node_(key);
        if (node == trie_detail::trie_base_T::s_noNode || !this->m_terminal[node])
            return;
        std::destroy_at(m_values + node);
        this->reset_terminal_(node);
        this->prune_from_(node);
    }
    constexpr void clear()
    {
        destroy_values_();
        trie_detail::trie_base_T::clear();
    }
public:
    template <typename Fn>
    constexpr void for_each_with_prefix(const std::string_view prefix, Fn&& fn)
    {
        const int32_t node = this->find_node_(prefix);
        if (node == trie_detail::trie_base_T::s_noNode)
            return;
        std::string buffer{ prefix };
        this->for_each_terminal_below_(node, buffer, [&](const int32_t current, const std::string_view key) {
            fn(key, m_values[current]);
        });
    }
    template <typename Fn>
    constexpr void for_each_with_prefix(const std::string_view prefix, Fn&& fn) const
    {
        const int32_t node = this->find_node_(prefix);
        if (node == trie_detail::trie_base_T::s_noNode)
            return;
        std::string buffer{ prefix };
        this->for_each_terminal_below_(node, buffer, [&](const int32_t current, const std::string_view key) {
            fn(key, static_cast<const T&>(m_values[current]));
        });
    }
    constexpr std::string_view longest_prefix_of(const std::string_view text) const noexcept
    {
        return this->longest_prefix_view_(text);
    }
    constexpr size_t erase_with_prefix(const std::string_view prefix)
    {
        const int32_t node = this->find_node_(prefix);
        if (node == trie_detail::trie_base_T::s_noNode)
            return 0;
        std::vector<int32_t> nodes;
        this->collect_terminals_below_(node, nodes);
        for (const int32_t current : nodes)
            std::destroy_at(m_values + current);
        for (const int32_t current : nodes)
            this->reset_terminal_(current);
        for (size_t i = nodes.size(); i > 0; --i)
            this->prune_from_(nodes[i - 1]);
        return nodes.size();
    }
    constexpr std::vector<std::string> keys() const
    {
        std::vector<std::string> result;
        for_each_with_prefix("", [&](const std::string_view key, const T&) {
            result.emplace_back(key);
        });
        return result;
    }
    constexpr std::vector<std::string> keys_with_prefix(const std::string_view prefix) const
    {
        std::vector<std::string> result;
        for_each_with_prefix(prefix, [&](const std::string_view key, const T&) {
            result.emplace_back(key);
        });
        return result;
    }
public:
    friend constexpr bool operator==(const trie_T& lhs, const trie_T& rhs) { return lhs.equals_(rhs); }
    friend constexpr bool operator!=(const trie_T& lhs, const trie_T& rhs) { return !lhs.equals_(rhs); }
    friend constexpr std::strong_ordering operator<=>(const trie_T& lhs, const trie_T& rhs)
    {
        return lhs.keys() <=> rhs.keys();
    }
private:
    constexpr void ensure_storage_()
    {
        this->ensure_arrays_();
        if (m_values == nullptr)
            m_values = allocate_values_(this->m_capacity);
    }
    constexpr value_policy make_value_policy_() noexcept
    {
        value_policy policy{};
        policy.self = this;
        policy.oldValues = m_values;
        policy.newValues = nullptr;
        policy.oldCapacity = this->m_capacity;
        policy.newCapacity = 0;
        return policy;
    }
    constexpr bool equals_(const trie_T& other) const
    {
        if (this->m_keyCount != other.m_keyCount)
            return false;
        bool same = true;
        for_each_with_prefix("", [&](const std::string_view key, const T& value) {
            if (!same)
                return;
            const int32_t node = other.find_node_(key);
            if (node == trie_detail::trie_base_T::s_noNode || !other.m_terminal[node] ||
                !(value == other.m_values[node]))
            {
                same = false;
            }
        });
        return same;
    }
    constexpr void copy_values_from_(const trie_T& other)
    {
        m_values = allocate_values_(this->m_capacity);
        value_copy_guard guard{ this, 0, true };
        for (int32_t i = 0; i < this->m_capacity; ++i)
        {
            if (this->m_terminal[i])
            {
                std::construct_at(m_values + i, other.m_values[i]);
                ++guard.constructed;
            }
        }
        guard.release = false;
    }
    constexpr void destroy_values_() noexcept
    {
        if (m_values == nullptr)
            return;
        if constexpr (!std::is_trivially_destructible_v<T>)
        {
            for (int32_t i = 0; i < this->m_capacity; ++i)
            {
                if (this->m_terminal[i])
                    std::destroy_at(m_values + i);
            }
        }
    }
    constexpr void release_values_() noexcept
    {
        destroy_values_();
        deallocate_values_(m_values, this->m_capacity);
        m_values = nullptr;
    }
};

// MARK: trie_T<void>
template <>
class trie_T<void> final : public trie_detail::trie_base_T
{
private:
    struct empty_policy
    {
        constexpr void rebind() noexcept {}
        constexpr void prepare(const int32_t) noexcept {}
        constexpr void cancel() noexcept {}
        constexpr void relocate(const int32_t, const int32_t) noexcept {}
        constexpr void move_value(const int32_t, const int32_t) noexcept {}
        constexpr void finish() noexcept {}
    };
public:
    constexpr trie_T() { ensure_arrays_(); }
    constexpr trie_T(const trie_T& other) { this->copy_from_(other); }
    constexpr trie_T(trie_T&& other) noexcept { this->steal_members_(other); }
    constexpr ~trie_T() { this->release_arrays_(); }
public:
    constexpr trie_T& operator=(const trie_T& other)
    {
        if (this != &other)
        {
            trie_T temp{ other };
            swap(temp);
        }
        return *this;
    }
    constexpr trie_T& operator=(trie_T&& other) noexcept
    {
        if (this != &other)
        {
            trie_T temp{ std::move(other) };
            swap(temp);
        }
        return *this;
    }
    constexpr void swap(trie_T& other) noexcept { this->swap_members_(other); }
public:
    constexpr bool compress()
    {
        empty_policy policy{};
        return this->compress_with_(policy);
    }
    constexpr bool shrink_to_fit() { return compress(); }
public:
    constexpr bool operator[](const std::string_view key) const noexcept { return this->search(key); }
public:
    constexpr void insert(const std::string_view key)
    {
        empty_policy policy{};
        const int32_t node = this->acquire_node_(key, policy);
        if (!this->m_terminal[node])
            this->set_terminal_(node);
    }
    constexpr void erase(const std::string_view key)
    {
        const int32_t node = this->find_node_(key);
        if (node == trie_detail::trie_base_T::s_noNode || !this->m_terminal[node])
            return;
        this->reset_terminal_(node);
        this->prune_from_(node);
    }
    constexpr void clear() { trie_detail::trie_base_T::clear(); }
public:
    template <typename Fn>
    constexpr void for_each_with_prefix(const std::string_view prefix, Fn&& fn) const
    {
        const int32_t node = this->find_node_(prefix);
        if (node == trie_detail::trie_base_T::s_noNode)
            return;
        std::string buffer{ prefix };
        this->for_each_terminal_below_(node, buffer, [&](const int32_t, const std::string_view key) {
            fn(key);
        });
    }
    constexpr std::string_view longest_prefix_of(const std::string_view text) const noexcept
    {
        return this->longest_prefix_view_(text);
    }
    constexpr size_t erase_with_prefix(const std::string_view prefix)
    {
        const int32_t node = this->find_node_(prefix);
        if (node == trie_detail::trie_base_T::s_noNode)
            return 0;
        std::vector<int32_t> nodes;
        this->collect_terminals_below_(node, nodes);
        for (const int32_t current : nodes)
            this->reset_terminal_(current);
        for (size_t i = nodes.size(); i > 0; --i)
            this->prune_from_(nodes[i - 1]);
        return nodes.size();
    }
    constexpr std::vector<std::string> keys() const
    {
        std::vector<std::string> result;
        for_each_with_prefix("", [&](const std::string_view key) {
            result.emplace_back(key);
        });
        return result;
    }
    constexpr std::vector<std::string> keys_with_prefix(const std::string_view prefix) const
    {
        std::vector<std::string> result;
        for_each_with_prefix(prefix, [&](const std::string_view key) {
            result.emplace_back(key);
        });
        return result;
    }
public:
    friend constexpr bool operator==(const trie_T& lhs, const trie_T& rhs) { return lhs.equals_(rhs); }
    friend constexpr bool operator!=(const trie_T& lhs, const trie_T& rhs) { return !lhs.equals_(rhs); }
    friend constexpr std::strong_ordering operator<=>(const trie_T& lhs, const trie_T& rhs)
    {
        return lhs.keys() <=> rhs.keys();
    }
private:
    constexpr bool equals_(const trie_T& other) const
    {
        if (this->m_keyCount != other.m_keyCount)
            return false;
        bool same = true;
        for_each_with_prefix("", [&](const std::string_view key) {
            if (!same)
                return;
            if (!other.search(key))
                same = false;
        });
        return same;
    }
};

// MARK: swap
template <typename T>
constexpr void swap(trie_T<T>& lhs, trie_T<T>& rhs) noexcept
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
template <typename T> using trie = ::kawaii_internal::utl::trie_T<T>;
using ::kawaii_internal::utl::swap;
}

#endif
