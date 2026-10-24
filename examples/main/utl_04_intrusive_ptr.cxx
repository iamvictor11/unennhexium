// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_04_intrusive_ptr —— 检验 kawaii::utl::intrusive_ptr（侵入式 shared_ptr）
//
//   1. 运行时：make_intrusive / use_count / 拷贝 / 移动 / reset / swap / 解引用
//   2. 运行时：static / dynamic / const / reinterpret_pointer_cast
//   3. 运行时：与 std::unique_ptr 互操作
//   4. 运行时：intrusive_from_this（含 const 对象版本）
//   5. 运行时：atomic_intrusive_ref_counter 单线程计数
//   6. 运行时：比较运算符与 owner_before
//   7. 编译期：noexcept / constexpr / is_nothrow_swappable / 计数器继承与多态

#include "kua.hxx"
#include kawaii_etc_ansi
#include kawaii_utl_intrusive_ptr
#include "kawaii/internal/utl/kawaii_utl_intrusive_ptr.hxx"
#include <cstddef>
#include <cstdio>
#include <memory>
#include <type_traits>
#include <utility>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

namespace
{
// MARK: 用例类型
struct widget : utl::enable_intrusive_from_this<widget>
{
    int value{ 0 };
    explicit widget(int v = 0) noexcept : value{ v } {}
};

struct gadget final : widget
{
    explicit gadget(int v = 0) noexcept : widget{ v } {}
};

struct atomic_widget final : utl::enable_intrusive_from_this<atomic_widget, utl::atomic_intrusive_ref_counter>
{
    int value{ 0 };
    explicit atomic_widget(int v = 0) noexcept : value{ v } {}
};

using widget_ptr        = utl::intrusive_ptr<widget>;
using gadget_ptr        = utl::intrusive_ptr<gadget>;
using atomic_widget_ptr = utl::intrusive_ptr<atomic_widget>;
using const_widget_ptr  = utl::intrusive_ptr<const widget>;

// MARK: 计数器继承布局
struct plain_probe
{
    std::size_t payload{ 0 };
};
struct counter_probe : utl::enable_intrusive_from_this<counter_probe>
{
    std::size_t payload{ 0 };
};
struct atomic_counter_probe : utl::enable_intrusive_from_this<atomic_counter_probe, utl::atomic_intrusive_ref_counter>
{
    std::size_t payload{ 0 };
};

static_assert(!std::is_final_v<utl::intrusive_ref_counter>);
static_assert(!std::is_final_v<utl::atomic_intrusive_ref_counter>);
static_assert(std::has_virtual_destructor_v<utl::intrusive_ref_counter>);
static_assert(std::has_virtual_destructor_v<utl::atomic_intrusive_ref_counter>);
static_assert(std::is_polymorphic_v<utl::intrusive_ref_counter>);
static_assert(std::is_polymorphic_v<utl::atomic_intrusive_ref_counter>);
static_assert(std::is_base_of_v<utl::intrusive_ref_counter, widget>);
static_assert(std::is_base_of_v<utl::atomic_intrusive_ref_counter, atomic_widget>);
static_assert(std::is_base_of_v<utl::intrusive_ref_counter, counter_probe>);
static_assert(std::is_base_of_v<utl::atomic_intrusive_ref_counter, atomic_counter_probe>);
static_assert(std::is_polymorphic_v<widget>);

// MARK: 编译期不变量
static_assert(std::is_same_v<widget_ptr::element_type, widget>);
static_assert(std::is_nothrow_default_constructible_v<widget_ptr>);
static_assert(std::is_nothrow_constructible_v<widget_ptr, std::nullptr_t>);
static_assert(std::is_nothrow_constructible_v<widget_ptr, widget*>);
static_assert(std::is_nothrow_constructible_v<widget_ptr, widget*, bool>);
static_assert(std::is_nothrow_copy_constructible_v<widget_ptr>);
static_assert(std::is_nothrow_move_constructible_v<widget_ptr>);
static_assert(std::is_nothrow_copy_assignable_v<widget_ptr>);
static_assert(std::is_nothrow_move_assignable_v<widget_ptr>);
static_assert(std::is_nothrow_constructible_v<widget_ptr, std::unique_ptr<widget>&&>);
static_assert(std::is_nothrow_constructible_v<widget_ptr, std::unique_ptr<gadget>&&>);
static_assert(std::is_nothrow_assignable_v<widget_ptr&, std::nullptr_t>);
static_assert(std::is_nothrow_assignable_v<widget_ptr&, std::unique_ptr<widget>&&>);
static_assert(std::is_nothrow_destructible_v<widget_ptr>);
static_assert(std::is_nothrow_swappable_v<widget_ptr>);
static_assert(!std::is_convertible_v<widget*, widget_ptr>);
static_assert(!std::is_convertible_v<std::unique_ptr<widget>, widget_ptr>);
static_assert(std::is_convertible_v<gadget_ptr, widget_ptr>);
static_assert(!std::is_convertible_v<widget_ptr, gadget_ptr>);

static_assert(std::is_same_v<decltype(std::declval<const widget_ptr&>().get()), widget*>);
static_assert(std::is_same_v<decltype(std::declval<const widget_ptr&>().use_count()), long>);
static_assert(std::is_same_v<decltype(std::declval<const widget_ptr&>().unique()), bool>);
static_assert(std::is_same_v<decltype(std::declval<const widget_ptr&>().operator->()), widget*>);
static_assert(std::is_same_v<decltype(std::declval<const widget_ptr&>().operator*()), widget&>);
static_assert(std::is_same_v<decltype(std::declval<widget&>().intrusive_from_this()), widget_ptr>);
static_assert(std::is_same_v<decltype(std::declval<const widget&>().intrusive_from_this()), const_widget_ptr>);
static_assert(std::is_same_v<decltype(utl::static_pointer_cast<gadget>(std::declval<widget_ptr>())), gadget_ptr>);
static_assert(std::is_same_v<decltype(utl::const_pointer_cast<widget>(std::declval<const_widget_ptr>())), widget_ptr>);

static_assert(noexcept(std::declval<const widget_ptr&>().get()));
static_assert(noexcept(std::declval<const widget_ptr&>().use_count()));
static_assert(noexcept(std::declval<const widget_ptr&>().unique()));
static_assert(noexcept(static_cast<bool>(std::declval<const widget_ptr&>())));
static_assert(noexcept(std::declval<const widget_ptr&>().operator*()));
static_assert(noexcept(std::declval<const widget_ptr&>().operator->()));
static_assert(noexcept(std::declval<widget_ptr&>().reset()));
static_assert(noexcept(std::declval<widget_ptr&>().reset(std::declval<widget*>())));
static_assert(noexcept(std::declval<widget_ptr&>().swap(std::declval<widget_ptr&>())));
static_assert(noexcept(utl::swap(std::declval<widget_ptr&>(), std::declval<widget_ptr&>())));
static_assert(noexcept(std::declval<const widget_ptr&>().owner_before(std::declval<const widget_ptr&>())));
static_assert(noexcept(std::declval<widget_ptr&>() == std::declval<const widget_ptr&>()));
static_assert(noexcept(std::declval<widget_ptr&>() == std::declval<widget*>()));
static_assert(noexcept(std::declval<widget_ptr&>() == nullptr));
static_assert(noexcept(utl::dynamic_pointer_cast<gadget>(std::declval<widget_ptr>())));

// MARK: constexpr 用例
constexpr widget_ptr empty_ptr{};
static_assert(empty_ptr.use_count() == 0);
static_assert(empty_ptr.get() == nullptr);
static_assert(!empty_ptr.unique());
static_assert(!static_cast<bool>(empty_ptr));
static_assert(empty_ptr == nullptr);
static_assert(nullptr == empty_ptr);

constexpr bool constexpr_empty_state() noexcept
{
    widget_ptr pointer{};
    widget_ptr copied{ pointer };
    gadget_ptr empty_gadget{};
    widget_ptr converted{ empty_gadget };
    if (pointer.use_count() != 0 || pointer.unique() || pointer.get() != nullptr)
        return false;
    if (copied.get() != nullptr || converted.get() != nullptr)
        return false;
    pointer.reset();
    pointer = nullptr;
    widget_ptr other{};
    pointer.swap(other);
    return !pointer && !other && pointer == other;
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
    printf("  %s%s%s %-52s ", ok ? kGreen : kRed, ok ? "ok" : "FAIL", kReset, label);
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

// MARK: 1. 基本
void test_basic()
{
    section("1. 运行时：make_intrusive / use_count / 拷贝 / 移动 / reset / swap / 解引用");

    widget_ptr owner = utl::make_intrusive<widget>(7);
    check_int("make_intrusive 后计数", static_cast<long>(owner.use_count()), 1);
    check_bool("operator bool", static_cast<bool>(owner));
    check_bool("unique()", owner.unique());
    check_int("operator->", owner->value, 7);
    check_int("operator*", (*owner).value, 7);

    widget_ptr copied{ owner };
    check_int("拷贝构造后计数", static_cast<long>(owner.use_count()), 2);
    check_bool("拷贝共享同一对象", copied.get() == owner.get());
    check_bool("计数 2 时 unique() 为 false", !copied.unique());

    widget_ptr moved{ std::move(copied) };
    check_bool("移动构造后源为空", copied == nullptr);
    check_bool("移动构造后目标非空", static_cast<bool>(moved));
    check_int("移动不改变计数", static_cast<long>(owner.use_count()), 2);

    moved.reset();
    check_bool("reset() 后为空", moved == nullptr);
    check_int("reset() 后计数回落", static_cast<long>(owner.use_count()), 1);

    auto* raw = new widget{ 9 };
    owner.reset(raw);
    check_int("reset(T*) 接管后计数", static_cast<long>(owner.use_count()), 1);
    check_int("reset(T*) 接管后取值", owner->value, 9);

    owner.reset(owner.get());
    check_int("reset(自身裸指针) 保持计数", static_cast<long>(owner.use_count()), 1);

    widget_ptr lhs = utl::make_intrusive<widget>(1);
    widget_ptr rhs = utl::make_intrusive<widget>(2);
    lhs.swap(rhs);
    check_int("成员 swap 后 lhs", lhs->value, 2);
    check_int("成员 swap 后 rhs", rhs->value, 1);
    utl::swap(lhs, rhs);
    check_int("自由 swap 还原 lhs", lhs->value, 1);

    widget_ptr blank{};
    lhs.swap(blank);
    check_bool("与非空 swap 后 lhs 为空", !lhs);
    check_int("与非空 swap 后 blank 取值", blank->value, 1);

    widget_ptr assigned{};
    assigned = std::move(blank);
    check_bool("移动赋值后源为空", !blank);
    check_int("移动赋值后取值", assigned->value, 1);

    widget_ptr copied_assigned{};
    copied_assigned = assigned;
    check_int("拷贝赋值后计数", static_cast<long>(assigned.use_count()), 2);

    widget_ptr* alias = &assigned;
    assigned = std::move(*alias);
    check_bool("自移动赋值保持非空", static_cast<bool>(assigned));
    check_int("自移动赋值保持计数", static_cast<long>(assigned.use_count()), 2);

    assigned = nullptr;
    check_bool("operator=(nullptr_t) 后为空", !assigned && assigned == nullptr);
    check_int("operator=(nullptr_t) 后计数", static_cast<long>(copied_assigned.use_count()), 1);
}

// MARK: 2. 转换
void test_casts()
{
    section("2. 运行时：static / dynamic / const / reinterpret_pointer_cast");

    gadget_ptr child = utl::make_intrusive<gadget>(7);
    check_int("gadget 初始计数", static_cast<long>(child.use_count()), 1);

    widget_ptr base = child;
    check_int("派生到基类拷贝后计数", static_cast<long>(child.use_count()), 2);

    auto back = utl::static_pointer_cast<gadget>(base);
    check_int("static_pointer_cast 共享计数", static_cast<long>(base.use_count()), 3);
    check_bool("static_pointer_cast 同一对象", back.get() == child.get());
    check_int("static_pointer_cast 可解引用", back->value, 7);

    auto dynamic_ok = utl::dynamic_pointer_cast<gadget>(base);
    check_bool("dynamic_pointer_cast 成功", static_cast<bool>(dynamic_ok));
    check_int("dynamic_pointer_cast 共享计数", static_cast<long>(base.use_count()), 4);

    widget_ptr plain = utl::make_intrusive<widget>(3);
    auto dynamic_fail = utl::dynamic_pointer_cast<gadget>(plain);
    check_bool("dynamic_pointer_cast 失败返回空", !dynamic_fail);
    check_int("dynamic_pointer_cast 失败计数为 0", static_cast<long>(dynamic_fail.use_count()), 0);
    check_int("dynamic_pointer_cast 失败不影响源", static_cast<long>(plain.use_count()), 1);

    const const_widget_ptr const_base = base;
    check_int("const 指针拷贝后计数", static_cast<long>(base.use_count()), 5);

    auto mutable_base = utl::const_pointer_cast<widget>(const_base);
    check_int("const_pointer_cast 共享计数", static_cast<long>(base.use_count()), 6);
    check_bool("const_pointer_cast 恢复可变访问", mutable_base->value == 7);

    auto address_same = utl::reinterpret_pointer_cast<gadget>(base);
    check_int("reinterpret_pointer_cast 共享计数", static_cast<long>(base.use_count()), 7);
    check_bool("reinterpret_pointer_cast 地址一致", address_same.get() == static_cast<gadget*>(base.get()));
}

// MARK: 3. unique_ptr 互操作
void test_unique_ptr()
{
    section("3. 运行时：与 std::unique_ptr 互操作");

    std::unique_ptr<widget> unique = std::make_unique<widget>(11);
    widget_ptr owner{ std::move(unique) };
    check_bool("移入后 unique_ptr 为空", unique == nullptr);
    check_int("unique_ptr 接管后计数", static_cast<long>(owner.use_count()), 1);
    check_int("unique_ptr 接管后取值", owner->value, 11);

    owner = std::make_unique<widget>(12);
    check_int("unique_ptr 移动赋值后取值", owner->value, 12);
    check_int("unique_ptr 移动赋值后计数", static_cast<long>(owner.use_count()), 1);

    widget_ptr derived_owner{ std::make_unique<gadget>(13) };
    check_int("派生 unique_ptr 接管后计数", static_cast<long>(derived_owner.use_count()), 1);
    check_int("派生 unique_ptr 接管后取值", derived_owner->value, 13);

    std::unique_ptr<widget> null_unique{};
    widget_ptr from_null{ std::move(null_unique) };
    check_bool("空 unique_ptr 得到空指针", !from_null);
    check_int("空 unique_ptr 计数为 0", static_cast<long>(from_null.use_count()), 0);
}

// MARK: 4. intrusive_from_this
void test_from_this()
{
    section("4. 运行时：intrusive_from_this（含 const 对象版本）");

    widget_ptr holder = utl::make_intrusive<widget>(21);
    widget_ptr again = holder->intrusive_from_this();
    check_int("intrusive_from_this 后计数", static_cast<long>(holder.use_count()), 2);
    check_bool("intrusive_from_this 指向自身", again.get() == holder.get());

    const widget& const_view = *holder;
    const_widget_ptr const_holder = const_view.intrusive_from_this();
    check_int("const intrusive_from_this 后计数", static_cast<long>(holder.use_count()), 3);
    check_bool("const 版本指向自身", const_holder.get() == holder.get());
    check_int("const 版本可读", const_holder->value, 21);

    widget_ptr nested = holder->intrusive_from_this();
    check_int("重复调用计数继续增长", static_cast<long>(holder.use_count()), 4);
}

// MARK: 5. atomic_intrusive_ref_counter
void test_atomic_counter()
{
    section("5. 运行时：atomic_intrusive_ref_counter 单线程计数");

    atomic_widget_ptr first = utl::make_intrusive<atomic_widget>(31);
    check_int("atomic 初始计数", static_cast<long>(first.use_count()), 1);
    check_bool("atomic unique()", first.unique());

    atomic_widget_ptr second = first;
    check_int("atomic 拷贝后计数", static_cast<long>(first.use_count()), 2);
    check_bool("atomic 拷贝后 unique() 为 false", !second.unique());

    atomic_widget_ptr third = std::move(second);
    check_bool("atomic 移动后源为空", !second);
    check_int("atomic 移动后计数", static_cast<long>(first.use_count()), 2);

    third.reset();
    check_int("atomic reset 后计数", static_cast<long>(first.use_count()), 1);
    first.reset();
    check_bool("atomic 全部释放后为空", !first);
}

// MARK: 6. 比较与 owner_before
void test_comparison()
{
    section("6. 运行时：比较运算符与 owner_before");

    widget_ptr lhs = utl::make_intrusive<widget>(1);
    widget_ptr rhs = utl::make_intrusive<widget>(2);
    widget_ptr empty{};

    check_bool("不同对象 == 为 false", !(lhs == rhs));
    check_bool("不同对象 != 为 true", lhs != rhs);
    check_bool("严格全序", (lhs < rhs) != (rhs < lhs));
    check_bool("<= 与 < 一致", (lhs <= rhs) == !(rhs < lhs));
    check_bool("> 与 < 互为反向", (lhs > rhs) == (rhs < lhs));
    check_bool(">= 与 < 一致", (lhs >= rhs) == !(lhs < rhs));

    check_bool("与原生指针 ==", lhs == lhs.get());
    check_bool("原生指针与 ==", lhs.get() == lhs);
    check_bool("与原生指针 !=", lhs != rhs.get());
    check_bool("原生指针与 !=", rhs.get() != lhs);
    check_bool("与原生指针 <", (lhs < rhs.get()) == (lhs < rhs));
    check_bool("原生指针与 >", (rhs.get() > lhs) == (rhs > lhs));

    check_bool("非空 != nullptr", lhs != nullptr);
    check_bool("非空 == nullptr 为 false", !(lhs == nullptr));
    check_bool("nullptr != 非空", nullptr != lhs);
    check_bool("空对象 == nullptr", empty == nullptr && nullptr == empty);
    check_bool("空对象 == 空对象", empty == widget_ptr{});
    check_bool("空对象与非空严格有序", (empty < lhs) != (lhs < empty));
    check_bool("空对象 <= 非空与 < 一致", (empty <= lhs) == !(lhs < empty));
    check_bool("空对象 < nullptr 为 false", !(empty < nullptr));
    check_bool("空对象 <= nullptr", empty <= nullptr);

    check_bool("owner_before 反对称", lhs.owner_before(rhs) != rhs.owner_before(lhs));
    check_bool("owner_before 自反为 false", !lhs.owner_before(lhs));
    check_bool("owner_before 与 < 一致", lhs.owner_before(rhs) == (lhs < rhs));

    gadget_ptr gadget_owner = utl::make_intrusive<gadget>(3);
    widget_ptr base_owner = gadget_owner;
    check_bool(
        "同一对象跨类型 owner_before 等价",
        !gadget_owner.owner_before(base_owner) && !base_owner.owner_before(gadget_owner)
    );
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_04_intrusive_ptr: 侵入式 shared_ptr（计数在对象内，无控制块）%s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(intrusive_ptr<widget>) = %zu, sizeof(widget) = %zu\n",
        sizeof(widget_ptr), sizeof(widget)
    );
    printf(
        "  sizeof(counter) = %zu, counter_probe 额外大小 = %zu, atomic_counter_probe 额外大小 = %zu\n",
        sizeof(utl::intrusive_ref_counter),
        sizeof(counter_probe) - sizeof(plain_probe),
        sizeof(atomic_counter_probe) - sizeof(plain_probe)
    );

    test_basic();
    test_casts();
    test_unique_ptr();
    test_from_this();
    test_atomic_counter();
    test_comparison();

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
