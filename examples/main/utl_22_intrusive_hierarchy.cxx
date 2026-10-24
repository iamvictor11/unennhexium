// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_22_intrusive_hierarchy —— 检验 kawaii::utl::intrusive_hierarchy 的侵入式 hook、森林语义与 constexpr 支持
//
//   1. 多根森林：没有唯一根，根链顺序 = 插入顺序
//   2. 子节点顺序 = 插入顺序：push_back / push_front / insert
//   3. sort(parent, cmp) / sort(parent) / sort()：稳定排序
//   4. 三种遍历：preorder / postorder / breadth_first
//   5. children(node) 轻量 range 与 for_each_child
//   6. extract 保留子树、erase 只摘链不销毁、pop_front / pop_back
//   7. 查询：size / empty / count_children / parent / is_root / contains / front / back
//   8. swap / ==（值相等）
//   9. erase_promote / extract_children：子节点按原顺序提升到父节点
//  10. constexpr 用例
//  11. 契约：无分配 / 无构造析构、元素必须比容器活得久、hook 平凡

#include "kua.hxx"
#include kawaii_etc_ansi
#include kawaii_utl_intrusive_hierarchy
#include <cstddef>
#include <cstdio>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

struct widget : utl::intrusive_hierarchy_node_t
{
    int value{ 0 };
    constexpr widget() noexcept = default;
    explicit constexpr widget(int v) noexcept : value{ v } {}
    friend constexpr bool operator==(const widget& lhs, const widget& rhs) noexcept { return lhs.value == rhs.value; }
    friend constexpr bool operator<(const widget& lhs, const widget& rhs) noexcept { return lhs.value < rhs.value; }
};

using tree = utl::intrusive_hierarchy<widget>;

namespace
{
widget& as_widget(utl::intrusive_hierarchy_node_t& node) { return static_cast<widget&>(node); }
const widget& as_widget(const utl::intrusive_hierarchy_node_t& node) { return static_cast<const widget&>(node); }

template <typename Tree>
std::vector<int> root_values(const Tree& forest)
{
    std::vector<int> result;
    for (const auto* root = forest.first_root(); root != nullptr; root = root->m_intrusiveHierarchyNextSibling)
        result.push_back(as_widget(*root).value);
    return result;
}

template <typename Tree>
std::vector<int> child_values(const Tree& forest, const typename Tree::node_type* node)
{
    std::vector<int> result;
    for (const auto& child : forest.children(node))
        result.push_back(as_widget(child).value);
    return result;
}

template <typename Tree>
std::vector<int> preorder_values(const Tree& forest)
{
    std::vector<int> result;
    forest.for_each_preorder([&](const auto& node) { result.push_back(as_widget(node).value); });
    return result;
}

template <typename Tree>
std::vector<int> postorder_values(const Tree& forest)
{
    std::vector<int> result;
    forest.for_each_postorder([&](const auto& node) { result.push_back(as_widget(node).value); });
    return result;
}

template <typename Tree>
std::vector<int> breadth_first_values(const Tree& forest)
{
    std::vector<int> result;
    forest.for_each_breadth_first([&](const auto& node) { result.push_back(as_widget(node).value); });
    return result;
}

template <typename Tree>
concept has_emplace_back = requires (Tree& forest, typename Tree::node_type* parent) {
    forest.emplace_back(parent);
};

constexpr bool constexpr_intrusive_ops()
{
    widget a{ 1 };
    widget b{ 5 };
    widget c{ 4 };
    widget d{ 2 };
    widget e{ 3 };
    utl::intrusive_hierarchy<widget> forest;
    forest.push_back(a);
    forest.push_back(b);
    forest.push_back(&a, c);
    forest.push_back(&a, d);
    forest.push_back(&b, e);
    if (forest.size() != 5 || forest.empty())
        return false;
    if (!forest.is_root(&a) || forest.is_root(&d) || forest.parent(&d) != &a)
        return false;
    if (forest.count_children(&a) != 2 || forest.count_children(&b) != 1)
        return false;
    forest.sort(&a);
    if (static_cast<widget&>(forest.front(&a)).value != 2 || static_cast<widget&>(forest.back(&a)).value != 4)
        return false;
    auto& lifted = forest.extract(forest.front(&a));
    if (!forest.is_root(&lifted) || forest.count_children(&a) != 1 || forest.size() != 5)
        return false;
    if (forest.erase(lifted) != 1 || forest.size() != 4)
        return false;
    if (lifted.m_intrusiveHierarchyParent != nullptr || lifted.m_intrusiveHierarchyNextSibling != nullptr)
        return false;
    int sum = 0;
    forest.for_each_breadth_first([&](auto& node) { sum += static_cast<widget&>(node).value; });
    return sum == 13;
}

static_assert(constexpr_intrusive_ops());
static_assert(std::forward_iterator<tree::child_iterator>);
static_assert(std::forward_iterator<tree::const_child_iterator>);
static_assert(!has_emplace_back<tree>);
static_assert(std::is_trivially_destructible_v<tree>);
static_assert(!std::is_copy_constructible_v<tree> && !std::is_move_constructible_v<tree>);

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

void check_order(const char* label, const std::vector<int>& got, std::initializer_list<int> want)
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

void test_forest_and_insertion_order()
{
    section("1. 多根森林 + 插入顺序");
    widget w1{ 1 };
    widget w2{ 2 };
    widget w11{ 11 };
    widget w12{ 12 };
    widget w21{ 21 };
    tree forest;
    forest.push_back(w1);
    forest.push_back(w2);
    forest.push_back(&w1, w11);
    forest.push_back(&w1, w12);
    forest.push_back(&w2, w21);
    check_size("size() 节点总数", forest.size(), 5);
    check_bool("empty() 为 false", !forest.empty());
    check_bool("无唯一根：两个根", forest.first_root() == &w1 && w1.m_intrusiveHierarchyNextSibling == &w2);
    check_order("根链顺序 = 插入顺序", root_values(forest), { 1, 2 });
    check_order("w1 子节点顺序 = 插入顺序", child_values(forest, &w1), { 11, 12 });
    check_order("w2 子节点顺序", child_values(forest, &w2), { 21 });
    check_bool("is_root 只在根上为真", forest.is_root(&w1) && !forest.is_root(&w11));
    check_bool("parent(w1) == nullptr", forest.parent(&w1) == nullptr);
    check_bool("parent(w11) == w1", forest.parent(&w11) == &w1);
    check_size("count_children(w1)", forest.count_children(&w1), 2);
    check_int("front(w1)", as_widget(forest.front(&w1)).value, 11);
    check_int("back(w1)", as_widget(forest.back(&w1)).value, 12);
    check_bool("contains 命中 / nullptr 不命中", forest.contains(&w21) && !forest.contains(nullptr));
    check_bool("容器只存 hook：元素地址就是用户对象地址", std::addressof(as_widget(forest.front(&w1))) == std::addressof(w11));
}

void test_push_insert_extract_erase()
{
    section("2. push_back / push_front / insert / extract / erase / pop");
    widget r1{ 1 };
    widget r2{ 2 };
    widget c11{ 11 };
    widget c12{ 12 };
    widget c21{ 21 };
    tree forest;
    forest.push_back(r1);
    forest.push_back(r2);
    forest.push_back(&r1, c11);
    forest.push_back(&r1, c12);
    forest.push_back(&r2, c21);

    widget c10{ 10 };
    forest.push_front(&r1, c10);
    check_order("push_front 插到最前", child_values(forest, &r1), { 10, 11, 12 });

    widget c13{ 13 };
    forest.push_back(&r1, c13);
    check_order("push_back 追加到末尾", child_values(forest, &r1), { 10, 11, 12, 13 });

    widget c15{ 15 };
    forest.insert(&c12, &r1, c15);
    check_order("insert(pos, parent, child&)", child_values(forest, &r1), { 10, 11, 15, 12, 13 });

    widget g121{ 121 };
    forest.push_back(&c12, g121);
    auto& lifted = forest.extract(c12);
    check_bool("extract 后节点成为根", forest.is_root(&c12));
    check_size("extract 保留下挂子树", forest.count_children(&c12), 1);
    check_bool("extract 后子树仍在森林里", forest.contains(&g121));
    check_order("extract 把子树追加到根链尾", root_values(forest), { 1, 2, 12 });
    check_size("extract 不改变 size()", forest.size(), 9);
    (void)lifted;

    check_size("erase 返回摘链的节点数", forest.erase(c12), 2);
    check_size("erase 后 size() 减少", forest.size(), 7);
    check_bool("erase 只摘链：c12 的 hook 归零", c12.m_intrusiveHierarchyParent == nullptr &&
        c12.m_intrusiveHierarchyFirstChild == nullptr &&
        c12.m_intrusiveHierarchyNextSibling == nullptr);
    check_bool("erase 不销毁元素：g121 的值仍可读", g121.value == 121);
    check_bool("erase 后整棵子树不再属于森林", !forest.contains(&g121));

    forest.push_back(c12);
    check_order("被 erase 摘下的元素可重新挂入", root_values(forest), { 1, 2, 12 });
    check_size("重新挂入后 size()", forest.size(), 8);
    forest.push_back(&r2, g121);
    check_bool("被 erase 摘下的子树元素也可重新挂入", forest.contains(&g121));

    check_size("pop_back(&r1)", forest.pop_back(&r1), 1);
    check_order("pop_back 删掉最后一个直接子节点", child_values(forest, &r1), { 10, 11, 15 });
    check_size("pop_front(nullptr) 删除首根及其子树", forest.pop_front(nullptr), 4);
    check_order("pop_front(nullptr) 后根链", root_values(forest), { 2, 12 });
}

void test_sort()
{
    section("3. sort：稳定排序，只影响该父节点的直接子节点");
    widget p{ 100 };
    widget a{ 3 };
    widget b{ 1 };
    widget c{ 2 };
    widget d{ 4 };
    tree forest;
    forest.push_back(p);
    forest.push_back(&p, a);
    forest.push_back(&p, b);
    forest.push_back(&p, c);
    forest.push_back(&p, d);

    forest.sort(&p);
    check_order("sort(parent) 用元素 <", child_values(forest, &p), { 1, 2, 3, 4 });

    forest.sort(&p, [](const widget& lhs, const widget& rhs) { return lhs.value % 2 < rhs.value % 2; });
    check_order("sort(parent, cmp) 稳定：偶数在前且各自保序", child_values(forest, &p), { 2, 4, 1, 3 });

    forest.sort(&p, [](const widget& lhs, const widget& rhs) { return lhs.value > rhs.value; });
    check_order("sort(parent, cmp) 降序", child_values(forest, &p), { 4, 3, 2, 1 });

    widget l{ 2 };
    widget r{ 1 };
    widget l3{ 3 };
    widget l4{ 4 };
    widget r5{ 5 };
    widget r6{ 6 };
    tree levels;
    levels.push_back(l);
    levels.push_back(r);
    levels.push_back(&l, l3);
    levels.push_back(&l, l4);
    levels.push_back(&r, r5);
    levels.push_back(&r, r6);

    levels.sort();
    check_order("sort() 对根层排序", root_values(levels), { 1, 2 });
    check_order("sort() 对第一层排序（l）", child_values(levels, &l), { 3, 4 });
    check_order("sort() 对第一层排序（r）", child_values(levels, &r), { 5, 6 });

    levels.sort([](const widget& lhs, const widget& rhs) { return lhs.value > rhs.value; });
    check_order("sort(cmp) 对根层降序", root_values(levels), { 2, 1 });
    check_order("sort(cmp) 对第一层降序", child_values(levels, &l), { 4, 3 });
    check_order("sort(cmp) 不影响其它父节点的顺序", child_values(levels, &r), { 6, 5 });
}

void test_traversals()
{
    section("4. preorder / postorder / breadth_first");
    widget n1{ 1 };
    widget n2{ 2 };
    widget n11{ 11 };
    widget n12{ 12 };
    widget n111{ 111 };
    widget n21{ 21 };
    tree forest;
    forest.push_back(n1);
    forest.push_back(n2);
    forest.push_back(&n1, n11);
    forest.push_back(&n1, n12);
    forest.push_back(&n11, n111);
    forest.push_back(&n2, n21);

    check_order("preorder", preorder_values(forest), { 1, 11, 111, 12, 2, 21 });
    check_order("postorder", postorder_values(forest), { 111, 11, 12, 1, 21, 2 });
    check_order("breadth_first", breadth_first_values(forest), { 1, 2, 11, 12, 21, 111 });
    check_order("for_each_child 只看直接子节点", child_values(forest, &n1), { 11, 12 });

    int direct_sum = 0;
    forest.for_each_child(&n1, [&](auto& node) { direct_sum += as_widget(node).value; });
    check_int("for_each_child 求和", direct_sum, 23);

    std::vector<int> range_values;
    for (auto& child : forest.children(&n1))
        range_values.push_back(as_widget(child).value);
    check_order("children(node) range-for", range_values, { 11, 12 });
    check_size(
        "children(node) 迭代器距离",
        std::size_t(std::distance(forest.children(&n1).begin(), forest.children(&n1).end())),
        2
    );
    const tree& const_forest = forest;
    std::vector<int> const_values;
    for (const auto& child : const_forest.children(&n1))
        const_values.push_back(as_widget(child).value);
    check_order("const children(node) range-for", const_values, { 11, 12 });
}

void test_swap_compare()
{
    section("5. swap / ==");
    widget w1{ 1 };
    widget w2{ 2 };
    widget w3{ 3 };
    tree lhs;
    lhs.push_back(w1);
    tree rhs;
    rhs.push_back(w2);
    rhs.push_back(w3);
    lhs.swap(rhs);
    check_size("swap 后 lhs.size()", lhs.size(), 2);
    check_size("swap 后 rhs.size()", rhs.size(), 1);
    check_order("swap 后 lhs 根链", root_values(lhs), { 2, 3 });
    check_order("swap 后 rhs 根链", root_values(rhs), { 1 });
    check_bool("swap 后元素 hook 仍成链", w1.m_intrusiveHierarchyNextSibling == nullptr &&
        w2.m_intrusiveHierarchyNextSibling == &w3);
    using std::swap;
    swap(lhs, rhs);
    check_order("ADL swap 还原", root_values(lhs), { 1 });

    widget e1{ 1 };
    widget e2{ 2 };
    widget f1{ 1 };
    widget f2{ 2 };
    tree left;
    left.push_back(e1);
    left.push_back(&e1, e2);
    tree right;
    right.push_back(f1);
    right.push_back(&f1, f2);
    check_bool("== 比较结构与值（不同对象）", left == right);
    f2.value = 9;
    check_bool("同结构不同值 → !=", left != right);
    widget f3{ 3 };
    right.push_back(&f1, f3);
    check_bool("不同结构 → !=", left != right);
}

void test_queries()
{
    section("6. 查询接口");
    widget a{ 1 };
    widget b{ 2 };
    widget a1{ 11 };
    tree forest;
    forest.push_back(a);
    forest.push_back(b);
    forest.push_back(&a, a1);
    check_size("size()", forest.size(), 3);
    check_bool("空森林 empty()", tree{}.empty());
    check_bool("非空森林 empty() 为 false", !forest.empty());
    check_size("count_children(&a)", forest.count_children(&a), 1);
    check_size("count_children 叶子", forest.count_children(&b), 0);
    check_bool("parent(&a) == nullptr", forest.parent(&a) == nullptr);
    check_bool("parent(&a1) == &a", forest.parent(&a1) == &a);
    check_bool("is_root(&a1) 为 false", !forest.is_root(&a1));
    check_bool("contains(&a1)", forest.contains(&a1));
    check_int("front(&a)", as_widget(forest.front(&a)).value, 11);
    check_int("back(&a)", as_widget(forest.back(&a)).value, 11);
}

void test_promote_children()
{
    section("7. erase_promote / extract_children：子节点按原顺序提升");
    widget root1{ 1 };
    widget promoteRoot{ 40 };
    widget root2{ 2 };
    widget root3{ 3 };
    widget midLeft{ 10 };
    widget mid{ 20 };
    widget midRight{ 30 };
    widget leaf1{ 201 };
    widget leaf2{ 202 };
    widget leaf3{ 203 };
    widget promoteChild1{ 401 };
    widget promoteChild2{ 402 };
    tree forest;
    forest.push_back(root1);
    forest.push_back(promoteRoot);
    forest.push_back(root2);
    forest.push_back(root3);
    forest.push_back(&root1, midLeft);
    forest.push_back(&root1, mid);
    forest.push_back(&root1, midRight);
    forest.push_back(&mid, leaf1);
    forest.push_back(&mid, leaf2);
    forest.push_back(&mid, leaf3);
    forest.push_back(&promoteRoot, promoteChild1);
    forest.push_back(&promoteRoot, promoteChild2);

    auto* parent = forest.erase_promote(&mid);
    check_bool(
        "erase_promote 中间节点：左兄弟 + 子序列 + 右兄弟",
        parent == &root1 && mid.value == 20 &&
        mid.m_intrusiveHierarchyParent == nullptr && mid.m_intrusiveHierarchyNextSibling == nullptr &&
        forest.parent(&leaf2) == &root1 &&
        child_values(forest, &root1) == std::vector<int>{ 10, 201, 202, 203, 30 }
    );
    check_size("erase_promote 只摘除 n 一个节点", forest.size(), 11);

    auto* root_parent = forest.erase_promote(&promoteRoot);
    check_bool(
        "erase_promote 根节点：子节点按原顺序成为新根",
        root_parent == nullptr &&
        root_values(forest) == std::vector<int>{ 1, 401, 402, 2, 3 }
    );

    widget wrapper{ 50 };
    widget wrapperChild1{ 501 };
    widget wrapperChild2{ 502 };
    forest.insert(&midRight, &root1, wrapper);
    forest.push_back(&wrapper, wrapperChild1);
    forest.push_back(&wrapper, wrapperChild2);
    auto* kept = forest.extract_children(wrapper);
    check_bool(
        "extract_children 保序且 n 留在原位置并变成叶子",
        kept == &wrapper && forest.parent(&wrapper) == &root1 &&
        forest.count_children(&wrapper) == 0 &&
        child_values(forest, &root1) == std::vector<int>{ 10, 201, 202, 203, 50, 501, 502, 30 }
    );
    check_size("extract_children 不改变 size()", forest.size(), 13);
}

void test_constexpr_cases()
{
    section("8. constexpr 用例");
    check_bool("constexpr_intrusive_ops() 返回 true", constexpr_intrusive_ops());
}

void test_contract()
{
    section("9. 契约：无分配 / 无构造析构、元素寿命、hook 平凡");
    check_bool("容器析构为平凡（不做任何事）", std::is_trivially_destructible_v<tree>);
    check_bool(
        "容器不拷贝 / 不移动元素",
        !std::is_copy_constructible_v<tree> && !std::is_move_constructible_v<tree>
    );
    check_bool("没有 emplace_back", !has_emplace_back<tree>);
    check_bool("hook 无虚析构（可平凡继承）", std::is_trivially_destructible_v<utl::intrusive_hierarchy_node_t>);
    check_bool(
        "size / empty / count_children / parent / is_root / contains 为 noexcept",
        noexcept(std::declval<tree&>().size()) &&
        noexcept(std::declval<tree&>().empty()) &&
        noexcept(std::declval<tree&>().count_children(std::declval<tree::node_type*>())) &&
        noexcept(std::declval<tree&>().parent(std::declval<tree::node_type*>())) &&
        noexcept(std::declval<tree&>().is_root(std::declval<tree::node_type*>())) &&
        noexcept(std::declval<tree&>().contains(std::declval<tree::node_type*>()))
    );
    check_bool(
        "clear / swap / push_back / push_front 为 noexcept",
        noexcept(std::declval<tree&>().clear()) &&
        noexcept(std::declval<tree&>().swap(std::declval<tree&>())) &&
        noexcept(std::declval<tree&>().push_back(std::declval<widget&>())) &&
        noexcept(std::declval<tree&>().push_front(std::declval<widget&>()))
    );
    check_bool("child_iterator 满足 std::forward_iterator", std::forward_iterator<tree::child_iterator>);
    check_bool("const_child_iterator 满足 std::forward_iterator", std::forward_iterator<tree::const_child_iterator>);
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_22_intrusive_hierarchy: 侵入式 hook、森林语义与 constexpr 支持 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf("  sizeof(intrusive_hierarchy<widget>) = %zu, sizeof(widget) = %zu\n", sizeof(tree), sizeof(widget));

    test_forest_and_insertion_order();
    test_push_insert_extract_erase();
    test_sort();
    test_traversals();
    test_swap_compare();
    test_queries();
    test_promote_children();
    test_constexpr_cases();
    test_contract();

    printf(
        "\n  契约提示：元素必须比容器活得久，且销毁前必须先从容器摘除；erase 只摘链、不销毁元素。\n"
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
