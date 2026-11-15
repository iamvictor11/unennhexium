// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_11_intrusive_graph —— 检验 kawaii::utl::intrusive_graph 的顶点 / 边 hook、出入边遍历与 constexpr 支持
//
//   1. insert_vertex / vertex_count / 顶点遍历（含 --end()）
//   2. insert_edge / out_edges / in_edges / source / target / has_edge
//   3. 出度 / 入度 / 度数
//   4. 平行边与自环
//   5. erase_edge（返回后继）/ clear 后元素仍可复用
//   6. erase_vertex 连带摘除关联边
//   7. erase_out_edges / erase_in_edges：只摘边、留顶点
//   8. 无向关系：一条边 + opposite
//   9. swap / == / !=
//  10. 自定义 hook：同一个顶点 / 边同时进两个图
//  11. const 视图
//  12. 契约：不分配、不拷贝 / 移动元素，hook 平凡析构
//  13. constexpr 用例

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_intrusive_graph.hxx"
#include <cstddef>
#include <cstdio>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>
#include <vector>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

struct node : utl::intrusive_graph_vertex_node
{
    int id{ 0 };
    constexpr node() noexcept = default;
    explicit constexpr node(int value) noexcept : id{ value } {}
    friend constexpr bool operator==(const node& lhs, const node& rhs) noexcept { return lhs.id == rhs.id; }
};

struct link : utl::intrusive_graph_edge_node
{
    int weight{ 0 };
    constexpr link() noexcept = default;
    explicit constexpr link(int value) noexcept : weight{ value } {}
};

namespace
{
using graph_type = utl::intrusive_graph<node, link>;

constexpr bool constexpr_graph_ops() noexcept
{
    node a{ 0 };
    node b{ 1 };
    node c{ 2 };
    link ab{ 10 };
    link bc{ 20 };
    link ca{ 30 };
    graph_type graph;
    graph.insert_vertex(a);
    graph.insert_vertex(b);
    graph.insert_vertex(c);
    if (graph.empty() || graph.vertex_count() != 3 || graph.edge_count() != 0)
        return false;
    graph.insert_edge(ab, a, b);
    graph.insert_edge(bc, b, c);
    graph.insert_edge(ca, c, a);
    if (graph.edge_count() != 3)
        return false;
    if (graph.out_degree(a) != 1 || graph.in_degree(a) != 1 || graph.degree(a) != 2)
        return false;
    if (&graph.source(ab) != &a || &graph.target(ab) != &b)
        return false;
    if (&graph.opposite(ab, a) != &b || &graph.opposite(ab, b) != &a)
        return false;
    int out_total = 0;
    for (const auto& edge : graph.out_edges(a))
        out_total += edge.weight;
    int in_total = 0;
    for (const auto& edge : graph.in_edges(a))
        in_total += edge.weight;
    if (out_total != 10 || in_total != 30)
        return false;
    graph.erase_edge(ab);
    if (graph.edge_count() != 2 || graph.out_degree(a) != 0)
        return false;
    graph.insert_edge(ab, a, b);
    graph.erase_vertex(b);
    if (graph.vertex_count() != 2 || graph.edge_count() != 1)
        return false;
    if (&graph.source(ca) != &c || graph.out_degree(a) != 0)
        return false;
    graph.clear();
    return graph.empty() && graph.edge_count() == 0;
}

static_assert(std::is_same_v<graph_type::vertex_type, node>);
static_assert(std::is_same_v<graph_type::edge_type, link>);
static_assert(std::is_same_v<graph_type::value_type, node>);
static_assert(std::is_same_v<graph_type::vertex_node_type, utl::intrusive_graph_vertex_node>);
static_assert(std::is_same_v<graph_type::edge_node_type, utl::intrusive_graph_edge_node>);
static_assert(std::is_same_v<graph_type::size_type, std::size_t>);
static_assert(std::is_same_v<graph_type::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<graph_type::reference, node&>);
static_assert(std::is_same_v<graph_type::const_reference, const node&>);
static_assert(std::is_same_v<graph_type::pointer, node*>);
static_assert(std::is_same_v<graph_type::edge_reference, link&>);
static_assert(std::is_same_v<graph_type::const_edge_reference, const link&>);
static_assert(std::bidirectional_iterator<graph_type::vertex_iterator>);
static_assert(std::bidirectional_iterator<graph_type::const_vertex_iterator>);
static_assert(std::forward_iterator<graph_type::out_edge_iterator>);
static_assert(std::forward_iterator<graph_type::const_out_edge_iterator>);
static_assert(std::forward_iterator<graph_type::in_edge_iterator>);
static_assert(std::forward_iterator<graph_type::const_in_edge_iterator>);
static_assert(std::convertible_to<graph_type::vertex_iterator, graph_type::const_vertex_iterator>);
static_assert(std::convertible_to<graph_type::out_edge_iterator, graph_type::const_out_edge_iterator>);
static_assert(std::convertible_to<graph_type::in_edge_iterator, graph_type::const_in_edge_iterator>);
static_assert(std::ranges::bidirectional_range<graph_type::vertex_range>);
static_assert(std::ranges::bidirectional_range<graph_type::const_vertex_range>);
static_assert(std::ranges::forward_range<graph_type::out_edge_range>);
static_assert(std::ranges::forward_range<graph_type::const_out_edge_range>);
static_assert(std::ranges::forward_range<graph_type::in_edge_range>);
static_assert(std::ranges::forward_range<graph_type::const_in_edge_range>);
static_assert(std::is_nothrow_default_constructible_v<graph_type>);
static_assert(!std::is_copy_constructible_v<graph_type>);
static_assert(!std::is_move_constructible_v<graph_type>);
static_assert(std::is_trivially_destructible_v<graph_type>);
static_assert(std::is_trivially_destructible_v<utl::intrusive_graph_vertex_node>);
static_assert(std::is_trivially_destructible_v<utl::intrusive_graph_edge_node>);
static_assert(noexcept(std::declval<graph_type&>().insert_vertex(std::declval<node&>())));
static_assert(noexcept(std::declval<graph_type&>().erase_vertex(std::declval<node&>())));
static_assert(noexcept(std::declval<graph_type&>().insert_edge(
    std::declval<link&>(),
    std::declval<node&>(),
    std::declval<node&>()
)));
static_assert(noexcept(std::declval<graph_type&>().erase_edge(std::declval<link&>())));
static_assert(noexcept(std::declval<graph_type&>().erase_out_edges(std::declval<node&>())));
static_assert(noexcept(std::declval<graph_type&>().erase_in_edges(std::declval<node&>())));
static_assert(noexcept(std::declval<graph_type&>().out_edges(std::declval<node&>())));
static_assert(noexcept(std::declval<graph_type&>().in_edges(std::declval<node&>())));
static_assert(noexcept(std::declval<const graph_type&>().out_degree(std::declval<const node&>())));
static_assert(noexcept(std::declval<const graph_type&>().in_degree(std::declval<const node&>())));
static_assert(noexcept(std::declval<const graph_type&>().degree(std::declval<const node&>())));
static_assert(noexcept(std::declval<const graph_type&>().has_edge(
    std::declval<const node&>(),
    std::declval<const node&>()
)));
static_assert(noexcept(std::declval<graph_type&>().clear()));
static_assert(noexcept(std::declval<graph_type&>().swap(std::declval<graph_type&>())));
static_assert(constexpr_graph_ops());

int g_pass = 0;
int g_fail = 0;

const char* const kGreen = ansi::fg_green.data();
const char* const kRed   = ansi::fg_red.data();
const char* const kReset = ansi::reset.data();

void record(bool ok, const char* label)
{
    if (ok) { ++g_pass; }
    else { ++g_fail; }
    printf("  %s%s%s %-46s ", ok ? kGreen : kRed, ok ? "ok" : "FAIL", kReset, label);
}

void section(const char* title)
{
    printf("\n%s%s== %s ==%s\n", ansi::bold.data(), ansi::fg_cyan.data(), title, kReset);
}

void print_values(const std::vector<int>& values)
{
    printf("[");
    for (std::size_t i = 0; i < values.size(); ++i)
    {
        if (i != 0) printf(" ");
        printf("%d", values[i]);
    }
    printf("]");
}

void check_values(const char* label, const std::vector<int>& got, std::initializer_list<int> want)
{
    const std::vector<int> expected(want.begin(), want.end());
    record(got == expected, label);
    printf("got ");
    print_values(got);
    printf(" want ");
    print_values(expected);
    printf("\n");
}

void check_bool(const char* label, bool ok)
{
    record(ok, label);
    printf("got %s\n", ok ? "true" : "false");
}

void check_size(const char* label, std::size_t got, std::size_t want)
{
    record(got == want, label);
    printf("got %-8zu want %-8zu\n", got, want);
}

void check_int(const char* label, long long got, long long want)
{
    record(got == want, label);
    printf("got %-8lld want %-8lld\n", got, want);
}

template <typename Range>
std::vector<int> collect_ids(const Range& range)
{
    std::vector<int> values;
    for (const auto& value : range)
        values.push_back(int(value.id));
    return values;
}

template <typename Range>
std::vector<int> collect_weights(const Range& range)
{
    std::vector<int> values;
    for (const auto& value : range)
        values.push_back(int(value.weight));
    return values;
}

void test_vertices()
{
    section("1. insert_vertex / vertex_count / 顶点遍历（含 --end()）");
    node a{ 0 };
    node b{ 1 };
    node c{ 2 };
    graph_type graph;
    check_bool(
        "空图 empty / vertex_count / edge_count",
        graph.empty() && graph.vertex_count() == 0 && graph.edge_count() == 0
    );
    graph.insert_vertex(a);
    graph.insert_vertex(b);
    graph.insert_vertex(c);
    check_values("insert_vertex ×3 的顺序即插入顺序", collect_ids(graph), { 0, 1, 2 });
    check_size("vertex_count()", graph.vertex_count(), 3);
    check_bool("begin() 指向第一个顶点", std::addressof(*graph.begin()) == std::addressof(a));
    auto last = graph.end();
    --last;
    check_bool("--end() 指向最后一个顶点", std::addressof(*last) == std::addressof(c));
    --last;
    check_bool("再 -- 指向中间顶点", std::addressof(*last) == std::addressof(b));
    check_bool("vertices() 与 begin() / end() 一致", collect_ids(graph.vertices()) == collect_ids(graph));
    check_bool("顶点地址不变（不拷贝元素）", std::addressof(*graph.begin()) == std::addressof(a));
}

void test_edges()
{
    section("2. insert_edge / out_edges / in_edges / source / target / has_edge");
    node a{ 0 };
    node b{ 1 };
    node c{ 2 };
    link ab{ 10 };
    link bc{ 20 };
    link ca{ 30 };
    graph_type graph;
    graph.insert_vertex(a);
    graph.insert_vertex(b);
    graph.insert_vertex(c);
    graph.insert_edge(ab, a, b);
    graph.insert_edge(bc, b, c);
    graph.insert_edge(ca, c, a);
    check_size("edge_count()", graph.edge_count(), 3);
    check_values("out_edges(a)", collect_weights(graph.out_edges(a)), { 10 });
    check_values("out_edges(b)", collect_weights(graph.out_edges(b)), { 20 });
    check_values("out_edges(c)", collect_weights(graph.out_edges(c)), { 30 });
    check_values("in_edges(a)", collect_weights(graph.in_edges(a)), { 30 });
    check_values("in_edges(b)", collect_weights(graph.in_edges(b)), { 10 });
    check_values("in_edges(c)", collect_weights(graph.in_edges(c)), { 20 });
    check_bool(
        "source(ab) / target(ab)",
        std::addressof(graph.source(ab)) == std::addressof(a) && std::addressof(graph.target(ab)) == std::addressof(b)
    );
    check_bool(
        "source(ca) / target(ca)",
        std::addressof(graph.source(ca)) == std::addressof(c) && std::addressof(graph.target(ca)) == std::addressof(a)
    );
    check_bool("has_edge 命中直接边", graph.has_edge(a, b) && graph.has_edge(b, c) && graph.has_edge(c, a));
    check_bool("has_edge 只看直接边（反向 / 跨跳都算没有）", !graph.has_edge(b, a) && !graph.has_edge(a, c));
}

void test_degrees()
{
    section("3. 出度 / 入度 / 度数");
    node a{ 0 };
    node b{ 1 };
    node c{ 2 };
    link ab{ 10 };
    link ac{ 11 };
    link bc{ 20 };
    graph_type graph;
    graph.insert_vertex(a);
    graph.insert_vertex(b);
    graph.insert_vertex(c);
    graph.insert_edge(ab, a, b);
    graph.insert_edge(ac, a, c);
    graph.insert_edge(bc, b, c);
    check_size("out_degree(a)", graph.out_degree(a), 2);
    check_size("in_degree(a)", graph.in_degree(a), 0);
    check_size("degree(a)", graph.degree(a), 2);
    check_size("out_degree(c)", graph.out_degree(c), 0);
    check_size("in_degree(c)", graph.in_degree(c), 2);
    check_size("degree(c)", graph.degree(c), 2);
    check_size("out_degree(b)", graph.out_degree(b), 1);
    check_size("in_degree(b)", graph.in_degree(b), 1);
    check_size("degree(b)", graph.degree(b), 2);
}

void test_parallel_and_self_loop()
{
    section("4. 平行边与自环");
    node a{ 0 };
    node b{ 1 };
    link ab1{ 10 };
    link ab2{ 11 };
    link loop{ 99 };
    graph_type graph;
    graph.insert_vertex(a);
    graph.insert_vertex(b);
    graph.insert_edge(ab1, a, b);
    graph.insert_edge(ab2, a, b);
    graph.insert_edge(loop, a, a);
    check_size("平行边 + 自环的 edge_count", graph.edge_count(), 3);
    check_values("a 的出边顺序", collect_weights(graph.out_edges(a)), { 10, 11, 99 });
    check_values("a 的入边只有自环", collect_weights(graph.in_edges(a)), { 99 });
    check_size("out_degree(a)", graph.out_degree(a), 3);
    check_size("in_degree(a)", graph.in_degree(a), 1);
    check_size("degree(a) 把自环算两次", graph.degree(a), 4);
    check_bool(
        "自环的 source / target 都是 a",
        std::addressof(graph.source(loop)) == std::addressof(a) && std::addressof(graph.target(loop)) == std::addressof(a)
    );
    check_bool("自环的 opposite(a) 仍是 a", std::addressof(graph.opposite(loop, a)) == std::addressof(a));
    graph.erase_vertex(a);
    check_bool("erase_vertex 连带删掉平行边与自环", graph.edge_count() == 0 && graph.vertex_count() == 1);
}

void test_erase()
{
    section("5. erase_edge（返回后继）/ clear 后元素仍可复用");
    node a{ 0 };
    node b{ 1 };
    link ab1{ 10 };
    link ab2{ 11 };
    link ba{ 20 };
    graph_type graph;
    graph.insert_vertex(a);
    graph.insert_vertex(b);
    auto first = graph.insert_edge(ab1, a, b);
    graph.insert_edge(ab2, a, b);
    check_int("insert_edge 返回的迭代器指向该边", first->weight, 10);
    auto next = graph.erase_edge(ab1);
    check_int("erase_edge 返回出边表后继", next->weight, 11);
    check_size("erase_edge 后 edge_count", graph.edge_count(), 1);
    check_values("erase_edge 同时从两端表摘除（b 的入边）", collect_weights(graph.in_edges(b)), { 11 });
    graph.insert_edge(ba, b, a);
    check_values("erase 后 a 的出边只剩 ab2", collect_weights(graph.out_edges(a)), { 11 });
    graph.insert_edge(ab1, a, b);
    check_bool(
        "被 erase 的边可以重新插入并换回端点",
        std::addressof(graph.source(ab1)) == std::addressof(a) && std::addressof(graph.target(ab1)) == std::addressof(b)
    );
    auto after = graph.erase_edge(ab1);
    check_bool("删掉出边表最后一条后返回 end()", after.node() == nullptr);
    graph.erase_edge(ab2);
    graph.erase_edge(ba);
    check_size("全部 erase_edge 后 edge_count", graph.edge_count(), 0);
    check_bool("顶点还都在", graph.vertex_count() == 2);
    graph.insert_edge(ab1, a, b);
    graph.insert_edge(ba, b, a);
    graph.clear();
    check_bool("clear 后为空", graph.empty() && graph.edge_count() == 0);
    graph.insert_vertex(a);
    graph.insert_vertex(b);
    graph.insert_edge(ab2, a, b);
    check_bool(
        "clear 后顶点 / 边可复用",
        graph.vertex_count() == 2 && graph.edge_count() == 1 &&
        std::addressof(*graph.out_edges(a).begin()) == std::addressof(ab2)
    );
}

void test_erase_vertex()
{
    section("6. erase_vertex 连带摘除关联边");
    node a{ 0 };
    node b{ 1 };
    node c{ 2 };
    link ab{ 10 };
    link ba{ 11 };
    link bc{ 20 };
    link ca{ 30 };
    graph_type graph;
    graph.insert_vertex(a);
    graph.insert_vertex(b);
    graph.insert_vertex(c);
    graph.insert_edge(ab, a, b);
    graph.insert_edge(ba, b, a);
    graph.insert_edge(bc, b, c);
    graph.insert_edge(ca, c, a);
    auto next_vertex = graph.erase_vertex(b);
    check_int("erase_vertex 返回下一个顶点", next_vertex->id, 2);
    check_size("顶点数", graph.vertex_count(), 2);
    check_size("关联的入边与出边都被摘除", graph.edge_count(), 1);
    check_values("a 的入边只剩 ca", collect_weights(graph.in_edges(a)), { 30 });
    check_bool("b 的出边也从 a 的出边表里摘掉了", graph.out_degree(a) == 0);
    graph.insert_edge(ab, a, c);
    check_values("重新插入 ab 为 a→c", collect_weights(graph.out_edges(a)), { 10 });
    check_values("c 的入边", collect_weights(graph.in_edges(c)), { 10 });
    graph.erase_vertex(a);
    check_bool("erase_vertex(a) 后只剩 c 与两端被摘的边", graph.vertex_count() == 1 && graph.edge_count() == 0);
}

void test_erase_incident()
{
    section("7. erase_out_edges / erase_in_edges：只摘边、留顶点");
    node a{ 0 };
    node b{ 1 };
    link ab{ 10 };
    link ba{ 11 };
    link loop{ 99 };
    graph_type graph;
    graph.insert_vertex(a);
    graph.insert_vertex(b);
    graph.insert_edge(ab, a, b);
    graph.insert_edge(ba, b, a);
    graph.insert_edge(loop, a, a);
    check_size("erase_in_edges(a) 摘掉 ba 与自环", graph.erase_in_edges(a), 2);
    check_size("剩下的边", graph.edge_count(), 1);
    check_bool("两个顶点都还在", graph.vertex_count() == 2);
    check_values("a 的出边只剩 ab", collect_weights(graph.out_edges(a)), { 10 });
    check_bool("b 没有出边了", graph.out_edges(b).empty());
    check_size("再 erase_in_edges(a) 无事可做", graph.erase_in_edges(a), 0);
    check_size("erase_out_edges(a) 摘掉 ab", graph.erase_out_edges(a), 1);
    check_bool("边清空但顶点仍在", graph.edge_count() == 0 && graph.vertex_count() == 2);
    graph.insert_edge(loop, a, a);
    const std::size_t loop_degree = graph.out_degree(a) + graph.in_degree(a);
    check_size("自环同时出现在 out 与 in 边表", loop_degree, 2);
    check_size("erase_out_edges(a) 会把自环整体摘掉", graph.erase_out_edges(a), 1);
    check_bool("自环不再出现在入边表", graph.in_edges(a).empty() && graph.edge_count() == 0);
}

void test_undirected()
{
    section("8. 无向关系：一条边 + opposite");
    node a{ 0 };
    node b{ 1 };
    node c{ 2 };
    link ab{ 10 };
    link ac{ 11 };
    graph_type graph;
    graph.insert_vertex(a);
    graph.insert_vertex(b);
    graph.insert_vertex(c);
    graph.insert_edge(ab, a, b);
    graph.insert_edge(ac, a, c);
    int neighbour_sum = 0;
    for (const auto& edge : graph.out_edges(a))
        neighbour_sum += graph.opposite(edge, a).id;
    check_int("无向邻接：out_edges + opposite", neighbour_sum, 3);
    int reverse_sum = -1;
    for (const auto& edge : graph.in_edges(b))
        reverse_sum = graph.opposite(edge, b).id;
    check_int("从另一端看 in_edges + opposite", reverse_sum, 0);
    check_bool(
        "opposite 双向一致",
        std::addressof(graph.opposite(ab, a)) == std::addressof(b) &&
        std::addressof(graph.opposite(ab, b)) == std::addressof(a)
    );
}

void test_swap_compare()
{
    section("9. swap / == / !=");
    node a{ 0 };
    node b{ 1 };
    node c{ 2 };
    node d{ 3 };
    link ab{ 10 };
    link cd{ 20 };
    graph_type lhs;
    graph_type rhs;
    lhs.insert_vertex(a);
    lhs.insert_vertex(b);
    lhs.insert_edge(ab, a, b);
    rhs.insert_vertex(c);
    rhs.insert_vertex(d);
    rhs.insert_edge(cd, c, d);
    check_bool("不同图 !=", lhs != rhs);
    check_bool("同一个图与自己 ==", lhs == lhs);
    lhs.swap(rhs);
    check_values("swap 后 lhs 的顶点", collect_ids(lhs), { 2, 3 });
    check_values("swap 后 rhs 的顶点", collect_ids(rhs), { 0, 1 });
    check_values("swap 后 lhs 的出边", collect_weights(lhs.out_edges(*lhs.begin())), { 20 });
    const std::size_t swapped_edges = lhs.edge_count() + rhs.edge_count();
    check_size("swap 后两侧 edge_count", swapped_edges, 2);
    check_bool(
        "swap 后边仍指向各自端点",
        std::addressof(lhs.source(cd)) == std::addressof(c) && std::addressof(rhs.target(ab)) == std::addressof(b)
    );
    using std::swap;
    swap(lhs, rhs);
    check_values("ADL swap 还原 lhs", collect_ids(lhs), { 0, 1 });
    graph_type empty_side;
    lhs.swap(empty_side);
    check_bool(
        "swap 空与非空",
        lhs.empty() && empty_side.vertex_count() == 2 && empty_side.edge_count() == 1
    );
    lhs.swap(empty_side);
    check_bool("swap 回来结构不变", collect_ids(lhs) == std::vector<int>{ 0, 1 } && lhs.edge_count() == 1);
    graph_type other_empty;
    check_bool("两个空图 ==", lhs != other_empty && graph_type{} == other_empty);
}

void test_custom_hook()
{
    section("10. 自定义 hook：同一个顶点 / 边同时进两个图");
    struct first_vertex_hook : utl::intrusive_graph_vertex_node {};
    struct second_vertex_hook : utl::intrusive_graph_vertex_node {};
    struct first_edge_hook : utl::intrusive_graph_edge_node {};
    struct second_edge_hook : utl::intrusive_graph_edge_node {};
    struct multi_node : first_vertex_hook, second_vertex_hook
    {
        int id{ 0 };
        explicit multi_node(int value) noexcept : id{ value } {}
    };
    struct multi_edge : first_edge_hook, second_edge_hook
    {
        int weight{ 0 };
        explicit multi_edge(int value) noexcept : weight{ value } {}
    };
    multi_node one{ 0 };
    multi_node two{ 1 };
    multi_edge edge{ 10 };
    utl::intrusive_graph<multi_node, multi_edge, first_vertex_hook, first_edge_hook> by_first;
    utl::intrusive_graph<multi_node, multi_edge, second_vertex_hook, second_edge_hook> by_second;
    by_first.insert_vertex(one);
    by_first.insert_vertex(two);
    by_first.insert_edge(edge, one, two);
    by_second.insert_vertex(one);
    by_second.insert_vertex(two);
    by_second.insert_edge(edge, one, two);
    const std::size_t both_vertices = by_first.vertex_count() + by_second.vertex_count();
    const std::size_t both_edges = by_first.edge_count() + by_second.edge_count();
    check_size("两个图各自持有顶点", both_vertices, 4);
    check_size("两个图各自持有边", both_edges, 2);
    check_bool(
        "one 在两个图中都是首顶点",
        std::addressof(*by_first.begin()) == std::addressof(one) &&
        std::addressof(*by_second.begin()) == std::addressof(one)
    );
    check_bool(
        "边在两个图中端点各自成立",
        std::addressof(by_first.target(edge)) == std::addressof(two) &&
        std::addressof(by_second.source(edge)) == std::addressof(one)
    );
    check_bool("同一批对象、同样顺序的两个图 ==", by_first == by_second);
    by_first.clear();
    check_bool("清一个图不影响另一个", by_second.vertex_count() == 2 && by_second.edge_count() == 1);
    check_bool("清掉的图 hook 可复用", by_first.vertex_count() == 0 && by_first.empty());
    by_first.insert_vertex(one);
    check_bool("重新插入只需空第一个图的 hook", by_first.vertex_count() == 1 && by_second.vertex_count() == 2);
}

void test_const_view()
{
    section("11. const 视图");
    node a{ 0 };
    node b{ 1 };
    link ab{ 10 };
    graph_type graph;
    graph.insert_vertex(a);
    graph.insert_vertex(b);
    graph.insert_edge(ab, a, b);
    const graph_type& cgraph = graph;
    check_size("const vertex_count", cgraph.vertex_count(), 2);
    check_values("const 顶点遍历", collect_ids(cgraph), { 0, 1 });
    check_values("const vertices()", collect_ids(cgraph.vertices()), { 0, 1 });
    auto second_vertex = cgraph.begin();
    ++second_vertex;
    check_values("const out_edges", collect_weights(cgraph.out_edges(*cgraph.cbegin())), { 10 });
    check_values("const in_edges", collect_weights(cgraph.in_edges(*second_vertex)), { 10 });
    check_size("const out_degree", cgraph.out_degree(*cgraph.cbegin()), 1);
    check_size("const in_degree", cgraph.in_degree(*second_vertex), 1);
    const int endpoint_sum = cgraph.source(ab).id + cgraph.target(ab).id;
    check_int("const source / target", endpoint_sum, 1);
    check_bool("const 迭代器可转换", std::addressof(*cgraph.cbegin()) == std::addressof(a));
}

void test_contract()
{
    section("12. 契约：不分配、不拷贝 / 移动元素，hook 平凡析构");
    const bool not_copyable = !std::is_copy_constructible_v<graph_type>;
    const bool not_movable = !std::is_move_constructible_v<graph_type>;
    check_bool("图不拷贝 / 不移动", not_copyable && not_movable);
    const bool graph_trivial = std::is_trivially_destructible_v<graph_type>;
    check_bool("图析构平凡（不做任何事）", graph_trivial);
    const bool hooks_trivial = std::is_trivially_destructible_v<utl::intrusive_graph_vertex_node>;
    const bool edge_hook_trivial = std::is_trivially_destructible_v<utl::intrusive_graph_edge_node>;
    check_bool("hook 平凡析构（可平凡继承）", hooks_trivial && edge_hook_trivial);
    const std::size_t graph_bytes = sizeof(graph_type);
    const std::size_t graph_limit = 8 * sizeof(void*);
    check_bool("图只存指针与计数", graph_bytes <= graph_limit);
    const std::size_t vertex_hook_bytes = sizeof(utl::intrusive_graph_vertex_node);
    const std::size_t edge_hook_bytes = sizeof(utl::intrusive_graph_edge_node);
    const std::size_t six_pointers = 6 * sizeof(void*);
    check_bool("hook 只存指针", vertex_hook_bytes == six_pointers && edge_hook_bytes == six_pointers);
}

void test_constexpr_cases()
{
    section("13. constexpr 用例");
    check_bool("constexpr_graph_ops() 返回 true", constexpr_graph_ops());
    check_bool("迭代器声明为 constexpr 友好", std::bidirectional_iterator<graph_type::vertex_iterator>);
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_11_intrusive_graph: intrusive_graph 的顶点 / 边 hook、出入边遍历与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(intrusive_graph<node, link>) = %zu, sizeof(node) = %zu, sizeof(link) = %zu\n",
        sizeof(graph_type), sizeof(node), sizeof(link)
    );

    test_vertices();
    test_edges();
    test_degrees();
    test_parallel_and_self_loop();
    test_erase();
    test_erase_vertex();
    test_erase_incident();
    test_undirected();
    test_swap_compare();
    test_custom_hook();
    test_const_view();
    test_contract();
    test_constexpr_cases();

    printf(
        "\n  契约提示：顶点 / 边销毁时必须已摘链；库不做 auto_unlink，析构里也没有 assert。\n"
    );

    const bool all_ok = (g_fail == 0);
    printf(
        "\n%s%s%s 共 %d 项检查: %s%d 通过%s, %s%d 失败%s\n",
        ansi::bold.data(), all_ok ? kGreen : kRed, all_ok ? "[PASS]" : "[FAIL]",
        g_pass + g_fail,
        kGreen, g_pass, kReset,
        kRed, g_fail, kReset
    );

    waitEnter();
    return all_ok ? 0 : 1;
}
