// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once
#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

namespace kawaii_internal::refl
{
namespace attribute_detail
{
// MARK: concept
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
template <typename Key>
struct key_owner final
{
    using type = Key;
};
template <typename Member, typename Class>
struct key_owner<Member Class::*> final
{
    using type = Class;
};
template <typename Key>
using key_owner_t = typename key_owner<Key>::type;
// MARK: entry
template <typename T, typename Attribute>
struct type_attribute_entry
{
    using owner_type = T;
    using attribute_type = Attribute;
    Attribute value;
};
template <typename T, auto Item, typename Attribute>
struct item_attribute_entry
{
    using owner_type = T;
    using attribute_type = Attribute;
    static constexpr auto item = Item;
    Attribute value;
};
template <typename T, auto Field, typename Attribute>
struct field_attribute_entry
{
    using owner_type = T;
    using attribute_type = Attribute;
    static constexpr auto field = Field;
    Attribute value;
};
// MARK: is detail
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
    is_any_item_attribute_of<item_attribute_entry<EntryOwner, EntryItem, EntryAttribute>, T, Attribute> &&
    is_type_same_and_value_equal_v<decltype(EntryItem), decltype(Item), EntryItem, Item>;
template <typename Entry, typename T, typename Attribute>
inline constexpr bool is_any_field_attribute_of = false;
template <typename EntryOwner, auto EntryField, typename EntryAttribute, typename T, typename Attribute>
inline constexpr bool is_any_field_attribute_of<field_attribute_entry<EntryOwner, EntryField, EntryAttribute>, T, Attribute> =
    std::is_same_v<EntryOwner, T> && std::is_same_v<EntryAttribute, Attribute>;
template <typename Entry, typename T, auto Field, typename Attribute>
inline constexpr bool is_field_attribute_of = false;
template <typename EntryOwner, auto EntryField, typename EntryAttribute, typename T, auto Field, typename Attribute>
inline constexpr bool is_field_attribute_of<field_attribute_entry<EntryOwner, EntryField, EntryAttribute>, T, Field, Attribute> =
    is_any_field_attribute_of<field_attribute_entry<EntryOwner, EntryField, EntryAttribute>, T, Attribute> &&
    is_type_same_and_value_equal_v<decltype(EntryField), decltype(Field), EntryField, Field>;
template <typename Entry>
inline constexpr bool is_item_entry = false;
template <typename EntryOwner, auto EntryItem, typename EntryAttribute>
inline constexpr bool is_item_entry<item_attribute_entry<EntryOwner, EntryItem, EntryAttribute> > = true;
template <typename Entry>
inline constexpr bool is_field_entry = false;
template <typename EntryOwner, auto EntryField, typename EntryAttribute>
inline constexpr bool is_field_entry<field_attribute_entry<EntryOwner, EntryField, EntryAttribute> > = true;
// MARK: unique detail
template <typename Entry, typename... Types>
inline constexpr std::size_t entry_type_count_v = (std::size_t{0} + ... + (std::is_same_v<Entry, Types> ? 1 : 0));
template <typename... Entries>
inline constexpr bool entries_unique_v = ((entry_type_count_v<Entries, Entries...> == 1) && ...);
// MARK: index detail
template <typename T, typename Attribute, typename TupleType, std::size_t... Indices>
constexpr std::size_t type_attribute_index_impl(std::index_sequence<Indices...>)
{
    constexpr std::array<bool, sizeof...(Indices)> matches{
        is_type_attribute_of<std::tuple_element_t<Indices, TupleType>, T, Attribute>...
    };
    for (std::size_t index = 0; index < matches.size(); ++index)
        if (matches[index])
            return index;
    return SIZE_MAX;
}
template <typename T, typename Attribute, typename TupleType>
constexpr std::size_t type_attribute_index()
{
    return type_attribute_index_impl<T, Attribute, TupleType>(std::make_index_sequence<std::tuple_size_v<TupleType> >{});
}
template <typename T, auto Item, typename Attribute, typename TupleType, std::size_t... Indices>
constexpr std::size_t item_attribute_index_impl(std::index_sequence<Indices...>)
{
    constexpr std::array<bool, sizeof...(Indices)> matches{
        is_item_attribute_of<std::tuple_element_t<Indices, TupleType>, T, Item, Attribute>...
    };
    for (std::size_t index = 0; index < matches.size(); ++index)
        if (matches[index])
            return index;
    return SIZE_MAX;
}
template <typename T, auto Item, typename Attribute, typename TupleType>
constexpr std::size_t item_attribute_index()
{
    return item_attribute_index_impl<T, Item, Attribute, TupleType>(std::make_index_sequence<std::tuple_size_v<TupleType> >{});
}
template <typename T, auto Field, typename Attribute, typename TupleType, std::size_t... Indices>
constexpr std::size_t field_attribute_index_impl(std::index_sequence<Indices...>)
{
    constexpr std::array<bool, sizeof...(Indices)> matches{
        is_field_attribute_of<std::tuple_element_t<Indices, TupleType>, T, Field, Attribute>...
    };
    for (std::size_t index = 0; index < matches.size(); ++index)
        if (matches[index])
            return index;
    return SIZE_MAX;
}
template <typename T, auto Field, typename Attribute, typename TupleType>
constexpr std::size_t field_attribute_index()
{
    return field_attribute_index_impl<T, Field, Attribute, TupleType>(std::make_index_sequence<std::tuple_size_v<TupleType> >{});
}
// MARK: runtime detail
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
template <typename T, typename Attribute, typename... Entries>
constexpr const Attribute* item_attribute_in_tuple(const std::tuple<Entries...>& entries, T item) noexcept
{
    const Attribute* result = nullptr;
    std::apply([&](const Entries&... es)
    {
        ((result || (result = item_attribute_at_entry<T, Attribute>(es, item))), ...);
    }, entries);
    return result;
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
template <typename T, typename Attribute, typename Field, typename... Entries>
constexpr const Attribute* field_attribute_in_tuple(const std::tuple<Entries...>& entries, Field field) noexcept
{
    const Attribute* result = nullptr;
    std::apply([&](const Entries&... es)
    {
        ((result || (result = field_attribute_at_entry<T, Attribute>(es, field))), ...);
    }, entries);
    return result;
}
}
using namespace attribute_detail;
// MARK: registry
template <typename... Entries>
struct registry final : Entries...
{
    static_assert(
        entries_unique_v<Entries...>,
        "kawaii::refl: duplicate attribute entry"
    );
    using entries_type = std::tuple<Entries...>;
    static constexpr std::size_t size = sizeof...(Entries);
};
// MARK: combine operator
template <typename... LeftEntries, typename... RightEntries>
constexpr auto operator+(const registry<LeftEntries...>& left, const registry<RightEntries...>& right)
{
    return registry<LeftEntries..., RightEntries...>{
        static_cast<const LeftEntries&>(left)...,
        static_cast<const RightEntries&>(right)...
    };
}
// MARK: factory
template <typename T, attributable... Attributes>
constexpr auto type(Attributes... attributes)
{
    static_assert(
        entries_unique_v<type_attribute_entry<T, std::remove_cvref_t<Attributes> >...>,
        "kawaii::refl: duplicate type attribute on the same owner"
    );
    using view_type = registry<type_attribute_entry<T, std::remove_cvref_t<Attributes> >...>;
    return view_type{
        type_attribute_entry<T, std::remove_cvref_t<Attributes> >{ attributes }...
    };
}
template <typename T, auto Item, attributable... Attributes>
requires (std::is_enum_v<T> && std::is_same_v<std::remove_cv_t<T>, std::remove_cv_t<decltype(Item)> >)
constexpr auto item(Attributes... attributes)
{
    static_assert(
        entries_unique_v<item_attribute_entry<T, Item, std::remove_cvref_t<Attributes> >...>,
        "kawaii::refl: duplicate item attribute on the same owner/item"
    );
    using view_type = registry<item_attribute_entry<T, Item, std::remove_cvref_t<Attributes> >...>;
    return view_type{
        item_attribute_entry<T, Item, std::remove_cvref_t<Attributes> >{ attributes }...
    };
}
template <typename T, auto Field, attributable... Attributes>
requires (std::is_member_object_pointer_v<decltype(Field)> && std::is_same_v<T, member_pointer_class_t<decltype(Field)> >)
constexpr auto field(Attributes... attributes)
{
    static_assert(
        entries_unique_v<field_attribute_entry<T, Field, std::remove_cvref_t<Attributes> >...>,
        "kawaii::refl: duplicate field attribute on the same owner/field"
    );
    using view_type = registry<field_attribute_entry<T, Field, std::remove_cvref_t<Attributes> >...>;
    return view_type{
        field_attribute_entry<T, Field, std::remove_cvref_t<Attributes> >{ attributes }...
    };
}
// MARK: combine
namespace attribute_detail
{
template <typename... Entries>
constexpr auto extract_entries(const registry<Entries...>& r) noexcept
{
    return std::tuple<Entries...>{ static_cast<const Entries&>(r)... };
}
template <typename... Entries>
constexpr auto make_registry(std::tuple<Entries...> values)
{
    static_assert(
        entries_unique_v<Entries...>,
        "kawaii::refl: duplicate attribute entry when combining registries"
    );
    return [&]<std::size_t... Indices>(std::index_sequence<Indices...>)
    {
        return registry<Entries...>{ std::get<Indices>(std::move(values))... };
    }(std::make_index_sequence<sizeof...(Entries)>{});
}
}
template <typename... Registries>
constexpr auto combine(Registries... registries)
{
    return attribute_detail::make_registry(
        std::tuple_cat(attribute_detail::extract_entries(registries)...)
    );
}
// MARK: has
template <typename T, typename Attribute, typename... Entries>
constexpr bool has(const registry<Entries...>&) noexcept
{
    return std::is_base_of_v<type_attribute_entry<T, Attribute>, registry<Entries...> >;
}
template <typename T, auto Item, typename Attribute, typename... Entries>
requires (std::is_enum_v<T>)
constexpr bool has(const registry<Entries...>&) noexcept
{
    return std::is_base_of_v<item_attribute_entry<T, Item, Attribute>, registry<Entries...> >;
}
template <typename T, auto Field, typename Attribute, typename... Entries>
requires (std::is_member_object_pointer_v<decltype(Field)>)
constexpr bool has(const registry<Entries...>&) noexcept
{
    return std::is_base_of_v<field_attribute_entry<T, Field, Attribute>, registry<Entries...> >;
}
// MARK: has
template <typename T, typename Attribute, typename... Entries>
requires (std::is_enum_v<T>)
constexpr bool has(const registry<Entries...>& registries, T item) noexcept
{
    return attribute_detail::item_attribute_in_tuple<T, Attribute>(
        std::tuple<Entries...>{ static_cast<const Entries&>(registries)... }, item) != nullptr;
}
template <typename T, typename Attribute, typename Field, typename... Entries>
requires (std::is_member_object_pointer_v<Field> && std::is_same_v<T, member_pointer_class_t<Field> >)
constexpr bool has(const registry<Entries...>& registries, Field field) noexcept
{
    return attribute_detail::field_attribute_in_tuple<T, Attribute>(
        std::tuple<Entries...>{ static_cast<const Entries&>(registries)... }, field) != nullptr;
}
// MARK: get
template <typename T, typename Attribute, typename... Entries>
constexpr const Attribute& get(const registry<Entries...>& registries) noexcept
{
    static_assert(
        std::is_base_of_v<type_attribute_entry<T, Attribute>, registry<Entries...> >,
        "kawaii::refl: type attribute not registered"
    );
    return static_cast<const type_attribute_entry<T, Attribute>&>(registries).value;
}
template <typename T, auto Item, typename Attribute, typename... Entries>
requires (std::is_enum_v<T>)
constexpr const Attribute& get(const registry<Entries...>& registries) noexcept
{
    static_assert(
        std::is_base_of_v<item_attribute_entry<T, Item, Attribute>, registry<Entries...> >,
        "kawaii::refl: item attribute not registered"
    );
    return static_cast<const item_attribute_entry<T, Item, Attribute>&>(registries).value;
}
template <typename T, auto Field, typename Attribute, typename... Entries>
requires (std::is_member_object_pointer_v<decltype(Field)>)
constexpr const Attribute& get(const registry<Entries...>& registries) noexcept
{
    static_assert(
        std::is_base_of_v<field_attribute_entry<T, Field, Attribute>, registry<Entries...> >,
        "kawaii::refl: field attribute not registered"
    );
    return static_cast<const field_attribute_entry<T, Field, Attribute>&>(registries).value;
}
// MARK: get
template <typename T, typename Attribute, typename... Entries>
requires (std::is_enum_v<T>)
constexpr const Attribute& get(const registry<Entries...>& registries, T item) noexcept
{
    const Attribute* found = attribute_detail::item_attribute_in_tuple<T, Attribute>(
        std::tuple<Entries...>{ static_cast<const Entries&>(registries)... }, item);
    assert(found != nullptr && "kawaii::refl: item attribute not registered");
    return *found;
}
template <typename T, typename Attribute, typename Field, typename... Entries>
requires (std::is_member_object_pointer_v<Field> && std::is_same_v<T, member_pointer_class_t<Field> >)
constexpr const Attribute& get(const registry<Entries...>& registries, Field field) noexcept
{
    const Attribute* found = attribute_detail::field_attribute_in_tuple<T, Attribute>(
        std::tuple<Entries...>{ static_cast<const Entries&>(registries)... }, field);
    assert(found != nullptr && "kawaii::refl: field attribute not registered");
    return *found;
}
// MARK: iterator_T detail
namespace attribute_detail
{
template <typename Registry>
struct registry_traits;
template <typename... Entries>
struct registry_traits<registry<Entries...> > final
{
    using entries_type = std::tuple<Entries...>;
};
template <std::size_t Index, typename Result, typename TupleType, typename Function>
constexpr Result dispatch_entry(std::size_t anchor, Function& function)
{
    if (anchor != Index)
        return Result{};
    using entry = std::tuple_element_t<Index, TupleType>;
    if constexpr (is_item_entry<entry>)
        return function(entry::item);
    else if constexpr (is_field_entry<entry>)
        return function(entry::field);
    else
        return Result{};
}
template <typename Result, typename TupleType, typename Function, std::size_t... Indices>
constexpr Result dispatch_key_impl(std::size_t anchor, Function& function, std::index_sequence<Indices...>)
{
    if constexpr (sizeof...(Indices) == 0)
    {
        std::abort();
    }
    else
    {
        Result result{};
        ((anchor == Indices
            ? (result = dispatch_entry<Indices, Result, TupleType>(anchor, function), true)
            : false) || ...);
        return result;
    }
}
template <typename Result, typename TupleType, typename Function>
constexpr Result dispatch_key(std::size_t anchor, Function&& function)
{
    return dispatch_key_impl<Result, TupleType>(anchor, function, std::make_index_sequence<std::tuple_size_v<TupleType> >{});
}
}
// MARK: iterator_T
template <typename Registry>
class iterator_T final
{
private:
    const Registry* m_registry { nullptr };
    std::size_t m_anchor { SIZE_MAX };
public:
    constexpr iterator_T() noexcept = default;
    constexpr iterator_T(const Registry& registry, std::size_t anchor) noexcept :
        m_registry(&registry), m_anchor(anchor) {}
public:
    constexpr explicit operator bool() const noexcept
    {
        return m_registry != nullptr;
    }
public:
    template <typename Attribute>
    constexpr bool has() const noexcept
    {
        if (m_registry == nullptr)
            return false;
        using tuple_type = typename registry_traits<Registry>::entries_type;
        return dispatch_key<bool, tuple_type>(m_anchor, [this](auto key)
        {
            return ::kawaii_internal::refl::has<key_owner_t<decltype(key)>, Attribute>(*m_registry, key);
        });
    }
    template <typename Attribute>
    constexpr const Attribute& get() const noexcept
    {
        assert(m_registry != nullptr);
        using tuple_type = typename registry_traits<Registry>::entries_type;
        const Attribute* found = dispatch_key<const Attribute*, tuple_type>(m_anchor, [this](auto key)
        {
            return std::addressof(::kawaii_internal::refl::get<key_owner_t<decltype(key)>, Attribute>(*m_registry, key));
        });
        assert(found != nullptr);
        return *found;
    }
};
// MARK: query detail
namespace attribute_detail
{
template <typename Registry>
concept registry_like = requires { typename registry_traits<Registry>::entries_type; };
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
template <typename T, typename TupleType, typename... Attributes>
struct item_query_counter final
{
    template <std::size_t Index>
    static constexpr std::size_t one()
    {
        return item_query_match<std::tuple_element_t<Index, TupleType>, T, TupleType, Attributes...>::value
            ? std::size_t{1}
            : std::size_t{0};
    }
    template <std::size_t... Indices>
    static constexpr std::size_t count(std::index_sequence<Indices...>)
    {
        return (std::size_t{0} + ... + one<Indices>());
    }
    static constexpr std::size_t value = count(std::make_index_sequence<std::tuple_size_v<TupleType> >{});
};
template <typename T, typename TupleType, typename... Attributes>
struct field_query_counter final
{
    template <std::size_t Index>
    static constexpr std::size_t one()
    {
        return field_query_match<std::tuple_element_t<Index, TupleType>, T, TupleType, Attributes...>::value
            ? std::size_t{1}
            : std::size_t{0};
    }
    template <std::size_t... Indices>
    static constexpr std::size_t count(std::index_sequence<Indices...>)
    {
        return (std::size_t{0} + ... + one<Indices>());
    }
    static constexpr std::size_t value = count(std::make_index_sequence<std::tuple_size_v<TupleType> >{});
};
template <typename T, typename TupleType, typename... Attributes>
constexpr std::size_t item_query_count()
{
    return item_query_counter<T, TupleType, Attributes...>::value;
}
template <typename T, typename TupleType, typename... Attributes>
constexpr std::size_t field_query_count()
{
    return field_query_counter<T, TupleType, Attributes...>::value;
}
template <typename T, typename Registry, std::size_t Index, typename... Attributes>
constexpr void item_query_push_iterator(iterator_T<Registry>* result, const Registry& registry, std::size_t& position)
{
    using tuple_type = typename registry_traits<Registry>::entries_type;
    using entry = std::tuple_element_t<Index, tuple_type>;
    if constexpr (item_query_match<entry, T, tuple_type, Attributes...>::value)
        result[position++] = iterator_T<Registry>(registry, Index);
}
template <typename T, typename Registry, std::size_t Index, typename... Attributes>
constexpr void field_query_push_iterator(iterator_T<Registry>* result, const Registry& registry, std::size_t& position)
{
    using tuple_type = typename registry_traits<Registry>::entries_type;
    using entry = std::tuple_element_t<Index, tuple_type>;
    if constexpr (field_query_match<entry, T, tuple_type, Attributes...>::value)
        result[position++] = iterator_T<Registry>(registry, Index);
}
template <typename Entry, typename T, typename TupleType, typename... Attributes>
struct apply_entry_dispatch final
{
    template <typename Function>
    static constexpr void run(Function& function)
    {
        if constexpr (item_query_match<Entry, T, TupleType, Attributes...>::value)
            function(Entry::item);
        else if constexpr (field_query_match<Entry, T, TupleType, Attributes...>::value)
            function(Entry::field);
    }
};
}
// MARK: query
template <typename T, typename... Attributes, typename Registry>
requires (sizeof...(Attributes) > 0 && registry_like<Registry> && (std::is_enum_v<T> || std::is_class_v<T> || std::is_union_v<T>))
constexpr auto query(const Registry& registry)
{
    if constexpr (std::is_enum_v<T>)
    {
        using tuple_type = typename registry_traits<Registry>::entries_type;
        constexpr std::size_t count = item_query_count<T, tuple_type, Attributes...>();
        std::array<iterator_T<Registry>, count> result{};
        std::size_t position = 0;
        [&]<std::size_t... Indices>(std::index_sequence<Indices...>)
        {
            (item_query_push_iterator<T, Registry, Indices, Attributes...>(result.data(), registry, position), ...);
        }(std::make_index_sequence<std::tuple_size_v<tuple_type> >{});
        return result;
    }
    else
    {
        using tuple_type = typename registry_traits<Registry>::entries_type;
        constexpr std::size_t count = field_query_count<T, tuple_type, Attributes...>();
        std::array<iterator_T<Registry>, count> result{};
        std::size_t position = 0;
        [&]<std::size_t... Indices>(std::index_sequence<Indices...>)
        {
            (field_query_push_iterator<T, Registry, Indices, Attributes...>(result.data(), registry, position), ...);
        }(std::make_index_sequence<std::tuple_size_v<tuple_type> >{});
        return result;
    }
}
// MARK: apply
template <typename T, typename... Attributes, typename Registry, typename Function>
requires (sizeof...(Attributes) > 0 && registry_like<Registry> && (std::is_enum_v<T> || std::is_class_v<T> || std::is_union_v<T>))
constexpr void apply(const Registry&, Function&& function)
{
    using tuple_type = typename registry_traits<Registry>::entries_type;
    [&]<std::size_t... Indices>(std::index_sequence<Indices...>)
    {
        (
            apply_entry_dispatch<
                std::tuple_element_t<Indices, tuple_type>,
                T,
                tuple_type,
                Attributes...
            >::run(function),
            ...
        );
    }(std::make_index_sequence<std::tuple_size_v<tuple_type> >{});
}
}
namespace kawaii::refl
{
using ::kawaii_internal::refl::type;
using ::kawaii_internal::refl::item;
using ::kawaii_internal::refl::field;
using ::kawaii_internal::refl::combine;
using ::kawaii_internal::refl::has;
using ::kawaii_internal::refl::get;
using ::kawaii_internal::refl::query;
using ::kawaii_internal::refl::apply;
}
