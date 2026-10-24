// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_03_fixed_function —— 检验 kawaii::utl::fixed_function（栈上 std::function）
//
//   1. 编译期不变量、requires 拒绝与 constexpr 状态
//   2. 运行时：lambda / 函数指针 / 成员函数指针 / 有状态仿函数
//   3. 运行时：operator() 与参数转发
//   4. 运行时：拷贝 / 移动 / 自赋值 / 移动后源为空
//   5. 运行时：空调用抛 std::bad_function_call
//   6. 运行时：swap / reset / operator bool / operator==(nullptr_t)
//   7. 运行时：target<T>() / target_type()
//   8. noexcept / 条件 noexcept 查询
//   9. 运行时：嵌套 fixed_function
//  10. 运行时：函数指针目标（经 ops 表）

#include "kua.hxx"
#include kawaii_etc_ansi
#include kawaii_utl_fixed_function
#include "kawaii/internal/utl/kawaii_utl_fixed_function.hxx"
#include <cstddef>
#include <cstdio>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

template <std::size_t Capacity, typename Signature, std::size_t Alignment = alignof(std::max_align_t)>
using fixed_function = utl::fixed_function<Capacity, Signature, Alignment>;

using type_id = utl::fixed_function_type_id;
using int_fn  = fixed_function<32, int(int)>;

namespace
{
// MARK: 编译期用例类型
struct big_functor final
{
    std::byte payload[64]{};
    int operator()(int value) const noexcept { return value; }
};

struct alignas(64) over_aligned_functor final
{
    int operator()(int value) const noexcept { return value; }
};

struct move_only_functor final
{
    constexpr move_only_functor() noexcept = default;
    move_only_functor(const move_only_functor&) = delete;
    move_only_functor& operator=(const move_only_functor&) = delete;
    int operator()(int value) const noexcept { return value; }
};

struct wrong_signature_functor final
{
    void operator()(double) const noexcept {}
};

struct noexcept_functor final
{
    int operator()(int value) const noexcept { return value; }
};

struct throwing_functor final
{
    int operator()(int value) const { return value; }
};

struct accumulator final
{
    int total{ 0 };
    int operator()(int value) noexcept { return total += value; }
};

struct counter final
{
    int add(int delta) noexcept { return m_value += delta; }
    int get() const noexcept { return m_value; }
private:
    int m_value{ 0 };
};

int square(const int value)
{
    return value * value;
}

// MARK: 编译期不变量
static_assert(std::is_copy_constructible_v<int_fn>);
static_assert(std::is_nothrow_move_constructible_v<int_fn>);
static_assert(std::is_nothrow_move_assignable_v<int_fn>);
static_assert(std::is_nothrow_swappable_v<int_fn>);
static_assert(std::is_constructible_v<bool, int_fn>);
static_assert(!std::is_convertible_v<int_fn, bool>);
static_assert(!static_cast<bool>(int_fn{}));
static_assert(int_fn{} == nullptr);
static_assert(nullptr == int_fn{});
static_assert(!(int_fn{} != nullptr));
static_assert(std::is_same_v<decltype(std::declval<const int_fn&>().target_type()), type_id>);
static_assert(std::is_same_v<decltype(std::declval<int_fn&>().target<int>()), int*>);
static_assert(std::is_same_v<decltype(std::declval<const int_fn&>().target<int>()), const int*>);
static_assert(std::is_invocable_r_v<int, const int_fn&, int>);

// MARK: requires 拒绝
static_assert(!std::is_constructible_v<fixed_function<8, int(int)>, big_functor>);
static_assert(!std::is_constructible_v<fixed_function<64, int(int)>, over_aligned_functor>);
static_assert(std::is_constructible_v<fixed_function<64, int(int), 64>, over_aligned_functor>);
static_assert(!std::is_constructible_v<int_fn, move_only_functor>);
static_assert(!std::is_constructible_v<int_fn, wrong_signature_functor>);
static_assert(!std::is_constructible_v<fixed_function<64, int(int)>, int_fn>);
static_assert(std::is_constructible_v<int_fn, int(*)(int)>);
static_assert(std::is_constructible_v<int_fn, int(&)(int)>);
static_assert(std::is_constructible_v<int_fn, std::nullptr_t>);

// MARK: constexpr 用例
constexpr bool constexpr_empty_state() noexcept
{
    fixed_function<16, int(int)> function{};
    if (function || function != nullptr)
        return false;
    if (!(function == nullptr) || nullptr != function)
        return false;
    if (function.target_type() != type_id{})
        return false;
    if (function.target<int>() != nullptr)
        return false;
    if (function.is_nothrow_invocable())
        return false;
    function.reset();
    function = nullptr;
    return !function;
}

static_assert(constexpr_empty_state());

// MARK: 上报 helper
int g_pass = 0;
int g_fail = 0;

const char* const kGreen = ansi::fg_green.data();
const char* const kRed   = ansi::fg_red.data();
const char* const kReset = ansi::reset.data();

void record(bool ok, const char* label)
{
    if (ok) { ++g_pass; }
    else { ++g_fail; }
    printf("  %s%s%s %-44s ", ok ? kGreen : kRed, ok ? "ok" : "FAIL", kReset, label);
}

void section(const char* title)
{
    printf("\n%s%s== %s ==%s\n", ansi::bold.data(), ansi::fg_cyan.data(), title, kReset);
}

void check_bool(const char* label, bool ok)
{
    record(ok, label);
    printf("got %s\n", ok ? "true" : "false");
}

void check_int(const char* label, long long got, long long want)
{
    record(got == want, label);
    printf("got %-8lld want %-8lld\n", got, want);
}

void check_text(const char* label, const std::string& got, const std::string& want)
{
    record(got == want, label);
    printf("got \"%s\" want \"%s\"\n", got.c_str(), want.c_str());
}

template <typename F>
void check_throws_bad_call(const char* label, F&& fn)
{
    bool threw = false;
    try { fn(); }
    catch (const std::bad_function_call&) { threw = true; }
    catch (...) {}
    record(threw, label);
    printf("got %s\n", threw ? "threw" : "no throw");
}

// MARK: 2. 可调用对象
void test_callables()
{
    section("2. 运行时：lambda / 函数指针 / 成员函数指针 / 有状态仿函数");
    int_fn doubling{ [](int value) { return value * 2; } };
    check_int("lambda: f(21)", doubling(21), 42);

    int_fn offset{ [bias = 5](int value) { return value + bias; } };
    check_int("捕获 lambda: f(10)", offset(10), 15);

    int_fn squared{ &square };
    check_int("函数指针: f(7)", squared(7), 49);

    counter object{};
    fixed_function<32, int(counter&, int)> member_add{ std::mem_fn(&counter::add) };
    check_int("mem_fn 成员函数指针: f(obj, 5)", member_add(object, 5), 5);
    check_int("mem_fn 成员函数指针: f(obj, 3)", member_add(object, 3), 8);
    fixed_function<32, int(const counter&)> member_get{ std::mem_fn(&counter::get) };
    check_int("mem_fn 常量成员函数指针", member_get(object), 8);

    int_fn accumulate{ accumulator{} };
    check_int("有状态仿函数: f(1)", accumulate(1), 1);
    check_int("有状态仿函数: f(2)", accumulate(2), 3);
    check_int("target<T>() 观察仿函数状态", accumulate.target<accumulator>()->total, 3);
}

// MARK: 3. 调用与转发
void test_invocation()
{
    section("3. 运行时：operator() 与参数转发");
    fixed_function<32, std::string(const std::string&, int)> repeat{
        [](const std::string& text, const int times)
        {
            std::string result;
            for (int i = 0; i < times; ++i)
                result += text;
            return result;
        }
    };
    check_text("std::string 参数与返回值", repeat("kawaii", 2), "kawaiikawaii");

    fixed_function<32, void(int&)> increment{ [](int& target) { ++target; } };
    int value = 0;
    increment(value);
    increment(value);
    check_int("引用参数透传", value, 2);

    const int_fn const_function{ [](const int number) { return number * 3; } };
    check_int("const 对象 operator()", const_function(2), 6);

    fixed_function<32, int()> mutable_lambda{ [count = 0]() mutable { return ++count; } };
    const auto& const_view = mutable_lambda;
    check_int("const 引用调用 mutable lambda（回退非 const）", const_view(), 1);
    check_int("再次经 const 引用调用", const_view(), 2);
}

// MARK: 4. 拷贝与移动
void test_copy_move()
{
    section("4. 运行时：拷贝 / 移动 / 自赋值 / 移动后源为空");
    int_fn original{ [](const int value) { return value + 100; } };
    int_fn copied{ original };
    check_int("拷贝构造副本可调用", copied(1), 101);
    check_int("拷贝构造后源仍可调用", original(1), 101);

    int_fn moved{ std::move(original) };
    check_int("移动构造目标可调用", moved(1), 101);
    check_bool("移动构造后源为空", !original);

    int_fn assigned{};
    assigned = moved;
    check_int("拷贝赋值", assigned(1), 101);
    assigned = std::move(copied);
    check_int("移动赋值", assigned(1), 101);
    check_bool("移动赋值后源为空", !copied);

    int_fn* const alias = &assigned;
    assigned = std::move(*alias);
    check_bool("自移动赋值保持有效", static_cast<bool>(assigned));
    assigned = *alias;
    check_int("自拷贝赋值保持有效", assigned(1), 101);

    int_fn empty_source{};
    int_fn from_empty{ empty_source };
    check_bool("从空对象拷贝得到空对象", !from_empty);
}

// MARK: 5. 空调用
void test_empty_call()
{
    section("5. 运行时：空调用抛 std::bad_function_call");
    int_fn empty{};
    check_bool("空对象 operator bool 为 false", !static_cast<bool>(empty));
    check_throws_bad_call("空对象调用", [&empty] { (void)empty(1); });

    int_fn cleared{ [](const int value) { return value; } };
    cleared.reset();
    check_throws_bad_call("reset 后调用", [&cleared] { (void)cleared(1); });
}

// MARK: 6. swap / reset / 比较
void test_swap_reset()
{
    section("6. 运行时：swap / reset / operator bool / operator==(nullptr_t)");
    int_fn lhs{ [](const int value) { return value + 1; } };
    int_fn rhs{ [](const int value) { return value * 10; } };
    check_bool("swap 前双方非空", static_cast<bool>(lhs) && static_cast<bool>(rhs));
    swap(lhs, rhs);
    check_int("swap 后 lhs 目标", lhs(1), 10);
    check_int("swap 后 rhs 目标", rhs(1), 2);
    lhs.swap(rhs);
    check_int("成员 swap 还原", lhs(1), 2);

    int_fn blank{};
    lhs.swap(blank);
    check_bool("非空 swap 空：lhs 变空", lhs == nullptr);
    check_int("非空 swap 空：blank 得到目标", blank(1), 2);
    lhs.swap(blank);
    check_int("空 swap 非空：lhs 取回目标", lhs(1), 2);
    check_bool("空 swap 非空：blank 变空", blank == nullptr);
    lhs.swap(lhs);
    check_int("自 swap 安全", lhs(1), 2);

    rhs.reset();
    check_bool("reset 后为空", !rhs);
    rhs = [](const int value) { return value - 1; };
    check_bool("赋值 lambda 后非空", static_cast<bool>(rhs));
    rhs = nullptr;
    check_bool("赋值 nullptr 后为空", rhs == nullptr);
    check_bool("operator!=(nullptr_t)", !(rhs != nullptr) && nullptr == rhs);
}

// MARK: 7. target 与 target_type
void test_target()
{
    section("7. 运行时：target<T>() / target_type()");
    int_fn function_pointer{ &square };
    check_bool("target<int(*)(int)>() 非空", function_pointer.target<int(*)(int)>() != nullptr);
    check_bool("target 取回的函数指针等价", *function_pointer.target<int(*)(int)>() == &square);
    check_bool("不匹配的 target<T>() 返回 nullptr", function_pointer.target<double>() == nullptr);

    auto lambda = [](const int value) { return value + 7; };
    int_fn lambda_function{ lambda };
    check_bool("target<lambda 类型>() 非空", lambda_function.target<decltype(lambda)>() != nullptr);
    check_int("target 取回的仿函数可调用", (*lambda_function.target<decltype(lambda)>())(1), 8);

    const int_fn& const_lambda_function = lambda_function;
    check_bool("const target<lambda 类型>() 非空", const_lambda_function.target<decltype(lambda)>() != nullptr);

    int_fn same_target_type{ lambda };
    check_bool("相同目标类型 target_type 相等", lambda_function.target_type() == same_target_type.target_type());
    check_bool("不同目标类型 target_type 不等", lambda_function.target_type() != function_pointer.target_type());
    check_bool("空对象 target_type 无 tag", int_fn{}.target_type() == type_id{});
    check_bool("空对象 target<T>() 返回 nullptr", int_fn{}.target<int>() == nullptr);
}

// MARK: 8. noexcept 查询
void test_noexcept()
{
    section("8. noexcept / 条件 noexcept 查询");
    static_assert(std::is_nothrow_invocable_v<noexcept_functor&, int>);
    static_assert(!std::is_nothrow_invocable_v<throwing_functor&, int>);
    static_assert(!noexcept(std::declval<int_fn&>()(1)));
    static_assert(!noexcept(std::declval<const int_fn&>()(1)));

    const int_fn nothrow_target{ noexcept_functor{} };
    const int_fn throwing_target{ throwing_functor{} };
    check_bool("noexcept 目标的 is_nothrow_invocable()", nothrow_target.is_nothrow_invocable());
    check_bool("非 noexcept 目标的 is_nothrow_invocable() 为 false", !throwing_target.is_nothrow_invocable());
    check_bool("空对象的 is_nothrow_invocable() 为 false", !int_fn{}.is_nothrow_invocable());
}

// MARK: 9. 嵌套 fixed_function
void test_nested()
{
    section("9. 运行时：嵌套 fixed_function");
    int_fn inner{ [](const int value) { return value * 3; } };
    fixed_function<64, int(int)> outer{ [inner](const int value) { return inner(value) + 1; } };
    check_int("嵌套调用", outer(2), 7);
    const fixed_function<64, int(int)> outer_copy{ outer };
    check_int("嵌套对象可拷贝", outer_copy(2), 7);
}

// MARK: 10. 函数指针目标（经 ops 表）
void test_function_pointer()
{
    section("10. 运行时：函数指针目标（经 ops 表）");
    int_fn function_pointer{ &square };
    const auto stored = function_pointer.target<int (*)(int)>();
    check_bool("函数指针状态 target<int(*)(int)>() 非空", stored != nullptr);
    check_bool("函数指针状态取回 &square", stored != nullptr && *stored == &square);
    check_bool("函数指针状态 target<double>() 返回 nullptr", function_pointer.target<double>() == nullptr);
    check_bool("函数指针状态 target_type 非空", function_pointer.target_type() != type_id{});

    const int_fn const_function_pointer{ &square };
    check_bool("const 函数指针状态 target<int(*)(int)>() 非空", const_function_pointer.target<int (*)(int)>() != nullptr);

    auto lambda = [](const int value) { return value * 2; };
    int_fn lambda_function{ lambda };
    check_int("lambda 目标调用", lambda_function(4), 8);
    check_int("函数指针目标调用", function_pointer(9), 81);
    check_bool("两种状态 target_type 不同", lambda_function.target_type() != function_pointer.target_type());
    check_bool("函数指针状态 target<lambda>() 返回 nullptr", function_pointer.target<decltype(lambda)>() == nullptr);
    check_bool("lambda 状态 target<int(*)(int)>() 返回 nullptr", lambda_function.target<int (*)(int)>() == nullptr);

    int_fn left{ &square };
    int_fn right{ lambda };
    left.swap(right);
    check_int("swap 后原函数指针槽位运行 lambda", left(3), 6);
    check_int("swap 后原 lambda 槽位运行函数指针", right(3), 9);
    check_bool("swap 后 left 为 lambda 状态", left.target<decltype(lambda)>() != nullptr);
    check_bool("swap 后 right 为函数指针状态", right.target<int (*)(int)>() != nullptr);
    check_int("swap 后函数指针目标仍可调用", right(5), 25);
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_03_fixed_function: 栈上 std::function（SBO，无堆分配）%s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(fixed_function<32, int(int)>) = %zu, alignof = %zu, Capacity = 32\n",
        sizeof(int_fn), alignof(int_fn)
    );

    test_callables();
    test_invocation();
    test_copy_move();
    test_empty_call();
    test_swap_reset();
    test_target();
    test_noexcept();
    test_nested();
    test_function_pointer();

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
