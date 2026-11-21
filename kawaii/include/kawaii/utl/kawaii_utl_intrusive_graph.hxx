// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_UTL_KAWAII_UTL_INTRUSIVE_GRAPH_HXX
#define KAWAII_UTL_KAWAII_UTL_INTRUSIVE_GRAPH_HXX
#include <cassert>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>

namespace kawaii_internal::utl
{
class intrusive_graph_vertex_node_T;

class intrusive_graph_edge_node_T;

template <
    typename Vertex,
    typename Edge,
    typename VertexNode = intrusive_graph_vertex_node_T,
    typename EdgeNode = intrusive_graph_edge_node_T
>
class intrusive_graph_T;

// MARK: detail
namespace intrusive_graph_detail
{
// MARK: vertex_iterator_T
template <typename Vertex, typename Node, bool Const>
class vertex_iterator_T final
{
public:
    using iterator_concept = std::bidirectional_iterator_tag;
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = Vertex;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<Const, const Vertex*, Vertex*>;
    using reference = std::conditional_t<Const, const Vertex&, Vertex&>;
private:
    using node_type = Node;
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
private:
    node_pointer m_node { nullptr };
public:
    constexpr vertex_iterator_T() noexcept = default;
    explicit constexpr vertex_iterator_T(node_pointer node) noexcept : m_node{ node } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr vertex_iterator_T(const vertex_iterator_T<Vertex, Node, OtherConst>& other) noexcept :
        m_node{ other.node() } {}
public:
    constexpr reference operator*() const noexcept { return static_cast<reference>(*m_node); }
    constexpr pointer operator->() const noexcept { return static_cast<pointer>(m_node); }
    constexpr vertex_iterator_T& operator++() noexcept
    {
        m_node = static_cast<node_pointer>(m_node->m_intrusiveGraphNext);
        return *this;
    }
    constexpr vertex_iterator_T operator++(int) noexcept
    {
        vertex_iterator_T temp = *this;
        ++(*this);
        return temp;
    }
    constexpr vertex_iterator_T& operator--() noexcept
    {
        m_node = static_cast<node_pointer>(m_node->m_intrusiveGraphPrev);
        return *this;
    }
    constexpr vertex_iterator_T operator--(int) noexcept
    {
        vertex_iterator_T temp = *this;
        --(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
};

template <typename Vertex, typename Node, bool LhsConst, bool RhsConst>
constexpr bool operator==(
    const vertex_iterator_T<Vertex, Node, LhsConst>& lhs,
    const vertex_iterator_T<Vertex, Node, RhsConst>& rhs
) noexcept
{
    return lhs.node() == rhs.node();
}

// MARK: out_edge_iterator_T
template <typename Edge, typename Node, bool Const>
class out_edge_iterator_T final
{
public:
    using iterator_concept = std::forward_iterator_tag;
    using iterator_category = std::forward_iterator_tag;
    using value_type = Edge;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<Const, const Edge*, Edge*>;
    using reference = std::conditional_t<Const, const Edge&, Edge&>;
private:
    using node_type = Node;
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
private:
    node_pointer m_node { nullptr };
public:
    constexpr out_edge_iterator_T() noexcept = default;
    explicit constexpr out_edge_iterator_T(node_pointer node) noexcept : m_node{ node } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr out_edge_iterator_T(const out_edge_iterator_T<Edge, Node, OtherConst>& other) noexcept :
        m_node{ other.node() } {}
public:
    constexpr reference operator*() const noexcept { return static_cast<reference>(*m_node); }
    constexpr pointer operator->() const noexcept { return static_cast<pointer>(m_node); }
    constexpr out_edge_iterator_T& operator++() noexcept
    {
        m_node = static_cast<node_pointer>(m_node->m_intrusiveGraphOutNext);
        return *this;
    }
    constexpr out_edge_iterator_T operator++(int) noexcept
    {
        out_edge_iterator_T temp = *this;
        ++(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
};

template <typename Edge, typename Node, bool LhsConst, bool RhsConst>
constexpr bool operator==(
    const out_edge_iterator_T<Edge, Node, LhsConst>& lhs,
    const out_edge_iterator_T<Edge, Node, RhsConst>& rhs
) noexcept
{
    return lhs.node() == rhs.node();
}

// MARK: in_edge_iterator_T
template <typename Edge, typename Node, bool Const>
class in_edge_iterator_T final
{
public:
    using iterator_concept = std::forward_iterator_tag;
    using iterator_category = std::forward_iterator_tag;
    using value_type = Edge;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<Const, const Edge*, Edge*>;
    using reference = std::conditional_t<Const, const Edge&, Edge&>;
private:
    using node_type = Node;
    using node_pointer = std::conditional_t<Const, const node_type*, node_type*>;
private:
    node_pointer m_node { nullptr };
public:
    constexpr in_edge_iterator_T() noexcept = default;
    explicit constexpr in_edge_iterator_T(node_pointer node) noexcept : m_node{ node } {}
    template <bool OtherConst>
    requires (Const && !OtherConst)
    constexpr in_edge_iterator_T(const in_edge_iterator_T<Edge, Node, OtherConst>& other) noexcept :
        m_node{ other.node() } {}
public:
    constexpr reference operator*() const noexcept { return static_cast<reference>(*m_node); }
    constexpr pointer operator->() const noexcept { return static_cast<pointer>(m_node); }
    constexpr in_edge_iterator_T& operator++() noexcept
    {
        m_node = static_cast<node_pointer>(m_node->m_intrusiveGraphInNext);
        return *this;
    }
    constexpr in_edge_iterator_T operator++(int) noexcept
    {
        in_edge_iterator_T temp = *this;
        ++(*this);
        return temp;
    }
    constexpr node_pointer node() const noexcept { return m_node; }
};

template <typename Edge, typename Node, bool LhsConst, bool RhsConst>
constexpr bool operator==(
    const in_edge_iterator_T<Edge, Node, LhsConst>& lhs,
    const in_edge_iterator_T<Edge, Node, RhsConst>& rhs
) noexcept
{
    return lhs.node() == rhs.node();
}

// MARK: range_T
template <typename Iterator>
class range_T final
{
public:
    using iterator = Iterator;
    using const_iterator = Iterator;
    using value_type = typename Iterator::value_type;
    using difference_type = std::ptrdiff_t;
private:
    iterator m_begin {};
    iterator m_end {};
public:
    constexpr range_T() noexcept = default;
    constexpr range_T(iterator first, iterator last) noexcept :
        m_begin{ first },
        m_end{ last } {}
public:
    constexpr iterator begin() const noexcept { return m_begin; }
    constexpr iterator end() const noexcept { return m_end; }
    constexpr bool empty() const noexcept { return m_begin == m_end; }
};
}

// MARK: intrusive_graph_vertex_node_T
class intrusive_graph_vertex_node_T
{
    template <typename, typename, bool> friend class intrusive_graph_detail::vertex_iterator_T;
    template <typename, typename, typename, typename> friend class intrusive_graph_T;
private:
    intrusive_graph_vertex_node_T* m_intrusiveGraphPrev { nullptr };
    intrusive_graph_vertex_node_T* m_intrusiveGraphNext { nullptr };
    intrusive_graph_edge_node_T* m_intrusiveGraphOutFirst { nullptr };
    intrusive_graph_edge_node_T* m_intrusiveGraphOutLast { nullptr };
    intrusive_graph_edge_node_T* m_intrusiveGraphInFirst { nullptr };
    intrusive_graph_edge_node_T* m_intrusiveGraphInLast { nullptr };
public:
    constexpr intrusive_graph_vertex_node_T() noexcept = default;
};

// MARK: intrusive_graph_edge_node_T
class intrusive_graph_edge_node_T
{
    template <typename, typename, bool> friend class intrusive_graph_detail::out_edge_iterator_T;
    template <typename, typename, bool> friend class intrusive_graph_detail::in_edge_iterator_T;
    template <typename, typename, typename, typename> friend class intrusive_graph_T;
private:
    intrusive_graph_vertex_node_T* m_intrusiveGraphFrom { nullptr };
    intrusive_graph_vertex_node_T* m_intrusiveGraphTo { nullptr };
    intrusive_graph_edge_node_T* m_intrusiveGraphOutPrev { nullptr };
    intrusive_graph_edge_node_T* m_intrusiveGraphOutNext { nullptr };
    intrusive_graph_edge_node_T* m_intrusiveGraphInPrev { nullptr };
    intrusive_graph_edge_node_T* m_intrusiveGraphInNext { nullptr };
public:
    constexpr intrusive_graph_edge_node_T() noexcept = default;
};

// MARK: intrusive_graph_T
template <typename Vertex, typename Edge, typename VertexNode, typename EdgeNode>
class intrusive_graph_T final
{
    static_assert(
        std::derived_from<Vertex, VertexNode>,
        "intrusive_graph: Vertex must publicly derive from VertexNode"
    );
    static_assert(
        std::derived_from<Edge, EdgeNode>,
        "intrusive_graph: Edge must publicly derive from EdgeNode"
    );
    static_assert(
        std::derived_from<VertexNode, intrusive_graph_vertex_node_T>,
        "intrusive_graph: VertexNode must derive from intrusive_graph_vertex_node_T"
    );
    static_assert(
        std::derived_from<EdgeNode, intrusive_graph_edge_node_T>,
        "intrusive_graph: EdgeNode must derive from intrusive_graph_edge_node_T"
    );
    static_assert(
        !std::is_const_v<Vertex> && !std::is_const_v<Edge>,
        "intrusive_graph requires non-const element types"
    );
    static_assert(
        !std::is_reference_v<Vertex> && !std::is_reference_v<Edge>,
        "intrusive_graph requires object types"
    );
public:
    using vertex_type = Vertex;
    using edge_type = Edge;
    using vertex_node_type = VertexNode;
    using edge_node_type = EdgeNode;
    using value_type = vertex_type;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using edge_reference = edge_type&;
    using const_edge_reference = const edge_type&;
    using edge_pointer = edge_type*;
    using const_edge_pointer = const edge_type*;
    using vertex_iterator = intrusive_graph_detail::vertex_iterator_T<vertex_type, vertex_node_type, false>;
    using const_vertex_iterator = intrusive_graph_detail::vertex_iterator_T<vertex_type, vertex_node_type, true>;
    using out_edge_iterator = intrusive_graph_detail::out_edge_iterator_T<edge_type, edge_node_type, false>;
    using const_out_edge_iterator = intrusive_graph_detail::out_edge_iterator_T<edge_type, edge_node_type, true>;
    using in_edge_iterator = intrusive_graph_detail::in_edge_iterator_T<edge_type, edge_node_type, false>;
    using const_in_edge_iterator = intrusive_graph_detail::in_edge_iterator_T<edge_type, edge_node_type, true>;
    using vertex_range = intrusive_graph_detail::range_T<vertex_iterator>;
    using const_vertex_range = intrusive_graph_detail::range_T<const_vertex_iterator>;
    using out_edge_range = intrusive_graph_detail::range_T<out_edge_iterator>;
    using const_out_edge_range = intrusive_graph_detail::range_T<const_out_edge_iterator>;
    using in_edge_range = intrusive_graph_detail::range_T<in_edge_iterator>;
    using const_in_edge_range = intrusive_graph_detail::range_T<const_in_edge_iterator>;
private:
    vertex_node_type m_head {};
    size_type m_vertexCount { 0 };
    size_type m_edgeCount { 0 };
public:
    constexpr intrusive_graph_T() noexcept { init_(); }
    intrusive_graph_T(const intrusive_graph_T&) = delete;
    intrusive_graph_T& operator=(const intrusive_graph_T&) = delete;
    intrusive_graph_T(intrusive_graph_T&&) = delete;
    intrusive_graph_T& operator=(intrusive_graph_T&&) = delete;
    constexpr ~intrusive_graph_T() = default;
public:
    constexpr vertex_iterator begin() noexcept { return vertex_iterator{ next_of_(&m_head) }; }
    constexpr const_vertex_iterator begin() const noexcept { return const_vertex_iterator{ next_of_(&m_head) }; }
    constexpr const_vertex_iterator cbegin() const noexcept { return begin(); }
    constexpr vertex_iterator end() noexcept { return vertex_iterator{ &m_head }; }
    constexpr const_vertex_iterator end() const noexcept { return const_vertex_iterator{ &m_head }; }
    constexpr const_vertex_iterator cend() const noexcept { return end(); }
    constexpr vertex_range vertices() noexcept { return vertex_range{ begin(), end() }; }
    constexpr const_vertex_range vertices() const noexcept { return const_vertex_range{ begin(), end() }; }
public:
    constexpr bool empty() const noexcept { return m_vertexCount == 0; }
    constexpr size_type vertex_count() const noexcept { return m_vertexCount; }
    constexpr size_type edge_count() const noexcept { return m_edgeCount; }
public:
    constexpr vertex_iterator insert_vertex(reference value) noexcept
    {
        vertex_node_type* vertex_node = node_of_(value);
        assert(is_vertex_free_(vertex_node) && "intrusive_graph::insert_vertex: vertex is already linked");
        link_vertex_(vertex_node);
        ++m_vertexCount;
        return vertex_iterator{ vertex_node };
    }
    constexpr vertex_iterator erase_vertex(reference value) noexcept
    {
        vertex_node_type* vertex_node = node_of_(value);
        assert(!is_vertex_free_(vertex_node) && "intrusive_graph::erase_vertex: vertex is not linked");
        while (vertex_node->m_intrusiveGraphOutFirst != nullptr)
            unlink_edge_(out_first_of_(vertex_node));
        while (vertex_node->m_intrusiveGraphInFirst != nullptr)
            unlink_edge_(in_first_of_(vertex_node));
        vertex_node_type* next = next_of_(vertex_node);
        unlink_vertex_(vertex_node);
        --m_vertexCount;
        return vertex_iterator{ next };
    }
public:
    constexpr out_edge_iterator insert_edge(
        edge_reference edge,
        reference from,
        reference to
    ) noexcept
    {
        edge_node_type* edge_node = edge_node_of_(edge);
        vertex_node_type* from_node = node_of_(from);
        vertex_node_type* to_node = node_of_(to);
        assert(is_edge_free_(edge_node) && "intrusive_graph::insert_edge: edge is already linked");
        assert(!is_vertex_free_(from_node) && "intrusive_graph::insert_edge: source vertex is not linked");
        assert(!is_vertex_free_(to_node) && "intrusive_graph::insert_edge: target vertex is not linked");
        edge_node->m_intrusiveGraphFrom = from_node;
        edge_node->m_intrusiveGraphTo = to_node;
        append_out_(edge_node);
        append_in_(edge_node);
        ++m_edgeCount;
        return out_edge_iterator{ edge_node };
    }
    constexpr out_edge_iterator erase_edge(edge_reference edge) noexcept
    {
        edge_node_type* edge_node = edge_node_of_(edge);
        assert(!is_edge_free_(edge_node) && "intrusive_graph::erase_edge: edge is not linked");
        edge_node_type* next = next_out_of_(edge_node);
        unlink_edge_(edge_node);
        return out_edge_iterator{ next };
    }
    constexpr size_type erase_out_edges(reference vertex) noexcept
    {
        vertex_node_type* vertex_node = node_of_(vertex);
        assert(!is_vertex_free_(vertex_node) && "intrusive_graph::erase_out_edges: vertex is not linked");
        size_type count = 0;
        while (vertex_node->m_intrusiveGraphOutFirst != nullptr)
        {
            unlink_edge_(out_first_of_(vertex_node));
            ++count;
        }
        return count;
    }
    constexpr size_type erase_in_edges(reference vertex) noexcept
    {
        vertex_node_type* vertex_node = node_of_(vertex);
        assert(!is_vertex_free_(vertex_node) && "intrusive_graph::erase_in_edges: vertex is not linked");
        size_type count = 0;
        while (vertex_node->m_intrusiveGraphInFirst != nullptr)
        {
            unlink_edge_(in_first_of_(vertex_node));
            ++count;
        }
        return count;
    }
public:
    constexpr out_edge_range out_edges(reference vertex) noexcept
    {
        return out_edge_range{
            out_edge_iterator{ out_first_of_(node_of_(vertex)) },
            out_edge_iterator{}
        };
    }
    constexpr const_out_edge_range out_edges(const_reference vertex) const noexcept
    {
        return const_out_edge_range{
            const_out_edge_iterator{ out_first_of_(node_of_(vertex)) },
            const_out_edge_iterator{}
        };
    }
    constexpr in_edge_range in_edges(reference vertex) noexcept
    {
        return in_edge_range{
            in_edge_iterator{ in_first_of_(node_of_(vertex)) },
            in_edge_iterator{}
        };
    }
    constexpr const_in_edge_range in_edges(const_reference vertex) const noexcept
    {
        return const_in_edge_range{
            const_in_edge_iterator{ in_first_of_(node_of_(vertex)) },
            const_in_edge_iterator{}
        };
    }
    constexpr size_type out_degree(const_reference vertex) const noexcept
    {
        size_type count = 0;
        for (const edge_node_type* edge = out_first_of_(node_of_(vertex)); edge != nullptr; edge = next_out_of_(edge))
            ++count;
        return count;
    }
    constexpr size_type in_degree(const_reference vertex) const noexcept
    {
        size_type count = 0;
        for (const edge_node_type* edge = in_first_of_(node_of_(vertex)); edge != nullptr; edge = next_in_of_(edge))
            ++count;
        return count;
    }
    constexpr size_type degree(const_reference vertex) const noexcept
    {
        return out_degree(vertex) + in_degree(vertex);
    }
    constexpr bool has_edge(const_reference from, const_reference to) const noexcept
    {
        for (const edge_node_type* edge = out_first_of_(node_of_(from)); edge != nullptr; edge = next_out_of_(edge))
        {
            if (to_of_(edge) == node_of_(to))
                return true;
        }
        return false;
    }
public:
    constexpr reference source(edge_reference edge) noexcept
    {
        return static_cast<reference>(*from_of_(edge_node_of_(edge)));
    }
    constexpr const_reference source(const_edge_reference edge) const noexcept
    {
        return static_cast<const_reference>(*from_of_(edge_node_of_(edge)));
    }
    constexpr reference target(edge_reference edge) noexcept
    {
        return static_cast<reference>(*to_of_(edge_node_of_(edge)));
    }
    constexpr const_reference target(const_edge_reference edge) const noexcept
    {
        return static_cast<const_reference>(*to_of_(edge_node_of_(edge)));
    }
    constexpr reference opposite(edge_reference edge, reference vertex) noexcept
    {
        return opposite_of_(edge_node_of_(edge), node_of_(vertex));
    }
    constexpr const_reference opposite(const_edge_reference edge, const_reference vertex) const noexcept
    {
        return opposite_of_(edge_node_of_(edge), node_of_(vertex));
    }
public:
    constexpr void clear() noexcept
    {
        vertex_node_type* vertex_node = next_of_(&m_head);
        while (vertex_node != &m_head)
        {
            vertex_node_type* next = next_of_(vertex_node);
            while (vertex_node->m_intrusiveGraphOutFirst != nullptr)
                unlink_edge_(out_first_of_(vertex_node));
            while (vertex_node->m_intrusiveGraphInFirst != nullptr)
                unlink_edge_(in_first_of_(vertex_node));
            unlink_vertex_(vertex_node);
            vertex_node = next;
        }
        m_vertexCount = 0;
        m_edgeCount = 0;
    }
    constexpr void swap(intrusive_graph_T& other) noexcept
    {
        if (this == &other)
            return;
        const size_type vertex_count = m_vertexCount;
        m_vertexCount = other.m_vertexCount;
        other.m_vertexCount = vertex_count;
        const size_type edge_count = m_edgeCount;
        m_edgeCount = other.m_edgeCount;
        other.m_edgeCount = edge_count;
        swap_vertex_lists_(m_head, other.m_head);
    }
private:
    constexpr void init_() noexcept
    {
        m_head.m_intrusiveGraphPrev = &m_head;
        m_head.m_intrusiveGraphNext = &m_head;
        m_vertexCount = 0;
        m_edgeCount = 0;
    }
    static constexpr vertex_node_type* next_of_(vertex_node_type* node) noexcept
    {
        return static_cast<vertex_node_type*>(node->m_intrusiveGraphNext);
    }
    static constexpr const vertex_node_type* next_of_(const vertex_node_type* node) noexcept
    {
        return static_cast<const vertex_node_type*>(node->m_intrusiveGraphNext);
    }
    static constexpr vertex_node_type* prev_of_(vertex_node_type* node) noexcept
    {
        return static_cast<vertex_node_type*>(node->m_intrusiveGraphPrev);
    }
    static constexpr vertex_node_type* node_of_(reference value) noexcept
    {
        return static_cast<vertex_node_type*>(std::addressof(value));
    }
    static constexpr const vertex_node_type* node_of_(const_reference value) noexcept
    {
        return static_cast<const vertex_node_type*>(std::addressof(value));
    }
    static constexpr edge_node_type* edge_node_of_(edge_reference value) noexcept
    {
        return static_cast<edge_node_type*>(std::addressof(value));
    }
    static constexpr const edge_node_type* edge_node_of_(const_edge_reference value) noexcept
    {
        return static_cast<const edge_node_type*>(std::addressof(value));
    }
    static constexpr bool is_vertex_free_(const vertex_node_type* node) noexcept
    {
        return node->m_intrusiveGraphPrev == nullptr && node->m_intrusiveGraphNext == nullptr;
    }
    static constexpr bool is_edge_free_(const edge_node_type* node) noexcept
    {
        return node->m_intrusiveGraphFrom == nullptr && node->m_intrusiveGraphTo == nullptr &&
            node->m_intrusiveGraphOutPrev == nullptr && node->m_intrusiveGraphOutNext == nullptr &&
            node->m_intrusiveGraphInPrev == nullptr && node->m_intrusiveGraphInNext == nullptr;
    }
    static constexpr vertex_node_type* from_of_(edge_node_type* edge) noexcept
    {
        return static_cast<vertex_node_type*>(edge->m_intrusiveGraphFrom);
    }
    static constexpr const vertex_node_type* from_of_(const edge_node_type* edge) noexcept
    {
        return static_cast<const vertex_node_type*>(edge->m_intrusiveGraphFrom);
    }
    static constexpr vertex_node_type* to_of_(edge_node_type* edge) noexcept
    {
        return static_cast<vertex_node_type*>(edge->m_intrusiveGraphTo);
    }
    static constexpr const vertex_node_type* to_of_(const edge_node_type* edge) noexcept
    {
        return static_cast<const vertex_node_type*>(edge->m_intrusiveGraphTo);
    }
    static constexpr edge_node_type* out_first_of_(vertex_node_type* vertex) noexcept
    {
        return static_cast<edge_node_type*>(vertex->m_intrusiveGraphOutFirst);
    }
    static constexpr const edge_node_type* out_first_of_(const vertex_node_type* vertex) noexcept
    {
        return static_cast<const edge_node_type*>(vertex->m_intrusiveGraphOutFirst);
    }
    static constexpr edge_node_type* in_first_of_(vertex_node_type* vertex) noexcept
    {
        return static_cast<edge_node_type*>(vertex->m_intrusiveGraphInFirst);
    }
    static constexpr const edge_node_type* in_first_of_(const vertex_node_type* vertex) noexcept
    {
        return static_cast<const edge_node_type*>(vertex->m_intrusiveGraphInFirst);
    }
    static constexpr edge_node_type* next_out_of_(edge_node_type* edge) noexcept
    {
        return static_cast<edge_node_type*>(edge->m_intrusiveGraphOutNext);
    }
    static constexpr const edge_node_type* next_out_of_(const edge_node_type* edge) noexcept
    {
        return static_cast<const edge_node_type*>(edge->m_intrusiveGraphOutNext);
    }
    static constexpr const edge_node_type* next_in_of_(const edge_node_type* edge) noexcept
    {
        return static_cast<const edge_node_type*>(edge->m_intrusiveGraphInNext);
    }
    static constexpr reference opposite_of_(edge_node_type* edge, vertex_node_type* vertex) noexcept
    {
        assert(
            (vertex == edge->m_intrusiveGraphFrom || vertex == edge->m_intrusiveGraphTo) &&
            "intrusive_graph::opposite: vertex is not an endpoint of the edge"
        );
        if (vertex == edge->m_intrusiveGraphFrom)
            return static_cast<reference>(*edge->m_intrusiveGraphTo);
        return static_cast<reference>(*edge->m_intrusiveGraphFrom);
    }
    static constexpr const_reference opposite_of_(const edge_node_type* edge, const vertex_node_type* vertex) noexcept
    {
        assert(
            (vertex == edge->m_intrusiveGraphFrom || vertex == edge->m_intrusiveGraphTo) &&
            "intrusive_graph::opposite: vertex is not an endpoint of the edge"
        );
        if (vertex == edge->m_intrusiveGraphFrom)
            return static_cast<const_reference>(*edge->m_intrusiveGraphTo);
        return static_cast<const_reference>(*edge->m_intrusiveGraphFrom);
    }
    constexpr void link_vertex_(vertex_node_type* vertex_node) noexcept
    {
        vertex_node->m_intrusiveGraphPrev = m_head.m_intrusiveGraphPrev;
        vertex_node->m_intrusiveGraphNext = &m_head;
        m_head.m_intrusiveGraphPrev->m_intrusiveGraphNext = vertex_node;
        m_head.m_intrusiveGraphPrev = vertex_node;
    }
    static constexpr void unlink_vertex_(vertex_node_type* vertex_node) noexcept
    {
        vertex_node->m_intrusiveGraphPrev->m_intrusiveGraphNext = vertex_node->m_intrusiveGraphNext;
        vertex_node->m_intrusiveGraphNext->m_intrusiveGraphPrev = vertex_node->m_intrusiveGraphPrev;
        vertex_node->m_intrusiveGraphPrev = nullptr;
        vertex_node->m_intrusiveGraphNext = nullptr;
    }
    static constexpr void append_out_(edge_node_type* edge_node) noexcept
    {
        vertex_node_type* from_node = from_of_(edge_node);
        edge_node->m_intrusiveGraphOutPrev = from_node->m_intrusiveGraphOutLast;
        edge_node->m_intrusiveGraphOutNext = nullptr;
        if (from_node->m_intrusiveGraphOutLast != nullptr)
            from_node->m_intrusiveGraphOutLast->m_intrusiveGraphOutNext = edge_node;
        else
            from_node->m_intrusiveGraphOutFirst = edge_node;
        from_node->m_intrusiveGraphOutLast = edge_node;
    }
    static constexpr void append_in_(edge_node_type* edge_node) noexcept
    {
        vertex_node_type* to_node = to_of_(edge_node);
        edge_node->m_intrusiveGraphInPrev = to_node->m_intrusiveGraphInLast;
        edge_node->m_intrusiveGraphInNext = nullptr;
        if (to_node->m_intrusiveGraphInLast != nullptr)
            to_node->m_intrusiveGraphInLast->m_intrusiveGraphInNext = edge_node;
        else
            to_node->m_intrusiveGraphInFirst = edge_node;
        to_node->m_intrusiveGraphInLast = edge_node;
    }
    static constexpr void detach_out_(edge_node_type* edge_node) noexcept
    {
        vertex_node_type* from_node = from_of_(edge_node);
        if (edge_node->m_intrusiveGraphOutPrev != nullptr)
            edge_node->m_intrusiveGraphOutPrev->m_intrusiveGraphOutNext = edge_node->m_intrusiveGraphOutNext;
        else
            from_node->m_intrusiveGraphOutFirst = edge_node->m_intrusiveGraphOutNext;
        if (edge_node->m_intrusiveGraphOutNext != nullptr)
            edge_node->m_intrusiveGraphOutNext->m_intrusiveGraphOutPrev = edge_node->m_intrusiveGraphOutPrev;
        else
            from_node->m_intrusiveGraphOutLast = edge_node->m_intrusiveGraphOutPrev;
        edge_node->m_intrusiveGraphOutPrev = nullptr;
        edge_node->m_intrusiveGraphOutNext = nullptr;
    }
    static constexpr void detach_in_(edge_node_type* edge_node) noexcept
    {
        vertex_node_type* to_node = to_of_(edge_node);
        if (edge_node->m_intrusiveGraphInPrev != nullptr)
            edge_node->m_intrusiveGraphInPrev->m_intrusiveGraphInNext = edge_node->m_intrusiveGraphInNext;
        else
            to_node->m_intrusiveGraphInFirst = edge_node->m_intrusiveGraphInNext;
        if (edge_node->m_intrusiveGraphInNext != nullptr)
            edge_node->m_intrusiveGraphInNext->m_intrusiveGraphInPrev = edge_node->m_intrusiveGraphInPrev;
        else
            to_node->m_intrusiveGraphInLast = edge_node->m_intrusiveGraphInPrev;
        edge_node->m_intrusiveGraphInPrev = nullptr;
        edge_node->m_intrusiveGraphInNext = nullptr;
    }
    constexpr void unlink_edge_(edge_node_type* edge_node) noexcept
    {
        detach_out_(edge_node);
        detach_in_(edge_node);
        edge_node->m_intrusiveGraphFrom = nullptr;
        edge_node->m_intrusiveGraphTo = nullptr;
        --m_edgeCount;
    }
    static constexpr void swap_vertex_lists_(vertex_node_type& lhs, vertex_node_type& rhs) noexcept
    {
        vertex_node_type* lhs_first = next_of_(&lhs);
        vertex_node_type* lhs_last = prev_of_(&lhs);
        vertex_node_type* rhs_first = next_of_(&rhs);
        vertex_node_type* rhs_last = prev_of_(&rhs);
        if (lhs_first == &lhs)
        {
            if (rhs_first == &rhs)
                return;
            lhs.m_intrusiveGraphNext = rhs_first;
            lhs.m_intrusiveGraphPrev = rhs_last;
            rhs_first->m_intrusiveGraphPrev = &lhs;
            rhs_last->m_intrusiveGraphNext = &lhs;
            rhs.m_intrusiveGraphNext = &rhs;
            rhs.m_intrusiveGraphPrev = &rhs;
            return;
        }
        if (rhs_first == &rhs)
        {
            rhs.m_intrusiveGraphNext = lhs_first;
            rhs.m_intrusiveGraphPrev = lhs_last;
            lhs_first->m_intrusiveGraphPrev = &rhs;
            lhs_last->m_intrusiveGraphNext = &rhs;
            lhs.m_intrusiveGraphNext = &lhs;
            lhs.m_intrusiveGraphPrev = &lhs;
            return;
        }
        lhs.m_intrusiveGraphNext = rhs_first;
        lhs.m_intrusiveGraphPrev = rhs_last;
        rhs_first->m_intrusiveGraphPrev = &lhs;
        rhs_last->m_intrusiveGraphNext = &lhs;
        rhs.m_intrusiveGraphNext = lhs_first;
        rhs.m_intrusiveGraphPrev = lhs_last;
        lhs_first->m_intrusiveGraphPrev = &rhs;
        lhs_last->m_intrusiveGraphNext = &rhs;
    }
};

// MARK: comparison
template <
    typename Vertex,
    typename Edge,
    typename VertexNode,
    typename EdgeNode,
    typename OtherVertexNode,
    typename OtherEdgeNode
>
constexpr bool operator==(
    const intrusive_graph_T<Vertex, Edge, VertexNode, EdgeNode>& lhs,
    const intrusive_graph_T<Vertex, Edge, OtherVertexNode, OtherEdgeNode>& rhs
) noexcept
{
    if (lhs.vertex_count() != rhs.vertex_count() || lhs.edge_count() != rhs.edge_count())
        return false;
    const auto same_edges = [](const auto& lhs_edges, const auto& rhs_edges) noexcept
    {
        auto lhs_edge = lhs_edges.begin();
        auto rhs_edge = rhs_edges.begin();
        while (lhs_edge != lhs_edges.end() && rhs_edge != rhs_edges.end())
        {
            if (std::addressof(*lhs_edge) != std::addressof(*rhs_edge))
                return false;
            ++lhs_edge;
            ++rhs_edge;
        }
        return lhs_edge == lhs_edges.end() && rhs_edge == rhs_edges.end();
    };
    auto lhs_vertex = lhs.begin();
    auto rhs_vertex = rhs.begin();
    while (lhs_vertex != lhs.end())
    {
        if (std::addressof(*lhs_vertex) != std::addressof(*rhs_vertex))
            return false;
        if (!same_edges(lhs.out_edges(*lhs_vertex), rhs.out_edges(*rhs_vertex)))
            return false;
        if (!same_edges(lhs.in_edges(*lhs_vertex), rhs.in_edges(*rhs_vertex)))
            return false;
        ++lhs_vertex;
        ++rhs_vertex;
    }
    return true;
}

template <
    typename Vertex,
    typename Edge,
    typename VertexNode,
    typename EdgeNode,
    typename OtherVertexNode,
    typename OtherEdgeNode
>
constexpr bool operator!=(
    const intrusive_graph_T<Vertex, Edge, VertexNode, EdgeNode>& lhs,
    const intrusive_graph_T<Vertex, Edge, OtherVertexNode, OtherEdgeNode>& rhs
) noexcept
{
    return !(lhs == rhs);
}

// MARK: swap
template <typename Vertex, typename Edge, typename VertexNode, typename EdgeNode>
constexpr void swap(
    intrusive_graph_T<Vertex, Edge, VertexNode, EdgeNode>& lhs,
    intrusive_graph_T<Vertex, Edge, VertexNode, EdgeNode>& rhs
) noexcept
{
    lhs.swap(rhs);
}
}

namespace kawaii::utl
{
using intrusive_graph_vertex_node = ::kawaii_internal::utl::intrusive_graph_vertex_node_T;
using intrusive_graph_edge_node = ::kawaii_internal::utl::intrusive_graph_edge_node_T;
template <
    typename Vertex,
    typename Edge,
    typename VertexNode = ::kawaii_internal::utl::intrusive_graph_vertex_node_T,
    typename EdgeNode = ::kawaii_internal::utl::intrusive_graph_edge_node_T
>
using intrusive_graph = ::kawaii_internal::utl::intrusive_graph_T<Vertex, Edge, VertexNode, EdgeNode>;
}

#endif
