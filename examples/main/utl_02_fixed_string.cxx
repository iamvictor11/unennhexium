// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_02_fixed_string —— 检验 kawaii::utl::fixed_string 系列（basic_fixed_string_t）
//
//   1. 编译期不变量与 constexpr 断言
//   2. 与 std::string_view 互操作
//   3. std::format 互操作
//   4. 运行时：insert / erase / resize / pop_back
//   5. 运行时：at / copy / compare / find / swap / operator+
//   6. 运行时：starts_with / ends_with / contains
//   7. 五种字符类型别名
//   8. 新增 std 接口：迭代器版 insert/erase、replace、find_*_of、resize_and_overwrite、ranges

#include "kua.hxx"
#include "kawaii/etc/kawaii_etc_ansi.hxx"
#include "kawaii/utl/kawaii_utl_fixed_string.hxx"
#include "kawaii/utl/kawaii_utl_fixed_string_format.hxx"
#include <array>
#include <cstddef>
#include <cstdio>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <version>
#if defined(__cpp_lib_format)
#include <format>
#endif

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

template <std::size_t N> using fixed_string    = utl::fixed_string<N>;
template <std::size_t N> using fixed_wstring   = utl::fixed_wstring<N>;
template <std::size_t N> using fixed_u8string  = utl::fixed_u8string<N>;
template <std::size_t N> using fixed_u16string = utl::fixed_u16string<N>;
template <std::size_t N> using fixed_u32string = utl::fixed_u32string<N>;

// MARK: 编译期不变量
static_assert(std::is_same_v<fixed_string<8>::value_type, char>);
static_assert(std::is_same_v<fixed_string<8>::traits_type, std::char_traits<char> >);
static_assert(std::is_same_v<fixed_string<8>::size_type, std::size_t>);
static_assert(std::is_same_v<fixed_string<8>::difference_type, std::ptrdiff_t>);
static_assert(std::is_same_v<fixed_string<8>::iterator, char*>);
static_assert(std::is_same_v<fixed_string<8>::const_iterator, const char*>);
static_assert(std::is_same_v<fixed_string<8>::reverse_iterator, std::reverse_iterator<char*> >);
static_assert(std::is_same_v<fixed_string<8>::string_view_type, std::string_view>);
static_assert(std::is_same_v<fixed_string<8>::allocator_type, std::allocator<char> >);
static_assert(std::is_trivially_copyable_v<fixed_string<8> >);
static_assert(fixed_string<8>::npos == static_cast<std::size_t>(-1));
static_assert(fixed_string<8>{}.capacity() == 8);
static_assert(fixed_string<8>{}.max_size() == 8);
static_assert(fixed_string<8>{}.empty());
static_assert(sizeof(fixed_string<8>) >= 9 * sizeof(char) + sizeof(std::size_t));
static_assert(std::is_same_v<fixed_wstring<8>::value_type, wchar_t>);
static_assert(std::is_same_v<fixed_u8string<8>::value_type, char8_t>);
static_assert(std::is_same_v<fixed_u16string<8>::value_type, char16_t>);
static_assert(std::is_same_v<fixed_u32string<8>::value_type, char32_t>);

// MARK: 编译期用例
namespace
{
constexpr bool constexpr_char_ops() noexcept
{
    fixed_string<8> s;
    if (!s.empty() || s.size() != 0 || s.capacity() != 8 || s.max_size() != 8)
        return false;
    if (s.data() != s.c_str() || s.c_str()[0] != '\0')
        return false;
    s = "kawaii";
    if (s.size() != 6 || s.length() != 6 || s != "kawaii" || s.c_str()[6] != '\0')
        return false;
    if (s.front() != 'k' || s.back() != 'i' || s[1] != 'a' || s.at(2) != 'w')
        return false;
    s.append("!!");
    if (s.size() != 8 || s != "kawaii!!" || !s.ends_with("!!"))
        return false;
    if (s.find("wai") != 2 || s.find('k') != 0 || s.rfind('i') != 5 || s.find_first_of('a') != 1)
        return false;
    if (!s.contains("wai") || !s.contains('k') || s.contains('z'))
        return false;
    const fixed_string<8> sub = s.substr(1, 4);
    if (sub != "awai" || sub.size() != 4)
        return false;
    if (s.compare(0, 6, "kawaii") != 0 || s.compare("kawaii!!") != 0)
        return false;
    if (s.compare(0, 3, "kawaii!!", 0, 3) != 0)
        return false;
    s.assign(3, 'x');
    if (s != "xxx")
        return false;
    s = std::string_view{ "view" };
    if (s != "view")
        return false;
    s.assign("assign");
    if (s != "assign" || s.size() != 6)
        return false;
    s = 'Z';
    return s == "Z" && s.size() == 1;
}

constexpr bool constexpr_wide_ops() noexcept
{
    fixed_u16string<8> s(u"kawaii");
    s.append(u"!!");
    if (s.size() != 8 || s != u"kawaii!!")
        return false;
    if (s.find(u"wai") != 2 || s.find(u'a') != 1 || s.rfind(u'i') != 5)
        return false;
    const fixed_u16string<8> sub = s.substr(2, 3);
    if (sub != u"wai")
        return false;
    return s.compare(0, 6, u"kawaii") == 0;
}

constexpr bool constexpr_editing_ops() noexcept
{
    fixed_string<8> s{ "abcd" };
    s.insert(2, "XY");
    if (s != "abXYcd")
        return false;
    s.erase(1, 2);
    if (s != "aYcd")
        return false;
    s.resize(7, '_');
    if (s.size() != 7 || s != "aYcd___")
        return false;
    s.pop_back();
    if (s != "aYcd__")
        return false;
    s.push_back('!');
    return s == "aYcd__!";
}

constexpr bool constexpr_concat() noexcept
{
    const fixed_string<4> a{ "ab" };
    const fixed_string<4> b{ "cd" };
    const fixed_string<8> c = a + b;
    if (c != "abcd" || c.size() != 4 || c.capacity() != 8)
        return false;
    return (a <=> b) < 0 && (a != b) && (a == fixed_string<4>{ "ab" });
}

constexpr bool constexpr_std_ops() noexcept
{
    fixed_string<16> s{ "abcdef" };
    s.insert(s.begin() + 1, 'X');
    if (s != "aXbcdef")
        return false;
    s.erase(s.begin() + 1);
    if (s != "abcdef")
        return false;
    s.replace(1, 3, "YZ");
    if (s != "aYZef")
        return false;
    s.replace(s.begin(), s.begin() + 2, "Q");
    if (s != "QZef")
        return false;
    if (s.find_last_of("Zf") != 3 || s.find_first_not_of("Q") != 1 || s.find_last_not_of("f") != 2)
        return false;
    s.resize_and_overwrite(2, [](char* p, const std::size_t n)
    {
        p[0] = 'o';
        p[1] = 'k';
        return n;
    });
    if (s != "ok" || s.size() != 2)
        return false;
    const fixed_string<16> initials{ 'h', 'i' };
    if (initials != "hi")
        return false;
    fixed_string<16> t;
    t.assign_range(std::string_view{ "uv" });
    t.append_range(std::string_view{ "wx" });
    t.insert_range(t.begin() + 1, std::string_view{ "_" });
    return t == "u_vwx";
}

static_assert(constexpr_char_ops());
static_assert(constexpr_wide_ops());
static_assert(constexpr_editing_ops());
static_assert(constexpr_concat());
static_assert(constexpr_std_ops());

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

template <typename S>
std::string text_of(const S& s)
{
    return std::string(s.data(), s.size());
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

void check_text(const char* label, const std::string& got, const std::string& want)
{
    record(got == want, label);
    printf("got \"%s\" want \"%s\"\n", got.c_str(), want.c_str());
}

template <typename F>
void check_throws(const char* label, F&& fn)
{
    bool threw = false;
    try { fn(); }
    catch (const std::length_error&) { threw = true; }
    catch (const std::out_of_range&) { threw = true; }
    record(threw, label);
    printf("got %s\n", threw ? "threw" : "no throw");
}

void test_constexpr_results()
{
    section("1. 编译期不变量与 constexpr 断言");
    check_bool("constexpr 字符用例可用", constexpr_char_ops());
    check_bool("constexpr 宽字符用例可用", constexpr_wide_ops());
    check_bool("constexpr insert/erase/resize 可用", constexpr_editing_ops());
    check_bool("constexpr operator+ 与比较可用", constexpr_concat());
    check_bool("constexpr 新增 std 接口可用", constexpr_std_ops());
    check_size("capacity() == N", fixed_string<8>{}.capacity(), 8);
    check_size("max_size() == N", fixed_string<8>{}.max_size(), 8);
}

void test_string_view()
{
    section("2. 与 std::string_view 互操作");
    const std::string_view source{ "hello kawaii" };
    const fixed_string<16> s{ source };
    check_size("string_view 构造 size()", s.size(), 12);
    check_text("string_view 构造内容", text_of(s), "hello kawaii");
    const std::string_view view = s;
    check_size("隐式转换到 string_view", view.size(), 12);
    check_bool("string_view == fixed", view == s);
    check_bool("fixed == string_view", s == view);
    check_bool("fixed < string_view", s < std::string_view{ "z" });
    check_size("find(string_view)", s.find(std::string_view{ "kawaii" }), 6);
    check_size("rfind(string_view)", s.rfind(std::string_view{ "l" }), 3);
    check_bool("contains(string_view)", s.contains(std::string_view{ "wai" }));
    check_bool("starts_with(string_view)", s.starts_with(std::string_view{ "hello" }));
}

void test_format()
{
#if defined(__cpp_lib_format)
    section("3. std::format 互操作");
    const fixed_string<16> s{ "kawaii" };
    check_text("format(\"{}\")", std::format("{}", s), "kawaii");
    check_text("format(\"{:>10}\")", std::format("{:>10}", s), "    kawaii");
    check_text("format(\"{:*^10}\")", std::format("{:*^10}", s), "**kawaii**");
#else
    section("3. std::format 互操作");
    printf("  当前标准库未提供 __cpp_lib_format，跳过 std::format 用例。\n");
#endif
}

void test_modifiers()
{
    section("4. 运行时：insert / erase / resize / pop_back");
    fixed_string<16> s{ "kawaii" };
    s.insert(6, "!!");
    check_text("insert(pos, const CharT*)", text_of(s), "kawaii!!");
    // 字面量 0 同时是空指针常量，会与迭代器版 insert 歧义，这里显式给 size_type 走 pos 版
    s.insert(std::size_t{ 0 }, 2, '>');
    check_text("insert(pos, count, ch)", text_of(s), ">>kawaii!!");
    s.insert(2, std::string_view{ "utl:" });
    check_text("insert(pos, string_view)", text_of(s), ">>utl:kawaii!!");
    s.insert(0, fixed_string<4>{ "ab" });
    check_text("insert(pos, 其它长度同字符类型)", text_of(s), "ab>>utl:kawaii!!");
    s.erase(0, 2);
    check_text("erase(pos, n)", text_of(s), ">>utl:kawaii!!");
    s.erase(5, 1);
    check_text("erase 单字符", text_of(s), ">>utlkawaii!!");
    s.resize(6);
    check_text("resize(n) 变小", text_of(s), ">>utlk");
    s.resize(9, '?');
    check_text("resize(n, c) 变大", text_of(s), ">>utlk???");
    s.pop_back();
    check_text("pop_back", text_of(s), ">>utlk??");
    s.push_back('!');
    check_text("push_back", text_of(s), ">>utlk?" "?!");

    fixed_string<16> t{ "xy" };
    t.insert(1, t.begin(), t.end());
    check_text("insert(pos, first, last)", text_of(t), "xxyy");
    check_size("insert 后 size()", t.size(), 4);
}

void test_compare_swap_concat()
{
    section("5. 运行时：at / copy / compare / find / swap / operator+");
    fixed_string<16> s{ "kawaii" };
    check_bool("at(0)", s.at(0) == 'k');
    check_bool("at(size() - 1)", s.at(s.size() - 1) == 'i');
    check_throws("at(size()) 抛 out_of_range", [&s] { (void)s.at(s.size()); });
    check_throws("const at 越界抛 out_of_range", [&s] { (void)std::as_const(s).at(s.size() + 1); });

    char buffer[4]{};
    const std::size_t copied = s.copy(buffer, 3);
    check_size("copy(CharT*, n) 返回长度", copied, 3);
    check_bool("copy 内容", buffer[0] == 'k' && buffer[1] == 'a' && buffer[2] == 'w');

    check_bool("compare(const CharT*) 相等", s.compare("kawaii") == 0);
    check_bool("compare 小于", s.compare("kawaiix") < 0);
    check_bool("compare 大于", s.compare("abc") > 0);
    check_bool("compare(pos, n, string_view)", s.compare(0, 3, std::string_view{ "kaw" }) == 0);
    check_int("compare(pos1, n1, sv, pos2, n2)",
        s.compare(0, 3, std::string_view{ "kawaii" }, 0, 3), 0);

    check_size("find(CharT)", s.find('w'), 2);
    check_size("find(string_view)", s.find(std::string_view{ "ai" }), 3);
    check_size("rfind(CharT)", s.rfind('i'), 5);
    check_size("find_first_of(CharT)", s.find_first_of('a'), 1);
    check_size("find 未命中返回 npos", s.find('z'), fixed_string<16>::npos);

    fixed_string<16> a{ "kawaii" };
    fixed_string<16> b{ "utl" };
    swap(a, b);
    check_text("swap(a, b) 后 a", text_of(a), "utl");
    check_text("swap(a, b) 后 b", text_of(b), "kawaii");

    const fixed_string<4> x{ "ab" };
    const fixed_string<4> y{ "cd" };
    const fixed_string<8> z = x + y;
    check_text("operator+（同类型）", text_of(z), "abcd");
    const std::string joined = x + "!";
    check_text("operator+（同类型 + const CharT*）", joined, "ab!");
    const std::string prefixed = "!" + x;
    check_text("operator+（const CharT* + 同类型）", prefixed, "!ab");
    check_bool("operator==（同类型）", x == fixed_string<4>{ "ab" });
    check_bool("operator<=>（同类型）", (x <=> y) < 0);
    check_bool("operator==（string_view）", x == std::string_view{ "ab" });
    check_bool("operator<（const CharT*）", x < "b");
}

void test_predicates()
{
    section("6. 运行时：starts_with / ends_with / contains");
    fixed_string<16> s{ "kawaii utl" };
    check_bool("starts_with(const CharT*)", s.starts_with("kawaii"));
    check_bool("starts_with(char)", s.starts_with('k'));
    check_bool("starts_with(string_view)", s.starts_with(std::string_view{ "kaw" }));
    check_bool("ends_with(const CharT*)", s.ends_with("utl"));
    check_bool("ends_with(char)", s.ends_with('l'));
    check_bool("ends_with(string_view)", s.ends_with(std::string_view{ "i utl" }));
    check_bool("contains(const CharT*)", s.contains("wai"));
    check_bool("contains(char)", s.contains(' '));
    check_bool("contains(string_view)", s.contains(std::string_view{ "i u" }));
    check_bool("contains 空串", fixed_string<16>{}.contains(""));
    check_bool("starts_with 超长串为 false", !s.starts_with("kawaii utl!!"));
}

void test_aliases()
{
    section("7. 五种字符类型别名");
    const fixed_wstring<8> w{ L"wide" };
    check_size("fixed_wstring<8>::size()", w.size(), 4);
    check_bool("fixed_wstring<8> == L\"wide\"", w == L"wide");
    const fixed_u8string<8> u8{ u8"utf8" };
    check_size("fixed_u8string<8>::size()", u8.size(), 4);
    check_bool("fixed_u8string<8> == u8\"utf8\"", u8 == u8"utf8");
    const fixed_u16string<8> u16{ u"utf16" };
    check_size("fixed_u16string<8>::size()", u16.size(), 5);
    check_bool("fixed_u16string<8>::front()", u16.front() == u'u');
    const fixed_u32string<8> u32{ U"utf32" };
    check_size("fixed_u32string<8>::size()", u32.size(), 5);
    check_bool("fixed_u32string<8>::back()", u32.back() == U'2');
}

void test_std_interfaces()
{
    section("8. 新增 std 接口：迭代器版 insert/erase、replace、find_*_of、resize_and_overwrite、ranges");
    fixed_string<24> s{ "abcdef" };
    s.insert(s.begin() + 3, 'X');
    check_text("insert(iterator, ch)", text_of(s), "abcXdef");
    s.insert(s.begin() + 3, 2, '-');
    check_text("insert(iterator, count, ch)", text_of(s), "abc--Xdef");
    const fixed_string<4> tail{ "!!" };
    s.insert(s.begin(), tail.begin(), tail.end());
    check_text("insert(iterator, first, last)", text_of(s), "!!abc--Xdef");
    s.erase(s.begin(), s.begin() + 2);
    check_text("erase(first, last)", text_of(s), "abc--Xdef");
    s.erase(s.begin() + 3);
    check_text("erase(iterator)", text_of(s), "abc-Xdef");

    s.replace(3, 1, "++");
    check_text("replace(pos, n, str)", text_of(s), "abc++Xdef");
    s.replace(s.begin(), s.begin() + 3, "A");
    check_text("replace(first, last, str)", text_of(s), "A++Xdef");
    s.replace(1, 2, 2, 'z');
    check_text("replace(pos, n, n2, ch)", text_of(s), "AzzXdef");
    s.replace(0, 1, fixed_string<24>{ "ab" }, 1, 1);
    check_text("replace(pos, n, str, pos2, n2)", text_of(s), "bzzXdef");

    check_size("find_last_of(string_view)", s.find_last_of(std::string_view{ "zX" }), 3);
    check_size("find_last_of(char)", s.find_last_of('z'), 2);
    check_size("find_first_not_of(const CharT*)", s.find_first_not_of("bz"), 3);
    check_size("find_last_not_of(char)", s.find_last_not_of('f'), 5);

    fixed_string<16> w{ "0123456789" };
    w.resize_and_overwrite(4, [](char* p, const std::size_t n)
    {
        p[0] = 'k';
        p[1] = 'a';
        p[2] = 'w';
        (void)n;
        return std::size_t{ 3 };
    });
    check_text("resize_and_overwrite", text_of(w), "kaw");
    check_size("resize_and_overwrite 后 size()", w.size(), 3);

    const fixed_string<8> initials{ 'i', 'l' };
    check_text("initializer_list 构造", text_of(initials), "il");

    fixed_string<16> r;
    r.assign_range(std::string_view{ "abc" });
    check_text("assign_range(string_view)", text_of(r), "abc");
    r.append_range(std::array<char, 2>{ 'd', 'e' });
    check_text("append_range(array)", text_of(r), "abcde");
    r.insert_range(r.begin() + 1, std::string_view{ "_" });
    check_text("insert_range(iterator, string_view)", text_of(r), "a_bcde");
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_02_fixed_string: fixed_string 系列的 constexpr 支持与 std::basic_string 风格接口 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(fixed_string<8>) = %zu, sizeof(fixed_string<32>) = %zu\n",
        sizeof(fixed_string<8>), sizeof(fixed_string<32>)
    );

    test_constexpr_results();
    test_string_view();
    test_format();
    test_modifiers();
    test_compare_swap_concat();
    test_predicates();
    test_aliases();
    test_std_interfaces();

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
