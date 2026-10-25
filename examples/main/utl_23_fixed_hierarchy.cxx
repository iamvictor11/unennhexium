// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_23_fixed_hierarchy —— 检验 kawaii::utl::fixed_hierarchy 的内联槽位、句柄与可选 key path
//
//   1. 定长容量（Capacity 个可用节点，0 号是不可见哨兵）与句柄随机访问
//   2. generation 失效与固定槽位复用
//   3. 森林：根链 / 子节点顺序 = 插入顺序；push_front / push_back / insert
//   4. sort(parent[, cmp]) / sort([cmp])：稳定排序
//   5. 三种遍历：preorder / postorder / breadth_first，回调参数为 (handle, value)
//   6. erase / erase_promote / extract / extract_children 与 children(range)
//   7. 拷贝 / noexcept 移动 / swap / ==；swap 与移动保留句柄
//   8. fixed_hierarchy<int, N, keyed>：find 从根 / 相对父路径 / set_name / name
//   9. constexpr 用例：槽位内联，无需动态分配，直接 static_assert
//  10. 契约：容量满时插入 = assert + UB；非 keyed 无 key path；迭代器与 noexcept 面

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_fixed_hierarchy.hxx"
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <iterator>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

using tree = utl::fixed_hierarchy<int, 8>;
using medium_tree = utl::fixed_hierarchy<int, 16>;
using keyed_tree = utl::fixed_hierarchy<int, 16, utl::keyed>;
using handle = utl::hierarchy_node_handle;

static_assert(sizeof(tree) >= 8 * 6 * sizeof(std::uint32_t));
static_assert(sizeof(tree) > sizeof(utl::fixed_hierarchy<int, 4>));
static_assert(std::forward_iterator<tree::child_iterator>);
static_assert(std::is_nothrow_move_constructible_v<tree>);
static_assert(std::is_nothrow_move_assignable_v<tree>);

namespace
{
// MARK: helpers
template <typename Tree>
std::vector<int> root_values(const Tree& forest)
{
    std::vector<int> result;
    for (handle node_handle : forest.roots())
        result.push_back(forest.get(node_handle));
    return result;
}

template <typename Tree>
std::vector<int> child_values(const Tree& forest, handle parent_handle)
{
    std::vector<int> result;
    for (handle node_handle : forest.children(parent_handle))
        result.push_back(forest.get(node_handle));
    return result;
}

template <typename Tree>
std::vector<int> preorder_values(const Tree& forest)
{
    std::vector<int> result;
    forest.for_each_preorder([&](handle, const int& value) {
        result.push_back(value);
    });
    return result;
}

template <typename Tree>
std::vector<int> postorder_values(const Tree& forest)
{
    std::vector<int> result;
    forest.for_each_postorder([&](handle, const int& value) {
        result.push_back(value);
    });
    return result;
}

template <typename Tree>
std::vector<int> breadth_first_values(const Tree& forest)
{
    std::vector<int> result;
    forest.for_each_breadth_first([&](handle, const int& value) {
        result.push_back(value);
    });
    return result;
}

// MARK: constexpr
constexpr bool constexpr_fixed_hierarchy_ops()
{
    tree forest;
    if (forest.capacity() != 8 || forest.max_size() != 8 || !forest.empty())
        return false;
    const handle a = forest.emplace_back({}, 1);
    const handle b = forest.emplace_back({}, 5);
    const handle a1 = forest.emplace_back(a, 4);
    forest.emplace_back(a, 2);
    const handle b1 = forest.emplace_back(b, 3);
    if (forest.size() != 5)
        return false;
    if (!forest.is_root(a) || forest.is_root(a1) || forest.parent(a1) != a)
        return false;
    if (forest.count_children(a) != 2 || forest.count_children(b) != 1)
        return false;
    forest.sort(a);
    if (forest.get(*forest.children(a).begin()) != 2)
        return false;
    forest.sort();
    if (forest.get(*forest.roots().begin()) != 1)
        return false;
    const handle lifted = forest.extract(a1);
    if (!forest.is_root(lifted) || forest.size() != 5)
        return false;
    if (forest.erase(lifted) != 1 || forest.size() != 4)
        return false;
    tree copy{ forest };
    if (!(copy == forest) || copy.size() != 4 || copy.capacity() != 8)
        return false;
    int sum = 0;
    forest.for_each_breadth_first([&](handle, int& value) {
        sum += value;
    });
    if (sum != 11)
        return false;
    const handle promoted = forest.erase_promote(b);
    if (promoted.index != 0 || !forest.is_root(b1) || forest.contains(b) || forest.size() != 3)
        return false;
    if (!(forest.extract_children(b1) == b1) || forest.size() != 3)
        return false;
    forest.clear();
    return forest.empty() && copy.size() == 4;
}

static_assert(constexpr_fixed_hierarchy_ops());

// MARK: concepts
template <typename Tree>
concept has_key_path = requires (Tree& forest) {
    forest.find("a");
};

template <typename Tree>
concept has_relative_key_path = requires (Tree& forest, handle node_handle) {
    forest.find(node_handle, "a");
};

template <typename Tree>
concept has_node_name = requires (Tree& forest, handle node_handle) {
    forest.set_name(node_handle, "a");
    { forest.name(node_handle) } -> std::same_as<std::string_view>;
};

static_assert(has_key_path<keyed_tree>);
static_assert(has_relative_key_path<keyed_tree>);
static_assert(has_node_name<keyed_tree>);
static_assert(!has_key_path<tree>);
static_assert(!has_relative_key_path<tree>);
static_assert(!has_node_name<tree>);

// MARK: checkers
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

// MARK: test_capacity_and_handles
void test_capacity_and_handles()
{
    section("1. 定长容量 + 句柄随机访问");
    tree forest;
    check_size("capacity() == max_size() == Capacity", forest.capacity(), 8);
    check_size("max_size()", forest.max_size(), 8);
    check_size("初始 size()", forest.size(), 0);
    const handle root = forest.emplace_back({}, 1);
    const handle child = forest.emplace_back(root, 2);
    const handle grandchild = forest.emplace_back(child, 3);

    check_bool("根句柄有效且 index != 0", root.index != 0 && forest.contains(root));
    check_int("get(root) 随机访问", forest.get(root), 1);
    check_int("get(grandchild)", forest.get(grandchild), 3);
    check_bool("is_root(root) / parent(grandchild) == child", forest.is_root(root) && forest.parent(grandchild) == child);
    check_size("size()", forest.size(), 3);
    check_bool(
        "sizeof(fixed_hierarchy<int, 8>) 体现内联槽位",
        sizeof(tree) >= 8 * 6 * sizeof(std::uint32_t)
    );
}

// MARK: test_generation
void test_generation()
{
    section("2. generation 失效 + 固定槽位复用");
    tree forest;
    const handle root = forest.emplace_back({}, 1);
    const handle child = forest.emplace_back(root, 2);
    const handle grandchild = forest.emplace_back(child, 3);

    const std::uint32_t old_index = child.index;
    const std::uint32_t old_generation = child.generation;
    check_size("erase(child) 返回子树节点数", forest.erase(child), 2);
    check_bool("旧句柄 contains == false", !forest.contains(child));
    check_bool("旧句柄自身字段不变", child.index == old_index && child.generation == old_generation);

    const handle replacement = forest.emplace_back(root, 20);
    check_bool("空出的槽位可被复用", forest.contains(replacement));
    check_bool("复用槽位 = child 的槽位", replacement.index == old_index);
    check_bool("复用后代数 +1，旧句柄仍失效", replacement.generation == old_generation + 1 && !forest.contains(child));
}

// MARK: test_insertion_order
void test_insertion_order()
{
    section("3. 森林 + 插入顺序");
    medium_tree forest;
    const handle a = forest.emplace_back({}, 1);
    const handle b = forest.emplace_back({}, 2);
    const handle a1 = forest.emplace_back(a, 11);
    const handle a2 = forest.emplace_back(a, 12);
    const handle b1 = forest.emplace_back(b, 21);

    check_size("size() 节点总数", forest.size(), 5);
    check_order("根链顺序 = 插入顺序", root_values(forest), { 1, 2 });
    check_order("a 的子节点顺序 = 插入顺序", child_values(forest, a), { 11, 12 });
    check_order("b 的子节点顺序", child_values(forest, b), { 21 });
    check_bool("is_root 只在根上为真", forest.is_root(a) && !forest.is_root(a1));
    check_bool("parent(a1) == a", forest.parent(a1) == a);
    check_size("count_children(a)", forest.count_children(a), 2);

    forest.push_front(a, 10);
    check_order("push_front 插到最前", child_values(forest, a), { 10, 11, 12 });
    forest.push_back(a, 13);
    check_order("push_back 追加到末尾", child_values(forest, a), { 10, 11, 12, 13 });
    forest.insert(a2, a, 15);
    check_order("insert(pos_handle, a, value) 插到 a2 之前", child_values(forest, a), { 10, 11, 15, 12, 13 });
    forest.push_front({}, 0);
    check_order("push_front({}, value) 插到根链最前", root_values(forest), { 0, 1, 2 });
    forest.emplace_back({}, 3);
    check_order("emplace_back({}, value) 追加到根链末尾", root_values(forest), { 0, 1, 2, 3 });

    (void)a1;
    (void)b1;
}

// MARK: test_sort
void test_sort()
{
    section("4. sort：稳定排序，只影响该父节点的直接子节点");
    medium_tree forest;
    const handle parent = forest.emplace_back({}, 100);
    forest.emplace_back(parent, 3);
    forest.emplace_back(parent, 1);
    forest.emplace_back(parent, 2);
    forest.emplace_back(parent, 4);

    forest.sort(parent);
    check_order("sort(parent) 默认 less", child_values(forest, parent), { 1, 2, 3, 4 });
    forest.sort(parent, [](int lhs, int rhs) { return lhs % 2 < rhs % 2; });
    check_order("sort(parent, lambda) 稳定：偶数在前且各自保序", child_values(forest, parent), { 2, 4, 1, 3 });
    forest.sort(parent, [](int lhs, int rhs) { return lhs > rhs; });
    check_order("sort(parent, lambda) 降序", child_values(forest, parent), { 4, 3, 2, 1 });

    medium_tree levels;
    const handle left = levels.emplace_back({}, 2);
    const handle right = levels.emplace_back({}, 1);
    levels.emplace_back(left, 4);
    levels.emplace_back(left, 3);
    levels.emplace_back(right, 6);
    levels.emplace_back(right, 5);

    levels.sort();
    check_order("sort() 根层", root_values(levels), { 1, 2 });
    check_order("sort() 左父节点的子层", child_values(levels, left), { 3, 4 });
    check_order("sort() 右父节点的子层", child_values(levels, right), { 5, 6 });

    levels.sort([](int lhs, int rhs) { return lhs > rhs; });
    check_order("sort(cmp) 根层降序", root_values(levels), { 2, 1 });
    check_order("sort(cmp) 左层降序", child_values(levels, left), { 4, 3 });
    check_order("sort(cmp) 右层降序", child_values(levels, right), { 6, 5 });
}

// MARK: test_traversals
void test_traversals()
{
    section("5. preorder / postorder / breadth_first（回调 = 句柄 + 值）");
    medium_tree forest;
    const handle n1 = forest.emplace_back({}, 1);
    const handle n2 = forest.emplace_back({}, 2);
    const handle n11 = forest.emplace_back(n1, 11);
    forest.emplace_back(n1, 12);
    forest.emplace_back(n11, 111);
    forest.emplace_back(n2, 21);

    check_order("preorder", preorder_values(forest), { 1, 11, 111, 12, 2, 21 });
    check_order("postorder", postorder_values(forest), { 111, 11, 12, 1, 21, 2 });
    check_order("breadth_first", breadth_first_values(forest), { 1, 2, 11, 12, 21, 111 });
    check_order("children(n1) 只看直接子节点", child_values(forest, n1), { 11, 12 });

    int sum = 0;
    forest.for_each_preorder([&](handle node_handle, int& value) {
        if (!forest.contains(node_handle) || forest.get(node_handle) != value)
            sum = -1000;
        sum += value;
    });
    check_int("回调中的句柄仍有效且 get 与值一致", sum, 158);

    const medium_tree& const_forest = forest;
    std::vector<int> const_values;
    const_forest.for_each_breadth_first([&](handle, const int& value) {
        const_values.push_back(value);
    });
    check_order("const for_each_breadth_first", const_values, { 1, 2, 11, 12, 21, 111 });

    check_size(
        "roots() 迭代器距离",
        std::size_t(std::distance(forest.roots().begin(), forest.roots().end())),
        2
    );
    check_size(
        "children(n1) 迭代器距离",
        std::size_t(std::distance(forest.children(n1).begin(), forest.children(n1).end())),
        2
    );
}

// MARK: test_erase_extract_promote
void test_erase_extract_promote()
{
    section("6. erase / erase_promote / extract / extract_children");
    medium_tree forest;
    const handle root1 = forest.emplace_back({}, 1);
    const handle promote_root = forest.emplace_back({}, 40);
    const handle root2 = forest.emplace_back({}, 2);
    const handle root3 = forest.emplace_back({}, 3);
    forest.emplace_back(root1, 10);
    const handle mid = forest.emplace_back(root1, 20);
    const handle right = forest.emplace_back(root1, 30);
    forest.emplace_back(mid, 201);
    forest.emplace_back(mid, 202);
    forest.emplace_back(mid, 203);
    forest.emplace_back(promote_root, 401);
    forest.emplace_back(promote_root, 402);

    check_size("初始 size()", forest.size(), 12);
    const handle parent_after_promote = forest.erase_promote(mid);
    check_bool("erase_promote 返回父句柄", parent_after_promote == root1);
    check_order("子节点按原顺序占据 mid 的位置", child_values(forest, root1), { 10, 201, 202, 203, 30 });
    check_size("erase_promote 只删一个节点", forest.size(), 11);

    const handle root_parent = forest.erase_promote(promote_root);
    check_bool("根 erase_promote 返回无效句柄", root_parent.index == 0);
    check_order("根的子节点成为新根", root_values(forest), { 1, 401, 402, 2, 3 });
    check_size("根 erase_promote 后 size()", forest.size(), 10);

    const handle lifted = forest.extract(right);
    check_bool("extract 后节点成为根", forest.is_root(lifted));
    check_order("extract 追加到根链末尾", root_values(forest), { 1, 401, 402, 2, 3, 30 });
    check_size("extract 不改变 size()", forest.size(), 10);

    const handle doomed = forest.emplace_back(root1, 99);
    const handle doomed_child = forest.emplace_back(doomed, 999);
    check_size("erase(doomed) 返回 2", forest.erase(doomed), 2);
    check_size("erase 后 size()", forest.size(), 10);
    check_bool("doomed 子树全部失效", !forest.contains(doomed) && !forest.contains(doomed_child));

    const handle anchor = forest.emplace_back(root1, 25);
    const handle wrapper = forest.emplace_back(root1, 50);
    forest.emplace_back(wrapper, 501);
    forest.emplace_back(wrapper, 502);
    (void)anchor;
    const handle kept = forest.extract_children(wrapper);
    check_bool("extract_children 返回原句柄", kept == wrapper);
    check_bool(
        "wrapper 留在原位并变成叶子",
        forest.parent(wrapper) == root1 && forest.count_children(wrapper) == 0
    );
    check_order(
        "wrapper 的子节点按原顺序跟在其后",
        child_values(forest, root1),
        { 10, 201, 202, 203, 25, 50, 501, 502 }
    );
    check_size("extract_children 不改变 size()", forest.size(), 14);

    check_size("erase(根 30)", forest.erase(lifted), 1);
    check_size("erase 根后 size()", forest.size(), 13);
    check_order("根链移除 30", root_values(forest), { 1, 401, 402, 2, 3 });
    (void)root2;
    (void)root3;
}

// MARK: test_copy_move_swap_compare
void test_copy_move_swap_compare()
{
    section("7. 深拷贝 / noexcept 移动 / swap / ==");
    medium_tree source;
    const handle source_root = source.emplace_back({}, 1);
    source.emplace_back(source_root, 2);
    source.emplace_back(source_root, 3);

    medium_tree copy{ source };
    check_bool("拷贝：结构 + 值相等", copy == source);
    check_size("拷贝 size()", copy.size(), 3);
    const handle copy_root = *copy.roots().begin();
    check_int("拷贝根值", copy.get(copy_root), 1);
    check_order("拷贝子节点", child_values(copy, copy_root), { 2, 3 });
    copy.emplace_back(copy_root, 4);
    check_size("修改副本不影响原树", source.size(), 3);
    check_size("副本独立增长", copy.size(), 4);

    medium_tree moved{ std::move(copy) };
    check_bool("移动构造后源为空", copy.empty());
    check_size("移动构造后目标 size()", moved.size(), 4);
    check_bool("移动构造为 noexcept", std::is_nothrow_move_constructible_v<medium_tree>);

    medium_tree assigned;
    assigned.emplace_back({}, 99);
    assigned = std::move(moved);
    check_size("移动赋值后 size()", assigned.size(), 4);
    check_bool("移动赋值后源为空", moved.empty());
    check_bool("移动赋值为 noexcept", std::is_nothrow_move_assignable_v<medium_tree>);

    medium_tree lhs;
    const handle lhs_handle = lhs.emplace_back({}, 7);
    medium_tree rhs;
    const handle rhs_handle = rhs.emplace_back({}, 8);
    rhs.emplace_back({}, 9);
    lhs.swap(rhs);
    check_size("swap 后 lhs.size()", lhs.size(), 2);
    check_size("swap 后 rhs.size()", rhs.size(), 1);
    check_order("swap 后 lhs 根链", root_values(lhs), { 8, 9 });
    check_order("swap 后 rhs 根链", root_values(rhs), { 7 });
    check_bool("swap 后原 lhs 句柄随节点进入 rhs", rhs.contains(lhs_handle) && rhs.get(lhs_handle) == 7);
    check_bool("swap 后原 rhs 句柄随节点进入 lhs", lhs.contains(rhs_handle) && lhs.get(rhs_handle) == 8);
    check_bool("swap 为 noexcept", noexcept(lhs.swap(rhs)));
    using std::swap;
    swap(lhs, rhs);
    check_order("ADL swap 还原", root_values(lhs), { 7 });

    medium_tree equal_left;
    const handle equal_root = equal_left.emplace_back({}, 1);
    equal_left.emplace_back(equal_root, 2);
    medium_tree equal_right{ equal_left };
    check_bool("== 结构 + 值相等", equal_left == equal_right);
    const handle equal_right_root = *equal_right.roots().begin();
    equal_right.get(equal_right_root) = 9;
    check_bool("同结构不同值 → !=", equal_left != equal_right);
    equal_left.emplace_back(equal_root, 3);
    check_bool("不同结构 → !=", equal_left != equal_right);
}

// MARK: test_key_path
void test_key_path()
{
    section("8. fixed_hierarchy<int, N, keyed>：key path");
    keyed_tree keyed;
    check_size("keyed capacity()", keyed.capacity(), 16);
    const handle a = keyed.emplace_back({}, 1);
    const handle x = keyed.emplace_back({}, 2);
    const handle b = keyed.emplace_back(a, 10);
    const handle c = keyed.emplace_back(b, 100);
    const handle d = keyed.emplace_back(b, 200);
    keyed.emplace_back(a, 99);
    const handle y = keyed.emplace_back({}, 3);
    keyed.set_name(a, "a");
    keyed.set_name(x, "x");
    keyed.set_name(b, "b");
    keyed.set_name(c, "c");
    keyed.set_name(d, "d");
    keyed.set_name(y, "y");

    check_bool("name(a) == \"a\"", keyed.name(a) == "a");
    check_bool("find(\"a/b/c\") 从根开始", keyed.find("a/b/c") == c);
    check_bool("find(parent, \"b/c\") 相对父节点", keyed.find(a, "b/c") == c);
    check_bool("find(\"a/b\") 从根开始", keyed.find("a/b") == b);
    check_bool("find(\"a\") 命中根", keyed.find("a") == a);
    check_bool("find(\"x\") 在根链里找第一层", keyed.find("x") == x);
    check_bool(
        "未命名节点不可索引",
        keyed.find("a/99").index == 0 && keyed.find(a, "99").index == 0
    );
    check_bool(
        "空段 / 前导 / 被跳过：a//b/ 与 /a/b/c",
        keyed.find("a//b/") == b && keyed.find("/a/b/c") == c
    );
    check_bool("空路径与纯分隔符返回无效句柄", keyed.find("").index == 0 && keyed.find("/").index == 0);
    check_bool("缺失路径返回无效句柄", keyed.find("a/nope").index == 0);
    check_bool("find_or_null 与 find 等价", keyed.find_or_null("a/b/c") == c);

    keyed.set_name(d, "delta");
    check_bool("set_name 更新名字", keyed.name(d) == "delta" && keyed.find(b, "delta") == d);
    keyed.set_name(d, "");
    check_bool("空 name 让节点重新变成未命名", keyed.name(d).empty() && keyed.find(b, "delta").index == 0);
    check_size("keyed size()", keyed.size(), 7);

    printf("  契约：名字含 '/' 会被 set_name 的 assert 拒绝，因此这里不写会崩的用例。\n");
}

// MARK: test_constexpr_cases
void test_constexpr_cases()
{
    section("9. constexpr 用例（int 元素，无动态分配）");
    check_bool("constexpr_fixed_hierarchy_ops() 返回 true", constexpr_fixed_hierarchy_ops());
    constexpr tree probe;
    check_size("constexpr 默认构造的 capacity()", probe.capacity(), 8);
}

// MARK: test_contract
void test_contract()
{
    section("10. 契约：容量满、非 keyed 无 key path、迭代器与 noexcept 面");
    check_bool("非 keyed 版本没有 find(path)", !has_key_path<tree>);
    check_bool("非 keyed 版本没有 find(parent, path)", !has_relative_key_path<tree>);
    check_bool("非 keyed 版本没有 set_name / name", !has_node_name<tree>);
    check_bool("keyed 版本有 find(parent, path)", has_relative_key_path<keyed_tree>);
    check_bool("child_iterator 满足 std::forward_iterator", std::forward_iterator<tree::child_iterator>);
    check_bool("const_child_iterator 满足 std::forward_iterator", std::forward_iterator<tree::const_child_iterator>);
    check_bool(
        "size / empty / contains / parent / is_root 为 noexcept",
        noexcept(std::declval<tree&>().size()) &&
        noexcept(std::declval<tree&>().empty()) &&
        noexcept(std::declval<tree&>().contains(std::declval<handle>())) &&
        noexcept(std::declval<tree&>().parent(std::declval<handle>())) &&
        noexcept(std::declval<tree&>().is_root(std::declval<handle>()))
    );
    check_bool(
        "clear / swap 为 noexcept",
        noexcept(std::declval<tree&>().clear()) && noexcept(std::declval<tree&>().swap(std::declval<tree&>()))
    );
    check_bool("移动构造 / 移动赋值为 noexcept", std::is_nothrow_move_constructible_v<tree> && std::is_nothrow_move_assignable_v<tree>);
    check_bool("拷贝构造存在（深拷贝）", std::is_copy_constructible_v<tree>);

    tree full;
    for (int value = 0; value < 8; ++value)
        full.push_back({}, value);
    check_size("满容量 size() == Capacity", full.size(), 8);
    check_size("满容量 capacity()", full.capacity(), 8);
    printf("  契约：再插入第 9 个节点会触发 assert；release 下越界写是 UB，因此不写会崩的用例。\n");
}
}

// MARK: main
int main()
{
    useUTF8();

    printf(
        "%s%s utl_23_fixed_hierarchy: 内联槽位、句柄与 key path %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf("  sizeof(fixed_hierarchy<int, 8>) = %zu\n", sizeof(tree));
    printf("  capacity(fixed_hierarchy<int, 8>) = %zu\n", tree{}.capacity());

    test_capacity_and_handles();
    test_generation();
    test_insertion_order();
    test_sort();
    test_traversals();
    test_erase_extract_promote();
    test_copy_move_swap_compare();
    test_key_path();
    test_constexpr_cases();
    test_contract();

    printf("\n  契约提示：句柄只在所属 fixed_hierarchy 内有效；由于槽位内联，move / swap 会按槽位转移节点，句柄随节点走。\n");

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

