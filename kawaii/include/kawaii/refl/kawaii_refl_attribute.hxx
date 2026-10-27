// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <array>
#include <cassert>
#include <cstddef>
#include <concepts>
#include <tuple>
#include <type_traits>
#include <utility>

namespace kawaii_internal::refl
{
// MARK: detail
namespace attributable_detail
{
template <typename Attribute>
concept attributable = std::is_trivially_copyable_v<std::remove_cvref_t<Attribute> >;
// MARK: traits
template <typename T>
struct member_pointer_class;
template <typename Class, typename Member>
struct member_pointer_class<Member Class::*> final
{
    using type = Class;
};
template <typename T>
using member_pointer_class_t = typename member_pointer_class<T>::type;
// MARK: attribute_entry
template <typename T, typename Attribute>
struct type_attribute_entry final
{
    using owner_type = T;
    using attribute_type = Attribute;
    Attribute value;
};
template <typename T, auto Item, typename Attribute>
struct item_attribute_entry final
{
    using owner_type = T;
    using attribute_type = Attribute;
    static constexpr auto item = Item;
    Attribute value;
};
template <typename T, auto Field, typename Attribute>
struct field_attribute_entry final
{
    using owner_type = T;
    using attribute_type = Attribute;
    static constexpr auto field = Field;
    Attribute value;
};
template <typename T, auto Method, typename Attribute>
struct method_attribute_entry final
{
    using owner_type = T;
    using attribute_type = Attribute;
    static constexpr auto method = Method;
    Attribute value;
};

// MARK: is
template <typename LeftType, typename RightType, LeftType Left, RightType Right>
inline constexpr bool is_type_same_and_value_equal_v = false;
template <typename ValueType, ValueType Value>
inline constexpr bool is_type_same_and_value_equal_v<ValueType, ValueType, Value, Value> = true;
template <typename Entry, typename T, typename Attribute>
inline constexpr bool is_type_attribute_of = false;
template <typename EntryOwner, typename EntryAttribute, typename T, typename Attribute>
inline constexpr bool is_type_attribute_of<type_attribute_entry<EntryOwner, EntryAttribute>, T, Attribute> =
    std::is_same_v<EntryOwner, T> && std::is_same_v<EntryAttribute, Attribute>;
template <typename Entry, typename T, typename Attribute>
inline constexpr bool is_any_item_attribute_of = false;
template <typename EntryOwner, auto EntryItem, typename EntryAttribute, typename T, typename Attribute>
inline constexpr bool is_any_item_attribute_of<item_attribute_entry<EntryOwner, EntryItem, EntryAttribute>, T, Attribute> =
    std::is_same_v<EntryOwner, T> && std::is_same_v<EntryAttribute, Attribute>;
template <typename Entry, typename T, auto Item, typename Attribute>
inline constexpr bool is_item_attribute_of = false;
template <typename EntryOwner, auto EntryItem, typename EntryAttribute, typename T, auto Item, typename Attribute>
inline constexpr bool is_item_attribute_of<item_attribute_entry<EntryOwner, EntryItem, EntryAttribute>, T, Item, Attribute> =
    is_any_item_attribute_of<item_attribute_entry<EntryOwner, EntryItem, EntryAttribute>, T, Attribute> && is_type_same_and_value_equal_v<decltype(EntryItem), decltype(Item), EntryItem, Item>;
template <typename Entry, typename T, typename Attribute>
inline constexpr bool is_any_field_attribute_of = false;
template <typename EntryOwner, auto EntryField, typename EntryAttribute, typename T, typename Attribute>
inline constexpr bool is_any_field_attribute_of<field_attribute_entry<EntryOwner, EntryField, EntryAttribute>, T, Attribute> =
    std::is_same_v<EntryOwner, T> && std::is_same_v<EntryAttribute, Attribute>;
template <typename Entry, typename T, auto Field, typename Attribute>
inline constexpr bool is_field_attribute_of = false;
template <typename EntryOwner, auto EntryField, typename EntryAttribute, typename T, auto Field, typename Attribute>
inline constexpr bool is_field_attribute_of<field_attribute_entry<EntryOwner, EntryField, EntryAttribute>, T, Field, Attribute> =
    is_any_field_attribute_of<field_attribute_entry<EntryOwner, EntryField, EntryAttribute>, T, Attribute> && is_type_same_and_value_equal_v<decltype(EntryField), decltype(Field), EntryField, Field>;
template <typename Entry, typename T, typename Attribute>
inline constexpr bool is_any_method_attribute_of = false;
template <typename EntryOwner, auto EntryMethod, typename EntryAttribute, typename T, typename Attribute>
inline constexpr bool is_any_method_attribute_of<method_attribute_entry<EntryOwner, EntryMethod, EntryAttribute>, T, Attribute> =
    std::is_same_v<EntryOwner, T> && std::is_same_v<EntryAttribute, Attribute>;
template <typename Entry, typename T, auto Method, typename Attribute>
inline constexpr bool is_method_attribute_of = false;
template <typename EntryOwner, auto EntryMethod, typename EntryAttribute, typename T, auto Method, typename Attribute>
inline constexpr bool is_method_attribute_of<method_attribute_entry<EntryOwner, EntryMethod, EntryAttribute>, T, Method, Attribute> =
    is_any_method_attribute_of<method_attribute_entry<EntryOwner, EntryMethod, EntryAttribute>, T, Attribute> && is_type_same_and_value_equal_v<decltype(EntryMethod), decltype(Method), EntryMethod, Method>;
// MARK: unique
template <typename Entry, typename... Types>
inline constexpr std::size_t entry_type_count_v = (std::size_t{0} + ... + (std::is_same_v<Entry, Types> ? 1 : 0));
template <typename... Entries>
inline constexpr bool entries_unique_v = ((entry_type_count_v<Entries, Entries...> == 1) && ...);
// MARK: index
template <typename T, typename Attribute, typename TupleType, std::size_t Index = 0>
constexpr std::size_t type_attribute_index()
{
    if constexpr (Index >= std::tuple_size_v<TupleType>)
        return SIZE_MAX;
    else if constexpr (is_type_attribute_of<std::tuple_element_t<Index, TupleType>, T, Attribute>)
        return Index;
    else
        return type_attribute_index<T, Attribute, TupleType, Index + 1>();
}
template <typename T, auto Item, typename Attribute, typename TupleType, std::size_t Index = 0>
constexpr std::size_t item_attribute_index()
{
    if constexpr (Index >= std::tuple_size_v<TupleType>)
        return SIZE_MAX;
    else if constexpr (is_item_attribute_of<std::tuple_element_t<Index, TupleType>, T, Item, Attribute>)
        return Index;
    else
        return item_attribute_index<T, Item, Attribute, TupleType, Index + 1>();
}
template <typename T, auto Field, typename Attribute, typename TupleType, std::size_t Index = 0>
constexpr std::size_t field_attribute_index()
{
    if constexpr (Index >= std::tuple_size_v<TupleType>)
        return SIZE_MAX;
    else if constexpr (is_field_attribute_of<std::tuple_element_t<Index, TupleType>, T, Field, Attribute>)
        return Index;
    else
        return field_attribute_index<T, Field, Attribute, TupleType, Index + 1>();
}
template <typename T, auto Method, typename Attribute, typename TupleType, std::size_t Index = 0>
constexpr std::size_t method_attribute_index()
{
    if constexpr (Index >= std::tuple_size_v<TupleType>)
        return SIZE_MAX;
    else if constexpr (is_method_attribute_of<std::tuple_element_t<Index, TupleType>, T, Method, Attribute>)
        return Index;
    else
        return method_attribute_index<T, Method, Attribute, TupleType, Index + 1>();
}
// MARK: runtime
template <typename T, typename Attribute, typename Entry>
constexpr const Attribute* item_attribute_at_entry(const Entry& entry, T item) noexcept
{
    if constexpr (is_any_item_attribute_of<Entry, T, Attribute>)
    {
        if (Entry::item == item)
            return &entry.value;
    }
    return nullptr;
}
template <typename T, typename Attribute, std::size_t Index = 0, typename... Entries>
constexpr const Attribute* item_attribute_in_tuple(const std::tuple<Entries...>& entries, T item) noexcept
{
    if constexpr (Index >= sizeof...(Entries))
        return nullptr;
    else
    {
        const Attribute* found = item_attribute_at_entry<T, Attribute>(std::get<Index>(entries), item);
        if (found != nullptr)
            return found;
        return item_attribute_in_tuple<T, Attribute, Index + 1>(entries, item);
    }
}
template <typename T, typename Attribute, typename Field, typename Entry>
constexpr const Attribute* field_attribute_at_entry(const Entry& entry, Field field) noexcept
{
    if constexpr (is_any_field_attribute_of<Entry, T, Attribute>)
    {
        if constexpr (std::is_same_v<std::remove_cv_t<Field>, std::remove_cv_t<decltype(Entry::field)> >)
        {
            if (Entry::field == field)
                return &entry.value;
        }
    }
    return nullptr;
}
template <typename T, typename Attribute, typename Field, std::size_t Index = 0, typename... Entries>
constexpr const Attribute* field_attribute_in_tuple(const std::tuple<Entries...>& entries, Field field) noexcept
{
    if constexpr (Index >= sizeof...(Entries))
        return nullptr;
    else
    {
        const Attribute* found = field_attribute_at_entry<T, Attribute>(std::get<Index>(entries), field);
        if (found != nullptr)
            return found;
        return field_attribute_in_tuple<T, Attribute, Field, Index + 1>(entries, field);
    }
}
template <typename T, typename Attribute, typename Method, typename Entry>
constexpr const Attribute* method_attribute_at_entry(const Entry& entry, Method method) noexcept
{
    if constexpr (is_any_method_attribute_of<Entry, T, Attribute>)
    {
        if constexpr (std::is_same_v<std::remove_cv_t<Method>, std::remove_cv_t<decltype(Entry::method)> >)
        {
            if (Entry::method == method)
                return &entry.value;
        }
    }
    return nullptr;
}
template <typename T, typename Attribute, typename Method, std::size_t Index = 0, typename... Entries>
constexpr const Attribute* method_attribute_in_tuple(const std::tuple<Entries...>& entries, Method method) noexcept
{
    if constexpr (Index >= sizeof...(Entries))
        return nullptr;
    else
    {
        const Attribute* found = method_attribute_at_entry<T, Attribute>(std::get<Index>(entries), method);
        if (found != nullptr)
            return found;
        return method_attribute_in_tuple<T, Attribute, Method, Index + 1>(entries, method);
    }
}
template <typename First, typename... Rest>
struct first_type final
{
    using type = First;
};
template <typename... Types>
using first_type_t = typename first_type<Types...>::type;
template <typename Entry, typename T, typename TupleType, typename... Attributes>
struct item_query_match final : std::false_type
{
};
template <typename EntryOwner, auto EntryItem, typename EntryAttribute, typename T, typename TupleType, typename... Attributes>
struct item_query_match<item_attribute_entry<EntryOwner, EntryItem, EntryAttribute>, T, TupleType, Attributes...> final :
    std::bool_constant<
        std::is_same_v<EntryOwner, T> &&
        std::is_same_v<EntryAttribute, first_type_t<Attributes...> > &&
        ((item_attribute_index<T, EntryItem, Attributes, TupleType>() != SIZE_MAX) && ...)
    > {};
template <typename Entry, typename T, typename TupleType, typename... Attributes>
struct field_query_match final : std::false_type {};
template <typename EntryOwner, auto EntryField, typename EntryAttribute, typename T, typename TupleType, typename... Attributes>
struct field_query_match<field_attribute_entry<EntryOwner, EntryField, EntryAttribute>, T, TupleType, Attributes...> final :
    std::bool_constant<
        std::is_same_v<EntryOwner, T> &&
        std::is_same_v<EntryAttribute, first_type_t<Attributes...> > &&
        ((field_attribute_index<T, EntryField, Attributes, TupleType>() != SIZE_MAX) && ...)
    > {};
template <typename T, typename TupleType, std::size_t Index, typename... Attributes>
constexpr std::size_t item_query_count()
{
    if constexpr (Index >= std::tuple_size_v<TupleType>)
        return 0;
    else
        return (item_query_match<std::tuple_element_t<Index, TupleType>, T, TupleType, Attributes...>::value ? std::size_t{1} : std::size_t{0})
             + item_query_count<T, TupleType, Index + 1, Attributes...>();
}
template <typename T, typename TupleType, std::size_t Index, typename... Attributes>
constexpr void item_query_push(T* result, std::size_t& position)
{
    using entry = std::tuple_element_t<Index, TupleType>;
    if constexpr (item_query_match<entry, T, TupleType, Attributes...>::value)
        result[position++] = static_cast<T>(entry::item);
}
template <typename T, typename TupleType, typename... Attributes>
constexpr auto query_items()
{
    constexpr std::size_t count = item_query_count<T, TupleType, 0, Attributes...>();
    std::array<T, count> result{};
    std::size_t position = 0;
    [&]<std::size_t... Indices>(std::index_sequence<Indices...>)
    {
        (item_query_push<T, TupleType, Indices, Attributes...>(result.data(), position), ...);
    }(std::make_index_sequence<std::tuple_size_v<TupleType> >{});
    return result;
}
template <typename T, typename TupleType, std::size_t Index, typename... Attributes>
constexpr auto field_query_piece()
{
    using entry = std::tuple_element_t<Index, TupleType>;
    if constexpr (field_query_match<entry, T, TupleType, Attributes...>::value)
        return std::make_tuple(entry::field);
    else
        return std::tuple<>{};
}
template <typename T, typename TupleType, typename... Attributes>
constexpr auto query_fields()
{
    return [&]<std::size_t... Indices>(std::index_sequence<Indices...>)
    {
        return std::tuple_cat(field_query_piece<T, TupleType, Indices, Attributes...>()...);
    }(std::make_index_sequence<std::tuple_size_v<TupleType> >{});
}
}
using namespace attributable_detail;
// MARK: registry
template <typename... Entries>
struct registry final
{
    std::tuple<Entries...> entries;
    static constexpr std::size_t size = sizeof...(Entries);
};
template <typename... LeftEntries, typename... RightEntries>
constexpr auto operator+(const registry<LeftEntries...>& left, const registry<RightEntries...>& right)
{
    static_assert(
        entries_unique_v<LeftEntries..., RightEntries...>,
        "kawaii::refl: duplicate attribute entry when combining registries"
    );
    return registry<LeftEntries..., RightEntries...>{std::tuple_cat(left.entries, right.entries)};
}
template <typename T, attributable... Attributes>
static constexpr auto type(Attributes... attributes)
{
    static_assert(
        entries_unique_v<type_attribute_entry<T, std::remove_cvref_t<Attributes> >...>,
        "kawaii::refl: duplicate type attribute on the same owner"
    );
    using view_type = registry<type_attribute_entry<T, std::remove_cvref_t<Attributes> >...>;
    return view_type{std::tuple<type_attribute_entry<T, std::remove_cvref_t<Attributes> >...>{
        type_attribute_entry<T, std::remove_cvref_t<Attributes> >{attributes}...
    }};
}
template <typename T, auto Item, attributable... Attributes>
requires (std::is_enum_v<T> && std::is_same_v<std::remove_cv_t<T>, std::remove_cv_t<decltype(Item)> >)
static constexpr auto item(Attributes... attributes)
{
    static_assert(
        entries_unique_v<item_attribute_entry<T, Item, std::remove_cvref_t<Attributes> >...>,
        "kawaii::refl: duplicate item attribute on the same owner/item"
    );
    using view_type = registry<item_attribute_entry<T, Item, std::remove_cvref_t<Attributes> >...>;
    return view_type{std::tuple<item_attribute_entry<T, Item, std::remove_cvref_t<Attributes> >...>{
        item_attribute_entry<T, Item, std::remove_cvref_t<Attributes> >{attributes}...
    }};
}
template <typename T, auto Field, attributable... Attributes>
requires (std::is_member_object_pointer_v<decltype(Field)> && std::is_same_v<T, member_pointer_class_t<decltype(Field)> >)
static constexpr auto field(Attributes... attributes)
{
    static_assert(
        entries_unique_v<field_attribute_entry<T, Field, std::remove_cvref_t<Attributes> >...>,
        "kawaii::refl: duplicate field attribute on the same owner/field"
    );
    using view_type = registry<field_attribute_entry<T, Field, std::remove_cvref_t<Attributes> >...>;
    return view_type{std::tuple<field_attribute_entry<T, Field, std::remove_cvref_t<Attributes> >...>{
        field_attribute_entry<T, Field, std::remove_cvref_t<Attributes> >{attributes}...
    }};
}
template <typename T, auto Method, attributable... Attributes>
requires (std::is_member_function_pointer_v<decltype(Method)> && std::is_same_v<T, member_pointer_class_t<decltype(Method)> >)
static constexpr auto method(Attributes... attributes)
{
    static_assert(
        entries_unique_v<method_attribute_entry<T, Method, std::remove_cvref_t<Attributes> >...>,
        "kawaii::refl: duplicate method attribute on the same owner/method"
    );
    using view_type = registry<method_attribute_entry<T, Method, std::remove_cvref_t<Attributes> >...>;
    return view_type{std::tuple<method_attribute_entry<T, Method, std::remove_cvref_t<Attributes> >...>{
        method_attribute_entry<T, Method, std::remove_cvref_t<Attributes> >{attributes}...
    }};
}
template <typename... Registries>
static constexpr auto combine(Registries... registries)
{
    return (registry<>{} + ... + registries);
}
// MARK: has
template <typename T, typename Attribute, typename... Entries>
constexpr bool has(const registry<Entries...>&)
{
    return type_attribute_index<T, Attribute, std::tuple<Entries...> >() != SIZE_MAX;
}
template <typename T, auto Item, typename Attribute, typename... Entries>
requires (std::is_enum_v<T>)
constexpr bool has(const registry<Entries...>&)
{
    return item_attribute_index<T, Item, Attribute, std::tuple<Entries...> >() != SIZE_MAX;
}
template <typename T, auto Field, typename Attribute, typename... Entries>
requires (std::is_member_object_pointer_v<decltype(Field)>)
constexpr bool has(const registry<Entries...>&)
{
    return field_attribute_index<T, Field, Attribute, std::tuple<Entries...> >() != SIZE_MAX;
}
template <typename T, auto Method, typename Attribute, typename... Entries>
requires (std::is_member_function_pointer_v<decltype(Method)>)
constexpr bool has(const registry<Entries...>&)
{
    return method_attribute_index<T, Method, Attribute, std::tuple<Entries...> >() != SIZE_MAX;
}
template <typename T, typename Attribute, typename... Entries>
requires (std::is_enum_v<T>)
constexpr bool has(const registry<Entries...>& registries, T item) noexcept
{
    return item_attribute_in_tuple<T, Attribute>(registries.entries, item) != nullptr;
}
template <typename T, typename Attribute, typename Field, typename... Entries>
requires (std::is_member_object_pointer_v<Field> && std::is_same_v<T, member_pointer_class_t<Field> >)
constexpr bool has(const registry<Entries...>& registries, Field field) noexcept
{
    return field_attribute_in_tuple<T, Attribute>(registries.entries, field) != nullptr;
}
template <typename T, typename Attribute, typename Method, typename... Entries>
requires (std::is_member_function_pointer_v<Method> && std::is_same_v<T, member_pointer_class_t<Method> >)
constexpr bool has(const registry<Entries...>& registries, Method method) noexcept
{
    return method_attribute_in_tuple<T, Attribute>(registries.entries, method) != nullptr;
}
// MARK: get
template <typename T, typename Attribute, typename... Entries>
constexpr const Attribute& get(const registry<Entries...>& registries)
{
    constexpr auto index = type_attribute_index<T, Attribute, std::tuple<Entries...> >();
    static_assert(index != SIZE_MAX, "kawaii::refl: type attribute not registered");
    return std::get<index>(registries.entries).value;
}
template <typename T, auto Item, typename Attribute, typename... Entries>
requires (std::is_enum_v<T>)
constexpr const Attribute& get(const registry<Entries...>& registries)
{
    constexpr auto index = item_attribute_index<T, Item, Attribute, std::tuple<Entries...> >();
    static_assert(index != SIZE_MAX, "kawaii::refl: item attribute not registered");
    return std::get<index>(registries.entries).value;
}
template <typename T, auto Field, typename Attribute, typename... Entries>
requires (std::is_member_object_pointer_v<decltype(Field)>)
constexpr const Attribute& get(const registry<Entries...>& registries)
{
    constexpr auto index = field_attribute_index<T, Field, Attribute, std::tuple<Entries...> >();
    static_assert(index != SIZE_MAX, "kawaii::refl: field attribute not registered");
    return std::get<index>(registries.entries).value;
}
template <typename T, auto Method, typename Attribute, typename... Entries>
requires (std::is_member_function_pointer_v<decltype(Method)>)
constexpr const Attribute& get(const registry<Entries...>& registries)
{
    constexpr auto index = method_attribute_index<T, Method, Attribute, std::tuple<Entries...> >();
    static_assert(index != SIZE_MAX, "kawaii::refl: method attribute not registered");
    return std::get<index>(registries.entries).value;
}
template <typename T, typename Attribute, typename... Entries>
requires (std::is_enum_v<T>)
constexpr const Attribute& get(const registry<Entries...>& registries, T item) noexcept
{
    const Attribute* found = item_attribute_in_tuple<T, Attribute>(registries.entries, item);
    assert(found != nullptr && "kawaii::refl: item attribute not registered");
    return *found;
}
template <typename T, typename Attribute, typename Field, typename... Entries>
requires (std::is_member_object_pointer_v<Field> && std::is_same_v<T, member_pointer_class_t<Field> >)
constexpr const Attribute& get(const registry<Entries...>& registries, Field field) noexcept
{
    const Attribute* found = field_attribute_in_tuple<T, Attribute>(registries.entries, field);
    assert(found != nullptr && "kawaii::refl: field attribute not registered");
    return *found;
}
template <typename T, typename Attribute, typename Method, typename... Entries>
requires (std::is_member_function_pointer_v<Method> && std::is_same_v<T, member_pointer_class_t<Method> >)
constexpr const Attribute& get(const registry<Entries...>& registries, Method method) noexcept
{
    const Attribute* found = method_attribute_in_tuple<T, Attribute>(registries.entries, method);
    assert(found != nullptr && "kawaii::refl: method attribute not registered");
    return *found;
}
// MARK: query
template <typename Registry>
struct registry_traits;
template <typename... Entries>
struct registry_traits<registry<Entries...> > final
{
    using entries_type = std::tuple<Entries...>;
};
template <typename Registry>
concept registry_like = requires { typename registry_traits<Registry>::entries_type; };
template <typename T, typename... Attributes, typename Registry>
requires (sizeof...(Attributes) > 0 && registry_like<Registry> && (std::is_enum_v<T> || std::is_class_v<T>))
constexpr auto query(const Registry&)
{
    using tuple_type = typename registry_traits<Registry>::entries_type;
    if constexpr (std::is_enum_v<T>)
        return query_items<T, tuple_type, Attributes...>();
    else
        return query_fields<T, tuple_type, Attributes...>();
}
// MARK: for_each
template <typename T, std::size_t Size, typename Function>
constexpr void for_each(const std::array<T, Size>& keys, Function&& function)
{
    for (const auto& key : keys)
        function(key);
}
template <typename T, typename... Attributes, typename Function, typename Registry>
requires (sizeof...(Attributes) > 0 && registry_like<Registry> && std::is_enum_v<T>)
constexpr void for_each(const Registry& registry, Function&& function)
{
    for_each(query<T, Attributes...>(registry), std::forward<Function>(function));
}
template <typename... Keys, typename Function>
constexpr void for_each(const std::tuple<Keys...>& keys, Function&& function)
{
    std::apply([&](const auto&... key) { (static_cast<void>(function(key)), ...); }, keys);
}
template <typename T, typename... Attributes, typename Function, typename Registry>
requires (sizeof...(Attributes) > 0 && registry_like<Registry> && std::is_class_v<T>)
constexpr void for_each(const Registry& registry, Function&& function)
{
    for_each(query<T, Attributes...>(registry), std::forward<Function>(function));
}
}
namespace kawaii::refl
{
using ::kawaii_internal::refl::registry;
using ::kawaii_internal::refl::type;
using ::kawaii_internal::refl::item;
using ::kawaii_internal::refl::field;
using ::kawaii_internal::refl::method;
using ::kawaii_internal::refl::combine;
using ::kawaii_internal::refl::has;
using ::kawaii_internal::refl::get;
using ::kawaii_internal::refl::query;
using ::kawaii_internal::refl::for_each;
}
