// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_20_safe_ptr —— 检验 kawaii::utl::safe_ptr（无分配的 weak_ptr 替代品，对象析构时自动置空）
//
//   1. 运行时：栈对象 + 两个 safe_ptr 的登记与观察（use_count / unique / empty / bool / 解引用）
//   2. 运行时：对象析构后所有 safe_ptr 自动置空（嵌套作用域 + std::optional）
//   3. 运行时：拷贝 / 移动 / swap / reset / = nullptr
//   4. 运行时：重新指向另一个对象（旧对象的链上不再有它）
//   5. 运行时：与同类 / 裸指针 / nullptr 的比较
//   6. 运行时：契约（非拥有、对象级引用链、对象拷贝/赋值不搬链）
//   7. 编译期：constexpr 登记 / 析构置空 / 重指向 / swap，以及 noexcept 与布局

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_safe_ptr.hxx"
#include <cstddef>
#include <cstdio>
#include <optional>
#include <type_traits>
#include <utility>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

namespace
{
// MARK: 用例类型
struct subject : utl::safe_object<subject>
{
    int value{ 0 };
    constexpr subject(int v = 0) noexcept : value{ v } {}
};

using subject_ptr = utl::safe_ptr<subject>;

// MARK: 编译期不变量
static_assert(std::is_base_of_v<utl::safe_object<subject>, subject>);
static_assert(!std::is_polymorphic_v<utl::safe_object<subject>>);
static_assert(!std::has_virtual_destructor_v<utl::safe_object<subject>>);
static_assert(std::is_standard_layout_v<utl::safe_object<subject>>);
static_assert(sizeof(utl::safe_object<subject>) == sizeof(void*));
static_assert(sizeof(subject_ptr) == 2 * sizeof(void*));
static_assert(!std::is_convertible_v<subject*, subject_ptr>);
static_assert(std::is_convertible_v<subject_ptr, subject*>);
static_assert(std::is_same_v<subject_ptr::element_type, subject>);
static_assert(std::is_nothrow_default_constructible_v<subject_ptr>);
static_assert(std::is_nothrow_constructible_v<subject_ptr, std::nullptr_t>);
static_assert(std::is_nothrow_constructible_v<subject_ptr, subject*>);
static_assert(std::is_nothrow_copy_constructible_v<subject_ptr>);
static_assert(std::is_nothrow_move_constructible_v<subject_ptr>);
static_assert(std::is_nothrow_copy_assignable_v<subject_ptr>);
static_assert(std::is_nothrow_move_assignable_v<subject_ptr>);
static_assert(std::is_nothrow_assignable_v<subject_ptr&, std::nullptr_t>);
static_assert(std::is_nothrow_assignable_v<subject_ptr&, subject*>);
static_assert(std::is_nothrow_destructible_v<subject_ptr>);
static_assert(std::is_nothrow_swappable_v<subject_ptr>);

static_assert(std::is_same_v<decltype(std::declval<const subject_ptr&>().get()), subject*>);
static_assert(std::is_same_v<decltype(std::declval<const subject_ptr&>().use_count()), long>);
static_assert(std::is_same_v<decltype(std::declval<const subject_ptr&>().unique()), bool>);
static_assert(std::is_same_v<decltype(std::declval<const subject_ptr&>().empty()), bool>);
static_assert(std::is_same_v<decltype(std::declval<const subject_ptr&>().operator->()), subject*>);
static_assert(std::is_same_v<decltype(std::declval<const subject_ptr&>().operator*()), subject&>);

static_assert(noexcept(std::declval<const subject_ptr&>().get()));
static_assert(noexcept(std::declval<const subject_ptr&>().use_count()));
static_assert(noexcept(std::declval<const subject_ptr&>().unique()));
static_assert(noexcept(std::declval<const subject_ptr&>().empty()));
static_assert(noexcept(static_cast<bool>(std::declval<const subject_ptr&>())));
static_assert(noexcept(std::declval<const subject_ptr&>().operator->()));
static_assert(noexcept(std::declval<const subject_ptr&>().operator*()));
static_assert(noexcept(std::declval<subject_ptr&>().reset()));
static_assert(noexcept(std::declval<subject_ptr&>().reset(std::declval<subject*>())));
static_assert(noexcept(std::declval<subject_ptr&>().swap(std::declval<subject_ptr&>())));
static_assert(noexcept(utl::swap(std::declval<subject_ptr&>(), std::declval<subject_ptr&>())));
static_assert(noexcept(std::declval<subject_ptr&>() == std::declval<const subject_ptr&>()));
static_assert(noexcept(std::declval<subject_ptr&>() == std::declval<subject*>()));
static_assert(noexcept(std::declval<subject_ptr&>() == nullptr));

// MARK: constexpr 用例
constexpr subject_ptr null_ptr{};
static_assert(null_ptr.empty());
static_assert(null_ptr.unique());
static_assert(null_ptr.get() == nullptr);
static_assert(null_ptr.use_count() == 0);
static_assert(!static_cast<bool>(null_ptr));
static_assert(null_ptr == nullptr);
static_assert(nullptr == null_ptr);

constexpr bool constexpr_register_and_clear() noexcept
{
    subject_ptr outer{};
    {
        subject transient{ 5 };
        outer.reset(&transient);
        if (outer.use_count() != 1 || !outer.unique() || outer.empty())
            return false;
        if (outer->value != 5 || (*outer).value != 5)
            return false;
        if (transient.safe_object_is_unreferenced() || !transient.safe_object_has_unique_reference())
            return false;
        subject_ptr second{ outer };
        if (outer.use_count() != 2 || transient.safe_object_has_unique_reference())
            return false;
        if (second.empty() || second.get() != outer.get() || outer.unique())
            return false;
    }
    return outer.empty() && outer.get() == nullptr && outer.use_count() == 0;
}
static_assert(constexpr_register_and_clear());

constexpr bool constexpr_repoint() noexcept
{
    subject first{ 1 };
    subject second{ 2 };
    subject_ptr pointer{ &first };
    subject_ptr watcher{ pointer };
    if (pointer.use_count() != 2 || watcher.get() != &first)
        return false;
    pointer = &second;
    if (pointer.use_count() != 1 || watcher.use_count() != 1)
        return false;
    if (!first.safe_object_has_unique_reference() || !second.safe_object_has_unique_reference())
        return false;
    if (pointer == watcher || pointer != &second || watcher != &first)
        return false;
    pointer = nullptr;
    if (!pointer.empty() || pointer.use_count() != 0 || pointer != nullptr)
        return false;
    return watcher.get() == &first;
}
static_assert(constexpr_repoint());

constexpr bool constexpr_swap() noexcept
{
    subject first{ 1 };
    subject second{ 2 };
    subject_ptr lhs{ &first };
    subject_ptr rhs{ &second };
    lhs.swap(rhs);
    if (lhs.get() != &second || rhs.get() != &first)
        return false;
    if (!first.safe_object_has_unique_reference() || !second.safe_object_has_unique_reference())
        return false;
    utl::swap(lhs, rhs);
    return lhs.get() == &first && rhs.get() == &second;
}
static_assert(constexpr_swap());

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

// MARK: 1. 登记与观察
void test_register_and_observe()
{
    section("1. 运行时：栈对象 + 两个 safe_ptr 的登记与观察");

    subject target{ 7 };
    subject_ptr owner{ &target };
    subject_ptr copy{ owner };

    check_int("登记后 use_count", owner.use_count(), 2);
    check_bool("两个 safe_ptr 指向同一对象", owner.get() == copy.get());
    check_bool("use_count == 2 时 unique() 为 false", !owner.unique());
    check_bool("对象 has_unique_reference() 为 false", !target.safe_object_has_unique_reference());
    check_bool("对象 is_unreferenced() 为 false", !target.safe_object_is_unreferenced());

    copy.reset();
    check_int("注销一个后 use_count", owner.use_count(), 1);
    check_bool("仅剩一个时 unique() 为 true", owner.unique());
    check_bool("对象 has_unique_reference() 为 true", target.safe_object_has_unique_reference());
    check_bool("对象 is_unreferenced() 仍为 false", !target.safe_object_is_unreferenced());

    check_bool("operator bool", static_cast<bool>(owner));
    check_int("operator->", owner->value, 7);
    check_int("operator*", (*owner).value, 7);
    subject* raw = owner;
    check_bool("隐式转裸指针", raw == &target);

    owner.reset();
    check_bool("reset() 后 empty()", owner.empty());
    check_bool("reset() 后对象 is_unreferenced()", target.safe_object_is_unreferenced());
    check_bool("空 safe_ptr 的 unique() 为 true（EASTL 同款）", owner.unique());
    check_int("空 safe_ptr 的 use_count", owner.use_count(), 0);
    check_bool("空 safe_ptr 的 operator bool", !static_cast<bool>(owner));
}

// MARK: 2. 对象析构后置空
void test_destroy()
{
    section("2. 运行时：对象析构后所有 safe_ptr 自动置空（嵌套作用域 + std::optional）");

    subject_ptr outer{};
    subject_ptr outer_copy{};
    {
        subject transient{ 5 };
        outer.reset(&transient);
        outer_copy = outer;
        check_int("嵌套作用域内 use_count", outer.use_count(), 2);
        check_bool("嵌套作用域内两个 safe_ptr 都非空", static_cast<bool>(outer) && static_cast<bool>(outer_copy));
    }
    check_bool("对象析构后第一个 safe_ptr 变空", outer.empty());
    check_bool("对象析构后第二个 safe_ptr 变空", outer_copy.empty());
    check_bool("析构后 get() 为 nullptr", outer.get() == nullptr && outer_copy.get() == nullptr);
    check_int("析构后 use_count 归零", outer.use_count(), 0);
    check_bool("析构后 operator bool 为 false", !static_cast<bool>(outer));

    std::optional<subject> slot{};
    slot.emplace(9);
    subject_ptr optional_view{ &*slot };
    check_int("optional 内对象 use_count", optional_view.use_count(), 1);
    slot.reset();
    check_bool("optional.reset() 后 safe_ptr 变空", optional_view.empty());
    slot.emplace(11);
    check_bool("optional 重新构造后旧 safe_ptr 仍为空", optional_view.empty());
    subject_ptr rebound{ &*slot };
    check_int("重新登记新对象", rebound.use_count(), 1);
    check_int("重新登记后可解引用", rebound->value, 11);
}

// MARK: 3. 拷贝 / 移动 / swap / reset
void test_copy_move_swap()
{
    section("3. 运行时：拷贝 / 移动 / swap / reset / = nullptr");

    subject alpha{ 1 };
    subject beta{ 2 };
    subject_ptr left{ &alpha };
    subject_ptr right{ &beta };
    subject_ptr copied{ left };

    check_int("拷贝构造后 alpha 的 use_count", left.use_count(), 2);
    check_bool("拷贝构造指向同一对象", copied.get() == &alpha);

    subject_ptr moved{ std::move(copied) };
    check_bool("移动构造后源为空", copied.empty());
    check_int("移动构造不改变 use_count", left.use_count(), 2);
    check_bool("移动构造后目标接管引用", moved.get() == &alpha);

    subject_ptr assigned{};
    assigned = moved;
    check_int("拷贝赋值后 alpha 的 use_count", left.use_count(), 3);
    assigned = nullptr;
    check_int("operator=(nullptr) 后 alpha 的 use_count", left.use_count(), 2);
    check_bool("operator=(nullptr) 后为空", assigned.empty());

    assigned = std::move(moved);
    check_bool("移动赋值后源为空", moved.empty());
    check_bool("移动赋值后目标非空", assigned.get() == &alpha);

    left.swap(right);
    check_bool("成员 swap 后 left 指向 beta", left.get() == &beta);
    check_bool("成员 swap 后 right 指向 alpha", right.get() == &alpha);
    check_int("成员 swap 后 beta 的 use_count", left.use_count(), 1);
    check_int("成员 swap 后 alpha 的 use_count", right.use_count(), 2);

    utl::swap(left, right);
    check_bool("自由 swap 还原 left", left.get() == &alpha);
    check_bool("自由 swap 还原 right", right.get() == &beta);

    right.reset();
    check_bool("reset() 后为空", right.empty());
    check_bool("reset() 后 beta 无引用", beta.safe_object_is_unreferenced());
    check_int("reset() 后 alpha 的 use_count", left.use_count(), 2);

    left.reset(&alpha);
    check_int("reset(同一裸指针) 不重复登记", left.use_count(), 2);
    left.reset();
    check_int("left.reset() 后 alpha 的 use_count", assigned.use_count(), 1);
    assigned.reset();
    check_bool("全部注销后 alpha 无引用", alpha.safe_object_is_unreferenced());
}

// MARK: 4. 重新指向
void test_repoint()
{
    section("4. 运行时：重新指向另一个对象（旧对象的链上不再有它）");

    std::optional<subject> first_slot{ std::in_place, 10 };
    std::optional<subject> second_slot{ std::in_place, 20 };
    subject_ptr pointer{ &*first_slot };
    subject_ptr watcher{ pointer };

    check_int("重指向前 first 的 use_count", pointer.use_count(), 2);
    pointer = &*second_slot;
    check_int("重指向后 first 的 use_count", watcher.use_count(), 1);
    check_int("重指向后 second 的 use_count", pointer.use_count(), 1);
    check_bool("first 只剩 watcher", first_slot->safe_object_has_unique_reference());
    check_bool("second 已被登记", second_slot->safe_object_has_unique_reference());

    pointer.reset(&*second_slot);
    check_int("reset(同一裸指针) 不重复登记", pointer.use_count(), 1);

    first_slot.reset();
    check_bool("旧对象析构后 watcher 变空", watcher.empty());
    check_bool("旧对象析构不影响已重指向的 pointer", pointer.get() == &*second_slot);
    check_int("已重指向的 pointer 仍可解引用", pointer->value, 20);
}

// MARK: 5. 比较
void test_compare()
{
    section("5. 运行时：与同类 / 裸指针 / nullptr 的比较");

    subject one{ 1 };
    subject two{ 2 };
    subject_ptr p1{ &one };
    subject_ptr p2{ &two };
    subject_ptr same{ &one };
    subject_ptr empty{};

    check_bool("同类 == 同对象", p1 == same);
    check_bool("同类 == 不同对象 为 false", !(p1 == p2));
    check_bool("同类 !=", p1 != p2);
    check_bool("同类 < 为严格全序", (p1 < p2) != (p2 < p1));
    check_bool("<= 与 < 一致", (p1 <= p2) == !(p2 < p1));
    check_bool("> 与 < 互为反向", (p1 > p2) == (p2 < p1));
    check_bool(">= 与 < 一致", (p1 >= p2) == !(p1 < p2));

    check_bool("与裸指针 ==", p1 == &one);
    check_bool("裸指针与 ==", &one == p1);
    check_bool("与裸指针 !=", p1 != &two);
    check_bool("裸指针与 !=", &two != p1);
    check_bool("与裸指针 <", (p1 < &two) == (p1 < p2));
    check_bool("裸指针与 >", (&two > p1) == (p2 > p1));

    check_bool("非空 != nullptr", p1 != nullptr);
    check_bool("非空 == nullptr 为 false", !(p1 == nullptr));
    check_bool("nullptr != 非空", nullptr != p1);
    check_bool("空 == nullptr", empty == nullptr && nullptr == empty);
    check_bool("空 == 空", empty == subject_ptr{});
    check_bool("空与非空严格有序", (empty < p1) != (p1 < empty));
}

// MARK: 6. 契约
void test_contract()
{
    section("6. 运行时：契约（非拥有、对象级引用链、对象拷贝/赋值不搬链）");

    std::optional<subject> origin_slot{ std::in_place, 30 };
    subject_ptr origin_ptr{ &*origin_slot };
    subject copied_object{ *origin_slot };

    check_int("源对象链上的 use_count", origin_ptr.use_count(), 1);
    check_bool("拷贝出的新对象从空链开始", copied_object.safe_object_is_unreferenced());

    subject_ptr copied_ptr{ &copied_object };
    origin_slot.reset();
    check_bool("源对象析构只置空指向它的 safe_ptr", origin_ptr.empty());
    check_bool("指向拷贝对象的 safe_ptr 不受影响", copied_ptr.get() == &copied_object);
    check_int("拷贝对象的值独立", copied_object.value, 30);

    std::optional<subject> lhs_slot{ std::in_place, 1 };
    std::optional<subject> rhs_slot{ std::in_place, 2 };
    subject_ptr rhs_ptr{ &*rhs_slot };
    *lhs_slot = *rhs_slot;
    check_int("对象拷贝赋值后左值", lhs_slot->value, 2);
    check_int("对象拷贝赋值不搬引用链", rhs_ptr.use_count(), 1);
    check_bool("赋值目标仍无引用", lhs_slot->safe_object_is_unreferenced());

    const subject_ptr const_view{ &copied_object };
    check_int("const safe_ptr 的 use_count", const_view.use_count(), 2);
    check_int("const safe_ptr 可解引用", const_view->value, 30);
    check_bool("const safe_ptr 可比较", const_view == &copied_object);

    printf("  非拥有：safe_ptr 不 delete、不计数，只登记/注销，对象生命周期由外部决定\n");
    printf("  线程不安全：指向同一对象的 safe_ptr 不得跨线程并发登记/注销\n");
    printf("  引用链是对象级的：对象拷贝/移动后新对象从空链开始，不继承旧链\n");
    printf("  空指针上的 operator* / operator-> 为 UB；登记/注销期间销毁对象为 UB\n");
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_20_safe_ptr: 无分配的 weak_ptr 替代品（对象内侵入式链表，析构即置空）%s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(safe_ptr<subject>) = %zu, sizeof(safe_object<subject>) = %zu, sizeof(subject) = %zu\n",
        sizeof(subject_ptr), sizeof(utl::safe_object<subject>), sizeof(subject)
    );
    printf("  constexpr 用例已在编译期通过（登记 / 析构置空 / 重指向 / swap）\n");

    test_register_and_observe();
    test_destroy();
    test_copy_move_swap();
    test_repoint();
    test_compare();
    test_contract();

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
