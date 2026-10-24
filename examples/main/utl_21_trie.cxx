// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)

// utl_21_trie —— 检验 kawaii::utl::trie / trie<void> 的双数组字典树、前缀查询、值槽、自动 rebuild 与拷贝/移动
//
//   1. insert / search / contains / empty / operator[] / size
//   2. 前缀 with（有 / 无 / 前缀本身是键 / 前缀长于所有键）
//   3. get / set / emplace
//   4. erase（存在 / 不存在 / 删除后 with 的变化）
//   5. 触发 rebuild（跨越初始容量后所有键与值仍正确）
//   6. clear
//   7. 键里含 '\0'
//   8. 前缀遍历 for_each_with_prefix 与 keys / keys_with_prefix
//   9. 最长前缀匹配 longest_prefix_of
//  10. erase_with_prefix
//  11. 拷贝 / 移动 / swap / == / != / <=>
//  12. constexpr 用例（函数内构造 - 插入 - 查询 - 销毁）
//  13. 契约：get 不存在的键为 assert + UB（仅说明，不执行）

#include "kua.hxx"
#include kawaii_etc_ansi
#include kawaii_utl_trie
#include <cstdio>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace utl  = kawaii::utl;
namespace ansi = kawaii::ansi;

namespace
{
constexpr bool constexpr_trie_ops()
{
    {
        utl::trie<int> trie;
        trie.insert("one", 1);
        trie.set("two", 2);
        trie["three"] = 3;
        trie.emplace("four", 4);
        trie.set("", 0);
        if (trie.empty() || trie.size() != 5)
            return false;
        if (!trie.search("one") || !trie.contains("two") || !trie.contains("three"))
            return false;
        if (trie["three"] != 3 || trie.get("two") != 2 || trie.get("four") != 4 || trie.get("") != 0)
            return false;
        if (!trie.with("t") || trie.with("z") || !trie.with("thr") || !trie.with(""))
            return false;
        trie.erase("two");
        if (trie.search("two") || trie.with("tw"))
            return false;
    }
    {
        utl::trie<void> keys;
        keys.insert("alpha");
        keys.insert("alpine");
        if (!keys["alpha"] || keys["beta"] || !keys.with("alp"))
            return false;
        keys.erase("alpha");
        if (keys.search("alpha") || !keys.with("alp"))
            return false;
        keys.clear();
        if (!keys.empty())
            return false;
    }
    return true;
}

constexpr bool constexpr_trie_views()
{
    {
        utl::trie<int> trie;
        trie.set("a", 1);
        trie.set("ab", 2);
        trie.set("b", 3);
        if (trie.size() != 3)
            return false;
        {
            const std::vector<std::string> all = trie.keys();
            if (all.size() != 3 || all[0] != "a" || all[1] != "ab" || all[2] != "b")
                return false;
        }
        {
            const std::vector<std::string> prefixed = trie.keys_with_prefix("a");
            if (prefixed.size() != 2 || prefixed[0] != "a" || prefixed[1] != "ab")
                return false;
        }
        int sum = 0;
        trie.for_each_with_prefix("a", [&](std::string_view, const int& value) { sum += value; });
        if (sum != 3)
            return false;
        if (trie.longest_prefix_of("abc") != "ab")
            return false;
        if (trie.erase_with_prefix("a") != 2 || trie.size() != 1 || !trie.search("b"))
            return false;
        {
            utl::trie<int> copy{ trie };
            if (copy != trie)
                return false;
            utl::trie<int> moved{ std::move(copy) };
            if (moved.size() != 1 || !copy.empty() || copy.size() != 0)
                return false;
            copy.set("c", 4);
            if (copy.size() != 1 || copy.get("c") != 4 || moved.get("b") != 3)
                return false;
        }
    }
    return true;
}

static_assert(constexpr_trie_ops());
static_assert(constexpr_trie_views());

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

void test_core_ops()
{
    section("1. insert / search / contains / empty / operator[] / size");
    utl::trie<int> trie;
    check_bool("新容器 empty()", trie.empty());
    check_int("新容器 size()", trie.size(), 0);
    check_bool("未插入键 search / contains 为 false", !trie.search("apple") && !trie.contains("apple"));
    trie.insert("apple", 1);
    check_bool("insert 后 search / contains", trie.search("apple") && trie.contains("apple"));
    check_bool("insert 后 empty() 为 false", !trie.empty());
    trie["banana"] = 2;
    check_int("operator[] 创建并赋值", trie["banana"], 2);
    trie["cherry"];
    check_int("operator[] 值初始化为 0", trie.get("cherry"), 0);
    trie["apple"] = 10;
    check_int("operator[] 覆盖已有值", trie.get("apple"), 10);
    check_int("size() 按唯一键计数", trie.size(), 3);
    const utl::trie<int>& const_trie = trie;
    check_int("const operator[] 读取", const_trie["banana"], 2);

    utl::trie<void> keys;
    check_bool("trie<void> 新容器 empty()", keys.empty());
    keys.insert("alpha");
    check_bool("trie<void> insert / search / operator[]", keys.search("alpha") && keys["alpha"]);
    keys.insert("alpha");
    check_bool("trie<void> 重复 insert 仍存在", keys.contains("alpha") && !keys.empty());
    check_int("trie<void> size()", keys.size(), 1);
    check_bool("trie<void> 未插入键为 false", !keys["beta"]);
}

void test_prefix()
{
    section("2. 前缀 with（有 / 无 / 前缀本身是键 / 前缀长于所有键）");
    utl::trie<int> trie;
    trie.insert("car", 1);
    trie.insert("cart", 2);
    trie.insert("care", 3);
    trie.insert("dog", 4);
    check_bool("with(\"c\") 有后代", trie.with("c"));
    check_bool("with(\"car\") 前缀本身是键", trie.with("car") && trie.search("car"));
    check_bool("with(\"cart\") 本身是键", trie.with("cart") && trie.search("cart"));
    check_bool("with(\"ca\") 有后代", trie.with("ca"));
    check_bool("with(\"cat\") 无后代", !trie.with("cat"));
    check_bool("with(\"cartoon\") 长于所有键", !trie.with("cartoon"));
    check_bool("with(\"\") 根有后代", trie.with(""));
    check_bool("with(\"dog\") / with(\"do\")", trie.with("dog") && trie.with("do"));
    check_bool("with(\"dogs\") 长于键", !trie.with("dogs"));
}

void test_value_ops()
{
    section("3. get / set / emplace");
    utl::trie<int> trie;
    trie.set("a", 1);
    check_int("set 创建键", trie.get("a"), 1);
    trie.set("a", 3);
    check_int("set 覆盖已有键", trie.get("a"), 3);
    trie.emplace("b", 42);
    check_int("emplace 创建键", trie.get("b"), 42);
    trie.emplace("b", 7);
    check_int("emplace 重建已有值", trie.get("b"), 7);

    utl::trie<std::string> names;
    names.emplace("greet", 3, 'x');
    check_bool("emplace(args...) 就地构造 string", names.get("greet") == "xxx");
    names.set("name", "kawaii");
    check_bool("string set / get", names.get("name") == "kawaii");
    const utl::trie<std::string>& const_names = names;
    check_bool("const get", const_names.get("greet") == "xxx");
}

void test_erase()
{
    section("4. erase（存在 / 不存在 / 删除后 with 的变化）");
    utl::trie<int> trie;
    trie.insert("a", 1);
    trie.insert("ab", 2);
    trie.insert("abc", 3);
    trie.erase("ab");
    check_bool("erase 删除键本身", !trie.search("ab"));
    check_bool("erase 后 with(\"ab\") 因后代仍为 true", trie.with("ab"));
    check_bool("erase 不影响其它键", trie.search("a") && trie.search("abc") && trie.get("abc") == 3);
    check_int("erase 后 size()", trie.size(), 2);
    trie.erase("abc");
    check_bool("删除最后一个后代后 with(\"ab\") 为 false", !trie.with("ab"));
    trie.erase("missing");
    check_bool("erase 不存在的键无操作", trie.search("a") && !trie.search("missing"));
    trie.erase("a");
    check_bool("删光后 empty()", trie.empty() && !trie.with(""));

    utl::trie<void> keys;
    keys.insert("x");
    keys.erase("x");
    check_bool("trie<void> erase", !keys.search("x") && keys.empty());
    keys.insert("y");
    keys.erase("y");
    keys.erase("y");
    check_bool("trie<void> 重复 erase 无操作", keys.empty());
}

void test_rebuild()
{
    section("5. 触发 rebuild（跨越初始容量后全部键与值仍正确）");
    constexpr int count = 300;
    utl::trie<int> trie;
    for (int i = 0; i < count; ++i)
        trie.insert("key_" + std::to_string(i), i * 3 + 1);
    bool all_values_ok = true;
    for (int i = 0; i < count; ++i)
    {
        const std::string key = "key_" + std::to_string(i);
        if (!trie.search(key) || trie.get(key) != i * 3 + 1)
        {
            all_values_ok = false;
            break;
        }
    }
    check_bool("300 个键重建后全部可查且值正确", all_values_ok);
    check_bool("重建后 with 与否定查询", trie.with("key_") && !trie.with("key_z") && !trie.search("key_9999"));
    check_int("重建后抽查 get", trie.get("key_299"), 299 * 3 + 1);
    trie.insert("key_extra", -1);
    check_int("重建后继续插入", trie.get("key_extra"), -1);
    check_int("重建后 size()", trie.size(), count + 1);
    trie.erase("key_0");
    check_bool("重建后 erase 生效", !trie.search("key_0"));
    check_int("重建后 erase 后 size()", trie.size(), count);

    utl::trie<void> keys;
    for (int i = 0; i < count; ++i)
        keys.insert("k" + std::to_string(i));
    bool all_keys_ok = true;
    for (int i = 0; i < count; ++i)
    {
        if (!keys.search("k" + std::to_string(i)))
        {
            all_keys_ok = false;
            break;
        }
    }
    check_bool("trie<void> 300 个键重建后全部可查", all_keys_ok);
    check_int("trie<void> 重建后 size()", keys.size(), count);
}

void test_clear()
{
    section("6. clear");
    utl::trie<int> trie;
    trie.insert("one", 1);
    trie.insert("two", 2);
    trie.clear();
    check_bool("clear 后 empty 且查询失败", trie.empty() && !trie.search("one") && !trie.with(""));
    check_int("clear 后 size()", trie.size(), 0);
    trie.insert("three", 3);
    check_int("clear 后可继续插入", trie.get("three"), 3);

    utl::trie<void> keys;
    keys.insert("alpha");
    keys.clear();
    check_bool("trie<void> clear", keys.empty() && !keys.search("alpha"));
}

void test_embedded_null()
{
    section("7. 键包含 '\\0'");
    const std::string_view a{ "a", 1 };
    const std::string_view a0{ "a\0", 2 };
    const std::string_view a0b{ "a\0b", 3 };
    const std::string_view a0bb{ "a\0b\0", 4 };
    const std::string_view a0d{ "a\0d", 3 };
    utl::trie<int> trie;
    trie.insert(a, 1);
    trie.insert(a0, 2);
    trie.insert(a0b, 3);
    check_bool("含 '\\0' 的键可插入查询", trie.search(a) && trie.search(a0) && trie.search(a0b));
    check_bool("含 '\\0' 的键值正确", trie.get(a) == 1 && trie.get(a0) == 2 && trie.get(a0b) == 3);
    check_bool("显式长度区分 a / a\\0 / a\\0b", !trie.search(a0bb));
    check_bool("含 '\\0' 的 with", trie.with(a) && trie.with(a0) && !trie.with(a0d));
    const std::vector<std::string> all = trie.keys();
    check_bool(
        "keys() 保留内嵌 '\\0' 并按字节序",
        all.size() == 3 && all[0] == std::string(a) && all[1] == std::string(a0) && all[2] == std::string(a0b)
    );
}

void test_prefix_iteration()
{
    section("8. 前缀遍历 for_each_with_prefix 与 keys / keys_with_prefix");
    utl::trie<int> trie;
    trie.set("car", 1);
    trie.set("cart", 2);
    trie.set("care", 3);
    trie.set("dog", 4);
    const std::vector<std::string> all = trie.keys();
    check_bool(
        "keys() 按字节序",
        all.size() == 4 && all[0] == "car" && all[1] == "care" && all[2] == "cart" && all[3] == "dog"
    );
    const std::vector<std::string> prefixed = trie.keys_with_prefix("car");
    check_bool(
        "keys_with_prefix(\"car\") 含前缀本身",
        prefixed.size() == 3 && prefixed[0] == "car" && prefixed[1] == "care" && prefixed[2] == "cart"
    );
    check_bool("keys_with_prefix(\"cat\") 为空", trie.keys_with_prefix("cat").empty());

    int count = 0;
    int sum = 0;
    std::string first_key;
    trie.for_each_with_prefix("car", [&](std::string_view key, const int& value) {
        if (first_key.empty())
            first_key = std::string{ key };
        ++count;
        sum += value;
    });
    check_int("for_each_with_prefix 访问键数", count, 3);
    check_int("for_each_with_prefix 值和", sum, 6);
    check_bool("回调收到完整键（含前缀）", first_key == "car");

    int visited = 0;
    trie.for_each_with_prefix("", [&](std::string_view, const int&) { ++visited; });
    check_int("空前缀遍历全部键", visited, 4);
    int missing = 0;
    trie.for_each_with_prefix("cat", [&](std::string_view, const int&) { ++missing; });
    check_int("不存在的子前缀不访问", missing, 0);

    utl::trie<void> keys;
    keys.insert("ap");
    keys.insert("apple");
    keys.insert("banana");
    const std::vector<std::string> void_keys = keys.keys();
    check_bool(
        "trie<void> keys()", void_keys.size() == 3 && void_keys[0] == "ap" && void_keys[1] == "apple" &&
            void_keys[2] == "banana"
    );
    const std::vector<std::string> void_prefixed = keys.keys_with_prefix("app");
    check_bool(
        "trie<void> keys_with_prefix", void_prefixed.size() == 1 && void_prefixed[0] == "apple"
    );
    int void_count = 0;
    keys.for_each_with_prefix("ap", [&](std::string_view) { ++void_count; });
    check_int("trie<void> for_each_with_prefix", void_count, 2);
}

void test_longest_prefix()
{
    section("9. 最长前缀匹配 longest_prefix_of");
    utl::trie<int> trie;
    trie.set("a", 1);
    trie.set("ab", 2);
    trie.set("abc", 3);
    trie.set("car", 4);
    check_bool("longest_prefix_of(\"abcdef\") == \"abc\"", trie.longest_prefix_of("abcdef") == "abc");
    check_bool("longest_prefix_of(\"abx\") == \"ab\"", trie.longest_prefix_of("abx") == "ab");
    check_bool("longest_prefix_of(\"ax\") == \"a\"", trie.longest_prefix_of("ax") == "a");
    check_bool("longest_prefix_of(\"car\") == \"car\"", trie.longest_prefix_of("car") == "car");
    check_bool("longest_prefix_of(\"dog\") 无命中为空", trie.longest_prefix_of("dog").empty());
    check_bool("longest_prefix_of(\"\") 为空", trie.longest_prefix_of("").empty());
    const std::string_view haystack{ "abcdef" };
    const std::string_view hit = trie.longest_prefix_of(haystack);
    check_bool("返回 text 的前缀视图（同一段内存）", hit.data() == haystack.data() && hit.size() == 3);

    utl::trie<void> keys;
    keys.insert("ab");
    keys.insert("abcd");
    check_bool(
        "trie<void> longest_prefix_of",
        keys.longest_prefix_of("abcde") == "abcd" && keys.longest_prefix_of("abz") == "ab" &&
            keys.longest_prefix_of("zzz").empty()
    );
}

void test_erase_with_prefix()
{
    section("10. erase_with_prefix");
    utl::trie<int> trie;
    trie.set("car", 1);
    trie.set("cart", 2);
    trie.set("care", 3);
    trie.set("dog", 4);
    trie.set("dogs", 5);
    check_int("erase_with_prefix(\"car\") 返回删除数", trie.erase_with_prefix("car"), 3);
    check_bool(
        "前缀下的键被删", !trie.search("car") && !trie.search("cart") && !trie.search("care") && !trie.with("car")
    );
    check_int("erase_with_prefix 后 size()", trie.size(), 2);
    check_bool("其它前缀不受影响", trie.search("dog") && trie.get("dogs") == 5);
    check_int("erase_with_prefix(\"dog\")", trie.erase_with_prefix("dog"), 2);
    check_bool("全部删除后 empty / keys 为空", trie.empty() && trie.keys().empty());
    check_int("erase_with_prefix 不存在前缀返回 0", trie.erase_with_prefix("zzz"), 0);

    utl::trie<void> keys;
    keys.insert("x");
    keys.insert("xy");
    keys.insert("xz");
    keys.insert("y");
    check_int("trie<void> erase_with_prefix", keys.erase_with_prefix("x"), 3);
    check_bool("trie<void> 剩余 y", keys.size() == 1 && keys.search("y") && !keys.with("x"));
}

void test_copy_move()
{
    section("11. 拷贝 / 移动 / swap / == / != / <=>");
    utl::trie<int> source;
    source.set("one", 1);
    source.set("two", 2);
    source.set("three", 3);

    utl::trie<int> copy{ source };
    check_bool(
        "拷贝构造：键值完整",
        copy.size() == 3 && copy.get("one") == 1 && copy.get("two") == 2 && copy.get("three") == 3
    );
    copy.set("four", 4);
    source.set("five", 5);
    source.set("one", 11);
    check_bool(
        "深拷贝：结构互不影响",
        copy.search("four") && !source.search("four") && source.search("five") && !copy.search("five")
    );
    check_bool("深拷贝：值互不影响", copy.get("one") == 1 && source.get("one") == 11);

    utl::trie<int> assigned;
    assigned.set("old", 9);
    assigned = source;
    check_bool(
        "拷贝赋值：替换旧内容",
        assigned.size() == source.size() && assigned.get("one") == 11 && assigned.get("five") == 5 &&
            !assigned.search("old")
    );
    utl::trie<int>& assigned_alias = assigned;
    assigned = assigned_alias;
    check_bool("拷贝赋值：自赋值安全", assigned.size() == source.size() && assigned.get("two") == 2);

    utl::trie<int> moved{ std::move(copy) };
    check_bool("移动构造：窃取内容", moved.size() == 4 && moved.get("four") == 4 && moved.get("two") == 2);
    check_bool(
        "移动构造：源为空但可用", copy.empty() && copy.size() == 0 && copy.keys().empty() && !copy.search("two")
    );
    copy.set("reuse", 7);
    check_bool("移动后的源可继续插入", copy.size() == 1 && copy.get("reuse") == 7);

    utl::trie<int> target;
    target.set("stale", 1);
    target = std::move(moved);
    check_bool(
        "移动赋值：替换目标并清空源",
        target.size() == 4 && target.get("two") == 2 && !target.search("stale") && moved.empty()
    );

    utl::trie<int> alpha;
    alpha.set("alpha", 1);
    utl::trie<int> beta;
    beta.set("beta", 2);
    alpha.swap(beta);
    check_bool(
        "成员 swap", alpha.get("beta") == 2 && beta.get("alpha") == 1 && !alpha.search("alpha") &&
            !beta.search("beta")
    );
    utl::swap(alpha, beta);
    check_bool("自由 swap 复原", alpha.get("alpha") == 1 && beta.get("beta") == 2);

    utl::trie<int> equal_a;
    equal_a.set("k", 1);
    utl::trie<int> equal_b;
    equal_b.set("k", 1);
    check_bool("== 同键同值", equal_a == equal_b);
    equal_b.set("k", 2);
    check_bool("!= 同键不同值", equal_a != equal_b);

    utl::trie<int> lex_a;
    lex_a.set("a", 1);
    lex_a.set("b", 2);
    utl::trie<int> lex_b;
    lex_b.set("a", 9);
    lex_b.set("c", 3);
    check_bool("<=> 按键字典序", (lex_a <=> lex_b) < 0 && (lex_b <=> lex_a) > 0);
    utl::trie<int> lex_c;
    lex_c.set("a", 5);
    lex_c.set("b", 6);
    check_bool("<=> 键相同则等价（忽略值）", (lex_a <=> lex_c) == 0);

    utl::trie<std::string> names;
    names.set("name", "kawaii");
    utl::trie<std::string> names_copy{ names };
    names_copy.get("name")[0] = 'K';
    check_bool("非平凡值的深拷贝", names.get("name") == "kawaii" && names_copy.get("name") == "Kawaii");

    utl::trie<void> void_keys;
    void_keys.insert("alpha");
    void_keys.insert("beta");
    utl::trie<void> void_copy{ void_keys };
    check_bool(
        "trie<void> 拷贝构造", void_copy.size() == 2 && void_copy.search("alpha") && void_copy.search("beta")
    );
    void_copy.insert("gamma");
    check_bool("trie<void> 深拷贝", !void_keys.search("gamma"));
    utl::trie<void> void_moved{ std::move(void_copy) };
    check_bool("trie<void> 移动构造", void_moved.size() == 3 && void_copy.empty());
    void_copy.insert("reuse");
    check_bool("trie<void> 移动后源可用", void_copy.size() == 1 && void_copy.search("reuse"));

    utl::trie<void> void_assigned;
    void_assigned.insert("old");
    void_assigned = void_moved;
    check_bool(
        "trie<void> 拷贝赋值",
        void_assigned.size() == 3 && void_assigned.search("alpha") && !void_assigned.search("old")
    );
    utl::trie<void> void_move_assigned;
    void_move_assigned.insert("stale");
    void_move_assigned = std::move(void_assigned);
    check_bool(
        "trie<void> 移动赋值",
        void_move_assigned.size() == 3 && void_move_assigned.search("gamma") && void_assigned.empty()
    );

    utl::trie<void> void_swap_a;
    void_swap_a.insert("a");
    utl::trie<void> void_swap_b;
    void_swap_b.insert("b");
    utl::swap(void_swap_a, void_swap_b);
    check_bool("trie<void> swap", void_swap_a.search("b") && void_swap_b.search("a"));

    utl::trie<void> void_equal_a;
    void_equal_a.insert("x");
    void_equal_a.insert("y");
    utl::trie<void> void_equal_b;
    void_equal_b.insert("x");
    void_equal_b.insert("y");
    check_bool("trie<void> ==", void_equal_a == void_equal_b);
    void_equal_b.insert("z");
    check_bool("trie<void> <=> 前缀更短更小", (void_equal_a <=> void_equal_b) < 0);

    check_bool(
        "拷贝/移动可用且移动 noexcept",
        std::is_copy_constructible_v<utl::trie<int>> && std::is_copy_assignable_v<utl::trie<int>> &&
        std::is_nothrow_move_constructible_v<utl::trie<int>> && std::is_nothrow_move_assignable_v<utl::trie<int>> &&
        std::is_copy_constructible_v<utl::trie<void>> && std::is_copy_assignable_v<utl::trie<void>> &&
        std::is_nothrow_move_constructible_v<utl::trie<void>> && std::is_nothrow_move_assignable_v<utl::trie<void>>
    );
}

void test_constexpr_cases()
{
    section("12. constexpr 用例（函数内构造 - 插入 - 查询 - 销毁）");
    check_bool("constexpr_trie_ops() 返回 true", constexpr_trie_ops());
    check_bool("constexpr_trie_views() 返回 true", constexpr_trie_views());
    check_bool("constexpr 结果可运行时复现", constexpr_trie_ops());
}

void test_contracts()
{
    section("13. 契约：get 不存在的键为 assert + UB（仅说明，不执行）");
    check_bool(
        "operator[] 返回 int& / const 返回 const int& / trie<void> 返回 bool",
        std::is_same_v<decltype(std::declval<utl::trie<int>&>()["x"]), int&> &&
        std::is_same_v<decltype(std::declval<const utl::trie<int>&>()["x"]), const int&> &&
        std::is_same_v<decltype(std::declval<const utl::trie<void>&>()["x"]), bool>
    );
    check_bool(
        "查询接口 const + noexcept",
        noexcept(std::declval<const utl::trie<int>&>().search("x")) &&
        noexcept(std::declval<const utl::trie<int>&>().contains("x")) &&
        noexcept(std::declval<const utl::trie<int>&>().with("x")) &&
        noexcept(std::declval<const utl::trie<int>&>().get("x")) &&
        noexcept(std::declval<const utl::trie<int>&>().size()) &&
        noexcept(std::declval<const utl::trie<int>&>().empty()) &&
        noexcept(std::declval<const utl::trie<void>&>().search("x")) &&
        noexcept(std::declval<const utl::trie<void>&>().with("x")) &&
        noexcept(std::declval<const utl::trie<void>&>().size())
    );
    printf("  说明：get / const operator[] 在键不存在时为 assert + UB；erase 只清终止位而不回收节点。\n");
}
}

int main()
{
    useUTF8();

    printf(
        "%s%s utl_21_trie: 双数组字典树、前缀查询、值槽、自动 rebuild 与拷贝/移动 %s\n",
        ansi::bold.data(), ansi::fg_cyan.data(), kReset
    );
    printf(
        "  sizeof(trie<int>) = %zu, sizeof(trie<void>) = %zu\n",
        sizeof(utl::trie<int>), sizeof(utl::trie<void>)
    );

    test_core_ops();
    test_prefix();
    test_value_ops();
    test_erase();
    test_rebuild();
    test_clear();
    test_embedded_null();
    test_prefix_iteration();
    test_longest_prefix();
    test_erase_with_prefix();
    test_copy_move();
    test_constexpr_cases();
    test_contracts();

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
