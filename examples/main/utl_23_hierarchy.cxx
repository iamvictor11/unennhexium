// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_23_hierarchy —— 检验 kawaii::utl::hierarchy 的动态节点、深拷贝/移动语义与森林遍历
//
//   1. 多根森林：没有唯一根，根链顺序 = 插入顺序
//   2. 子节点顺序 = 插入顺序：emplace_back / push_back / push_front / insert
//   3. sort(parent, cmp) / sort(parent) / sort()：稳定排序
//   4. 三种遍历：preorder / postorder / breadth_first
//   5. children(node) 轻量 range 与 for_each_child
//   6. extract 保留子树、erase 销毁整棵子树、pop_front / pop_back
//   7. 查询：size / empty / count_children / parent / is_root / contains / front / back
//   8. 深拷贝 / noexcept 移动 / swap / ==
//   9. erase_promote / extract_children：子节点按原顺序提升到父节点
//  10. constexpr 用例（受 std::allocator 的 constexpr 支持约束）
//  11. 契约装饰：动态分配、noexcept 面、迭代器类别

#include "kua.hxx"
#include kawaii_etc_ansi
#include kawaii_utl_hierarchy
#include <cstddef>
#include <cstdio>
#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

using tree = utl::hierarchy<int>;

namespace
{
template <typename Node>
int value_of(const Node& node)
{
    return int(node.value);
}

template <typename Tree>
std::vector<int> root_values(const Tree& forest)
{
    std::vector<int> result;
    for (const auto* root = forest.first_root(); root != nullptr; root = root->nextSibling)
        result.push_back(value_of(*root));
    return result;
}

template <typename Tree>
std::vector<int> child_values(const Tree& forest, const typename Tree::node_type* node)
{
    std::vector<int> result;
    for (const auto& child : forest.children(node))
        result.push_back(value_of(child));
    return result;
}

template <typename Tree>
std::vector<int> preorder_values(const Tree& forest)
{
    std::vector<int> result;
    forest.for_each_preorder([&](const auto& node) { result.push_back(value_of(node)); });
    return result;
}

template <typename Tree>
std::vector<int> postorder_values(const Tree& forest)
{
    std::vector<int> result;
    forest.for_each_postorder([&](const auto& node) { result.push_back(value_of(node)); });
    return result;
}

template <typename Tree>
std::vector<int> breadth_first_values(const Tree& forest)
{
    std::vector<int> result;
    forest.for_each_breadth_first([&](const auto& node) { result.push_back(value_of(node)); });
    return result;
}

constexpr bool constexpr_dynamic_ops()
{
    utl::hierarchy<int> forest;
    auto& a = forest.emplace_back(nullptr, 1);
    auto& b = forest.emplace_back(nullptr, 5);
    auto& a1 = forest.emplace_back(&a, 4);
    forest.emplace_back(&a, 2);
    forest.emplace_back(&b, 3);
    if (forest.size() != 5 || forest.empty())
        return false;
    if (!forest.is_root(&a) || forest.is_root(&a1) || forest.parent(&a1) != &a)
        return false;
    if (forest.count_children(&a) != 2 || forest.count_children(&b) != 1)
        return false;
    forest.sort(&a);
    if (forest.front(&a).value != 2 || forest.back(&a).value != 4)
        return false;
    forest.sort();
    if (forest.first_root() != &a || forest.last_root() != &b)
        return false;
    auto& lifted = forest.extract(forest.front(&a));
    if (!forest.is_root(&lifted) || forest.erase(lifted) != 1 || forest.size() != 4)
        return false;
    int sum = 0;
    forest.for_each_breadth_first([&](auto& node) { sum += node.value; });
    if (sum != 13)
        return false;
    utl::hierarchy<int> copy{ forest };
    if (!(copy == forest) || copy.size() != 4)
        return false;
    forest.clear();
    return forest.empty() && copy.size() == 4;
}

#if defined(__cpp_lib_constexpr_dynamic_alloc) && __cpp_lib_constexpr_dynamic_alloc >= 201907L
static_assert(constexpr_dynamic_ops());
#endif
static_assert(std::forward_iterator<tree::child_iterator>);
static_assert(std::forward_iterator<tree::const_child_iterator>);
static_assert(std::is_nothrow_move_constructible_v<tree>);
static_assert(std::is_nothrow_move_assignable_v<tree>);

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
    tree forest;
    auto& root1 = forest.emplace_back(nullptr, 1);
    auto& root2 = forest.emplace_back(nullptr, 2);
    auto& r11 = forest.emplace_back(&root1, 11);
    auto& r12 = forest.emplace_back(&root1, 12);
    auto& r21 = forest.emplace_back(&root2, 21);
    check_size("size() 节点总数", forest.size(), 5);
    check_bool("empty() 为 false", !forest.empty());
    check_bool("无唯一根：两个根", forest.first_root() == &root1 && root1.nextSibling == &root2);
    check_order("根链顺序 = 插入顺序", root_values(forest), { 1, 2 });
    check_order("root1 子节点顺序 = 插入顺序", child_values(forest, &root1), { 11, 12 });
    check_order("root2 子节点顺序", child_values(forest, &root2), { 21 });
    check_bool("is_root 只在根上为真", forest.is_root(&root1) && !forest.is_root(&r11));
    check_bool("parent(root1) == nullptr", forest.parent(&root1) == nullptr);
    check_bool("parent(r11) == root1", forest.parent(&r11) == &root1);
    check_size("count_children(root1)", forest.count_children(&root1), 2);
    check_int("front(root1) 是首个子节点", value_of(forest.front(&root1)), 11);
    check_int("back(root1) 是末个子节点", value_of(forest.back(&root1)), 12);
    check_bool("contains 命中 / nullptr 不命中", forest.contains(&r21) && !forest.contains(nullptr));
    (void)r12;
}

void test_push_insert_extract_erase()
{
    section("2. push_back / push_front / insert / extract / erase / pop");
    tree forest;
    auto& root1 = forest.emplace_back(nullptr, 1);
    auto& root2 = forest.emplace_back(nullptr, 2);
    auto& r11 = forest.emplace_back(&root1, 11);
    auto& r12 = forest.emplace_back(&root1, 12);
    forest.emplace_back(&root2, 21);

    auto& r10 = forest.emplace_back(nullptr, 10);
    forest.push_front(&root1, r10);
    check_order("push_front 插到最前", child_values(forest, &root1), { 10, 11, 12 });

    auto& r13 = forest.emplace_back(nullptr, 13);
    forest.push_back(&root1, r13);
    check_order("push_back 追加到末尾", child_values(forest, &root1), { 10, 11, 12, 13 });

    auto& r15 = forest.emplace_back(nullptr, 15);
    forest.insert(&r12, &root1, r15);
    check_order("insert(pos, parent, child&) 插到兄弟之前", child_values(forest, &root1), { 10, 11, 15, 12, 13 });

    forest.insert(&r11, &root1, 14);
    check_order("insert(pos, parent, args...) 就地建节点", child_values(forest, &root1), { 10, 14, 11, 15, 12, 13 });

    auto& leaf = forest.emplace_back(&r12, 121);
    auto& lifted = forest.extract(r12);
    check_bool("extract 后节点成为根", forest.is_root(&lifted));
    check_size("extract 保留下挂子树", forest.count_children(&lifted), 1);
    check_bool("extract 后子树仍在森林里", forest.contains(&leaf));
    check_order("extract 把子树追加到根链尾", root_values(forest), { 1, 2, 12 });
    check_size("extract 不改变 size()", forest.size(), 10);

    check_size("erase 返回销毁的节点数", forest.erase(lifted), 2);
    check_size("erase 后 size() 减少", forest.size(), 8);
    check_bool("erase 后整棵子树消失", !forest.contains(&leaf));
    check_order("erase 后只剩两个根", root_values(forest), { 1, 2 });

    check_size("pop_back(parent)", forest.pop_back(&root1), 1);
    check_order("pop_back 删掉最后一个直接子节点", child_values(forest, &root1), { 10, 14, 11, 15 });
    check_size("pop_front(&root2)", forest.pop_front(&root2), 1);
    check_size("root2 已空", forest.count_children(&root2), 0);
    check_bool("root2 仍是根", forest.is_root(&root2));
}

void test_sort()
{
    section("3. sort：稳定排序，只影响该父节点的直接子节点");
    tree forest;
    auto& parent = forest.emplace_back(nullptr, 100);
    forest.emplace_back(&parent, 3);
    forest.emplace_back(&parent, 1);
    forest.emplace_back(&parent, 2);
    forest.emplace_back(&parent, 4);

    forest.sort(&parent);
    check_order("sort(parent) 用元素 <", child_values(forest, &parent), { 1, 2, 3, 4 });

    forest.sort(&parent, [](int lhs, int rhs) { return lhs % 2 < rhs % 2; });
    check_order("sort(parent, cmp) 稳定：偶数在前且各自保序", child_values(forest, &parent), { 2, 4, 1, 3 });

    forest.sort(&parent, [](int lhs, int rhs) { return lhs > rhs; });
    check_order("sort(parent, cmp) 降序", child_values(forest, &parent), { 4, 3, 2, 1 });

    tree levels;
    auto& left = levels.emplace_back(nullptr, 2);
    auto& right = levels.emplace_back(nullptr, 1);
    levels.emplace_back(&left, 4);
    levels.emplace_back(&left, 3);
    levels.emplace_back(&right, 6);
    levels.emplace_back(&right, 5);

    levels.sort();
    check_order("sort() 对根层排序", root_values(levels), { 1, 2 });
    check_order("sort() 对第一层排序（left）", child_values(levels, &left), { 3, 4 });
    check_order("sort() 对第一层排序（right）", child_values(levels, &right), { 5, 6 });

    levels.sort([](int lhs, int rhs) { return lhs > rhs; });
    check_order("sort(cmp) 对根层降序", root_values(levels), { 2, 1 });
    check_order("sort(cmp) 对第一层降序", child_values(levels, &left), { 4, 3 });
    check_order("sort(cmp) 不影响其它父节点的顺序", child_values(levels, &right), { 6, 5 });
}

void test_traversals()
{
    section("4. preorder / postorder / breadth_first");
    tree forest;
    auto& n1 = forest.emplace_back(nullptr, 1);
    auto& n2 = forest.emplace_back(nullptr, 2);
    auto& n11 = forest.emplace_back(&n1, 11);
    auto& n12 = forest.emplace_back(&n1, 12);
    forest.emplace_back(&n11, 111);
    forest.emplace_back(&n2, 21);

    check_order("preorder", preorder_values(forest), { 1, 11, 111, 12, 2, 21 });
    check_order("postorder", postorder_values(forest), { 111, 11, 12, 1, 21, 2 });
    check_order("breadth_first", breadth_first_values(forest), { 1, 2, 11, 12, 21, 111 });
    check_order("for_each_child 只看直接子节点", child_values(forest, &n1), { 11, 12 });

    int direct_sum = 0;
    forest.for_each_child(&n1, [&](auto& node) { direct_sum += value_of(node); });
    check_int("for_each_child 求和", direct_sum, 23);

    std::vector<int> range_values;
    for (auto& child : forest.children(&n1))
        range_values.push_back(value_of(child));
    check_order("children(node) range-for", range_values, { 11, 12 });
    check_size(
        "children(node) 迭代器距离",
        std::size_t(std::distance(forest.children(&n1).begin(), forest.children(&n1).end())),
        2
    );
    const tree& const_forest = forest;
    std::vector<int> const_values;
    for (const auto& child : const_forest.children(&n1))
        const_values.push_back(value_of(child));
    check_order("const children(node) range-for", const_values, { 11, 12 });
    (void)n12;
}

void test_copy_move_swap_compare()
{
    section("5. 深拷贝 / noexcept 移动 / swap / ==");
    tree source;
    auto& root = source.emplace_back(nullptr, 1);
    source.emplace_back(&root, 2);
    source.emplace_back(&root, 3);

    tree copy{ source };
    check_bool("拷贝构造：结构 + 值相等", copy == source);
    check_bool("深拷贝：首节点地址不同", copy.first_root() != source.first_root());
    copy.emplace_back(copy.first_root(), 4);
    check_size("修改副本不影响原树", source.size(), 3);
    check_size("副本独立增长", copy.size(), 4);

    tree moved{ std::move(copy) };
    check_bool("移动构造后源为空", copy.empty());
    check_size("移动构造后目标 size()", moved.size(), 4);
    check_bool("移动构造为 noexcept", std::is_nothrow_move_constructible_v<tree>);

    tree assigned;
    assigned = std::move(moved);
    check_size("移动赋值后 size()", assigned.size(), 4);
    check_bool("移动赋值后源为空", moved.empty());
    check_bool("移动赋值为 noexcept", std::is_nothrow_move_assignable_v<tree>);

    tree lhs;
    lhs.emplace_back(nullptr, 7);
    tree rhs;
    rhs.emplace_back(nullptr, 8);
    rhs.emplace_back(nullptr, 9);
    lhs.swap(rhs);
    check_size("swap 后 lhs.size()", lhs.size(), 2);
    check_size("swap 后 rhs.size()", rhs.size(), 1);
    check_order("swap 后 lhs 根链", root_values(lhs), { 8, 9 });
    check_order("swap 后 rhs 根链", root_values(rhs), { 7 });
    check_bool("swap 为 noexcept", noexcept(std::declval<tree&>().swap(std::declval<tree&>())));
    using std::swap;
    swap(lhs, rhs);
    check_order("ADL swap 还原", root_values(lhs), { 7 });

    tree equal_left;
    auto& el = equal_left.emplace_back(nullptr, 1);
    equal_left.emplace_back(&el, 2);
    tree equal_right{ equal_left };
    check_bool("== 结构 + 值相等", equal_left == equal_right);
    equal_right.first_root()->value = 9;
    check_bool("同结构不同值 → !=", equal_left != equal_right);
    equal_left.emplace_back(equal_left.first_root(), 3);
    check_bool("不同结构 → !=", equal_left != equal_right);
}

void test_queries()
{
    section("6. 查询接口");
    tree forest;
    auto& a = forest.emplace_back(nullptr, 1);
    auto& b = forest.emplace_back(nullptr, 2);
    forest.emplace_back(&a, 11);
    check_size("size()", forest.size(), 3);
    check_bool("空森林 empty()", tree{}.empty());
    check_bool("非空森林 empty() 为 false", !forest.empty());
    check_size("count_children(&a)", forest.count_children(&a), 1);
    check_size("count_children 叶子", forest.count_children(&b), 0);
    check_bool("parent(&a) == nullptr", forest.parent(&a) == nullptr);
    check_bool("parent(&a1) == &a", forest.parent(&forest.front(&a)) == &a);
    check_bool("is_root(&a) 为 true", forest.is_root(&a));
    check_bool("is_root(&a1) 为 false", !forest.is_root(&forest.front(&a)));
    check_bool("contains(&a1)", forest.contains(&forest.front(&a)));
    check_int("front(&a)", value_of(forest.front(&a)), 11);
    check_int("back(&a)", value_of(forest.back(&a)), 11);
}

void test_promote_children()
{
    section("7. erase_promote / extract_children：子节点按原顺序提升");
    tree forest;
    auto& root1 = forest.emplace_back(nullptr, 1);
    auto& promoteRoot = forest.emplace_back(nullptr, 40);
    auto& root2 = forest.emplace_back(nullptr, 2);
    auto& root3 = forest.emplace_back(nullptr, 3);
    forest.emplace_back(&root1, 10);
    auto& mid = forest.emplace_back(&root1, 20);
    auto& right = forest.emplace_back(&root1, 30);
    forest.emplace_back(&mid, 201);
    forest.emplace_back(&mid, 202);
    forest.emplace_back(&mid, 203);
    forest.emplace_back(&promoteRoot, 401);
    forest.emplace_back(&promoteRoot, 402);

    auto* parent = forest.erase_promote(mid);
    check_bool(
        "erase_promote 中间节点：左兄弟 + 子序列 + 右兄弟",
        parent == &root1 &&
        child_values(forest, &root1) == std::vector<int>{ 10, 201, 202, 203, 30 }
    );
    check_size("erase_promote 只销毁 n 一个节点", forest.size(), 11);

    auto* root_parent = forest.erase_promote(&promoteRoot);
    check_bool(
        "erase_promote 根节点：子节点按原顺序成为新根",
        root_parent == nullptr &&
        root_values(forest) == std::vector<int>{ 1, 401, 402, 2, 3 }
    );

    auto& wrapper = forest.emplace_back(nullptr, 50);
    forest.insert(&right, &root1, wrapper);
    forest.emplace_back(&wrapper, 501);
    forest.emplace_back(&wrapper, 502);
    auto* kept = forest.extract_children(wrapper);
    check_bool(
        "extract_children 保序且 n 留在原位置并变成叶子",
        kept == &wrapper && forest.parent(&wrapper) == &root1 &&
        forest.count_children(&wrapper) == 0 &&
        child_values(forest, &root1) == std::vector<int>{ 10, 201, 202, 203, 50, 501, 502, 30 }
    );
    check_size("extract_children 不改变 size()", forest.size(), 13);
    (void)root2;
    (void)root3;
}

void test_constexpr_cases()
{
    section("8. constexpr 用例（受 std::allocator 支持约束）");
    check_bool("constexpr_dynamic_ops() 返回 true", constexpr_dynamic_ops());
    check_bool(
        "std::allocator 的 constexpr 动态分配可用",
#if defined(__cpp_lib_constexpr_dynamic_alloc) && __cpp_lib_constexpr_dynamic_alloc >= 201907L
        true
#else
        false
#endif
    );
}

void test_contract()
{
    section("9. 契约装饰：动态分配 / noexcept 面 / 迭代器类别");
    check_bool("容器只保存根链与 size（不内联节点池）", sizeof(tree) <= 4 * sizeof(void*));
    check_bool("析构非平凡（需要释放节点）", !std::is_trivially_destructible_v<tree>);
    check_bool("移动构造 / 移动赋值为 noexcept", std::is_nothrow_move_constructible_v<tree> && std::is_nothrow_move_assignable_v<tree>);
    check_bool("拷贝构造存在（深拷贝）", std::is_copy_constructible_v<tree>);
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
        "front / back / clear / swap 为 noexcept",
        noexcept(std::declval<tree&>().front(std::declval<tree::node_type*>())) &&
        noexcept(std::declval<tree&>().back(std::declval<tree::node_type*>())) &&
        noexcept(std::declval<tree&>().clear()) &&
        noexcept(std::declval<tree&>().swap(std::declval<tree&>()))
    );
    check_bool("child_iterator 满足 std::forward_iterator", std::forward_iterator<tree::child_iterator>);
    check_bool("const_child_iterator 满足 std::forward_iterator", std::forward_iterator<tree::const_child_iterator>);
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_23_hierarchy: 动态节点、深拷贝/移动语义与森林遍历 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf("  sizeof(hierarchy<int>) = %zu\n", sizeof(tree));

    test_forest_and_insertion_order();
    test_push_insert_extract_erase();
    test_sort();
    test_traversals();
    test_copy_move_swap_compare();
    test_queries();
    test_promote_children();
    test_constexpr_cases();
    test_contract();

    printf(
        "\n  契约提示：遍历期间修改结构属于 UB；sort 为稳定排序且只重排该父节点的直接子节点。\n"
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
