// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef KAWAII_REFL_KAWAII_REFL_ATTRIBUTE_HXX
#define KAWAII_REFL_KAWAII_REFL_ATTRIBUTE_HXX
#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

#ifndef KAWAII_REFL_ATTRIBUTE_REGISTRY_TREE
#define KAWAII_REFL_ATTRIBUTE_REGISTRY_TREE 1
#endif
#ifndef KAWAII_REFL_ATTRIBUTE_JUMP_TABLE_GET
#ifdef NDEBUG
#define KAWAII_REFL_ATTRIBUTE_JUMP_TABLE_GET 1
#else
#define KAWAII_REFL_ATTRIBUTE_JUMP_TABLE_GET 0
#endif
#endif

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
// MARK: key
struct key_tag_type final {};
struct key_tag_item final {};
struct key_tag_field final {};
template <typename Owner>
struct type_key final
{
    using tag = key_tag_type;
    using owner_type = Owner;
};
template <typename Tag, typename Owner, auto Value>
struct keyed_key final
{
    using tag = Tag;
    using owner_type = Owner;
    static constexpr auto value = Value;
};
template <typename Owner, auto Item>
using item_key = keyed_key<key_tag_item, Owner, Item>;
template <typename Owner, auto Field>
using field_key = keyed_key<key_tag_field, Owner, Field>;
// MARK: entry
template <typename Key, typename Attribute>
struct attribute_entry
{
    using key_type = Key;
    using owner_type = typename Key::owner_type;
    using attribute_type = Attribute;
    Attribute value;
};
// MARK: entry list
template <typename... Entries>
struct entry_list final {};
template <typename Left, typename Right>
struct entry_list_join;
template <typename... Left, typename... Right>
struct entry_list_join<entry_list<Left...>, entry_list<Right...> > final
{
    using type = entry_list<Left..., Right...>;
};
template <typename... Lists>
struct entry_lists_join;
template <>
struct entry_lists_join<> final
{
    using type = entry_list<>;
};
template <typename Only>
struct entry_lists_join<Only> final
{
    using type = Only;
};
template <typename First, typename Second, typename... Rest>
struct entry_lists_join<First, Second, Rest...> final
{
    using type = typename entry_lists_join<typename entry_list_join<First, Second>::type, Rest...>::type;
};
template <typename... Lists>
using entry_lists_join_t = typename entry_lists_join<Lists...>::type;
template <typename List>
struct entry_list_size;
template <typename... Entries>
struct entry_list_size<entry_list<Entries...> > final
{
    static constexpr std::size_t value = sizeof...(Entries);
};
// MARK: attribute list
template <typename... Attributes>
struct attribute_pack final {};
template <typename First, typename... Rest>
struct first_type final
{
    using type = First;
};
template <typename... Types>
using first_type_t = typename first_type<Types...>::type;
// MARK: present
template <typename Registry, typename Entry, typename Attribute>
inline constexpr bool entry_present_v =
    std::is_base_of_v<attribute_entry<typename Entry::key_type, Attribute>, Registry>;
// MARK: match
template <typename Registry, typename Entry, typename T, typename KeyTag, typename AttributeList>
inline constexpr bool entry_matches_v = false;
template <typename Registry, typename Entry, typename T, typename KeyTag, typename... Attributes>
inline constexpr bool entry_matches_v<Registry, Entry, T, KeyTag, attribute_pack<Attributes...> > =
    std::is_same_v<typename Entry::key_type::tag, KeyTag> &&
    std::is_same_v<typename Entry::owner_type, T> &&
    std::is_same_v<typename Entry::attribute_type, first_type_t<Attributes...> > &&
    (std::is_base_of_v<attribute_entry<typename Entry::key_type, Attributes>, Registry> && ...);
}
using namespace attribute_detail;
// MARK: registry
template <typename... Entries>
struct registry : Entries...
{
    using registry_marker = void;
    using entries_type = std::tuple<Entries...>;
    static constexpr std::size_t size = sizeof...(Entries);
};
// MARK: registry group
template <typename... Registries>
struct registry_group : Registries...
{
    using registry_marker = void;
    static constexpr std::size_t size = (Registries::size + ... + std::size_t{0});
};
// MARK: entry list of a registry
namespace attribute_detail
{
template <typename Registry>
struct entries_of;
template <typename... Entries>
struct entries_of<registry<Entries...> > final
{
    using type = entry_list<Entries...>;
};
template <typename... Registries>
struct entries_of<registry_group<Registries...> > final
{
    using type = entry_lists_join_t<typename entries_of<Registries>::type...>;
};
template <typename Registry>
using entries_list_t = typename entries_of<std::remove_cvref_t<Registry> >::type;
template <typename Registry>
inline constexpr std::size_t entries_count_v = entry_list_size<entries_list_t<Registry> >::value;
template <typename T>
concept registry_like = requires { typename T::registry_marker; };
}
// MARK: combine operator
#if KAWAII_REFL_ATTRIBUTE_REGISTRY_TREE
template <typename Left, typename Right>
requires (attribute_detail::registry_like<Left> && attribute_detail::registry_like<Right>)
constexpr auto operator+(const Left& left, const Right& right)
{
    return registry_group<Left, Right>{ left, right };
}
#else
template <typename... LeftEntries, typename... RightEntries>
constexpr auto operator+(const registry<LeftEntries...>& left, const registry<RightEntries...>& right)
{
    return registry<LeftEntries..., RightEntries...>{
        static_cast<const LeftEntries&>(left)...,
        static_cast<const RightEntries&>(right)...
    };
}
#endif
// MARK: factory
template <typename T, attributable... Attributes>
constexpr auto type(Attributes... attributes)
{
    using view_type = registry<attribute_entry<type_key<T>, std::remove_cvref_t<Attributes> >...>;
    return view_type{
        attribute_entry<type_key<T>, std::remove_cvref_t<Attributes> >{ attributes }...
    };
}
template <typename T, auto Item, attributable... Attributes>
requires (std::is_enum_v<T> && std::is_same_v<std::remove_cv_t<T>, std::remove_cv_t<decltype(Item)> >)
constexpr auto item(Attributes... attributes)
{
    using view_type = registry<attribute_entry<item_key<T, Item>, std::remove_cvref_t<Attributes> >...>;
    return view_type{
        attribute_entry<item_key<T, Item>, std::remove_cvref_t<Attributes> >{ attributes }...
    };
}
template <typename T, auto Field, attributable... Attributes>
requires (std::is_member_object_pointer_v<decltype(Field)> && std::is_same_v<T, member_pointer_class_t<decltype(Field)> >)
constexpr auto field(Attributes... attributes)
{
    using view_type = registry<attribute_entry<field_key<T, Field>, std::remove_cvref_t<Attributes> >...>;
    return view_type{
        attribute_entry<field_key<T, Field>, std::remove_cvref_t<Attributes> >{ attributes }...
    };
}
// MARK: combine
constexpr auto combine() noexcept
{
    return registry<>{};
}
#if KAWAII_REFL_ATTRIBUTE_REGISTRY_TREE
template <typename Only>
requires (attribute_detail::registry_like<Only>)
constexpr auto combine(Only only)
{
    return only;
}
template <typename First, typename Second, typename... Rest>
requires (attribute_detail::registry_like<First> && attribute_detail::registry_like<Second> && (attribute_detail::registry_like<Rest> && ...))
constexpr auto combine(First first, Second second, Rest... rest)
{
    return registry_group<First, Second, Rest...>{ first, second, rest... };
}
#else
template <typename... Registries>
constexpr auto combine(Registries... registries)
{
    if constexpr (sizeof...(Registries) == 0)
        return registry<>{};
    else
        return (registries + ...);
}
#endif
// MARK: runtime detail
template <typename T, typename Attribute, typename Registry, typename Entry, typename Key>
constexpr const Attribute* item_attribute_at_entry([[maybe_unused]] const Registry& registries, [[maybe_unused]] Key item) noexcept
{
    if constexpr (std::is_same_v<typename Entry::key_type::tag, key_tag_item> &&
                  std::is_same_v<typename Entry::owner_type, T> &&
                  std::is_same_v<typename Entry::attribute_type, Attribute>)
    {
        if (Entry::key_type::value == item)
            return std::addressof(static_cast<const attribute_entry<typename Entry::key_type, Attribute>&>(registries).value);
    }
    return nullptr;
}
template <typename T, typename Attribute, typename Registry, typename Key, typename... Entries>
constexpr const Attribute* item_attribute_in(const Registry& registries, Key item, entry_list<Entries...>) noexcept
{
    const Attribute* found = nullptr;
    ((found = found ? found : item_attribute_at_entry<T, Attribute, Registry, Entries>(registries, item)), ...);
    return found;
}
template <typename T, typename Attribute, typename Registry, typename Entry, typename Field>
constexpr const Attribute* field_attribute_at_entry([[maybe_unused]] const Registry& registries, [[maybe_unused]] Field field) noexcept
{
    if constexpr (std::is_same_v<typename Entry::key_type::tag, key_tag_field> &&
                  std::is_same_v<typename Entry::owner_type, T> &&
                  std::is_same_v<typename Entry::attribute_type, Attribute>)
    {
        if constexpr (std::is_same_v<std::remove_cv_t<Field>, std::remove_cv_t<decltype(Entry::key_type::value)> >)
        {
            if (Entry::key_type::value == field)
                return std::addressof(static_cast<const attribute_entry<typename Entry::key_type, Attribute>&>(registries).value);
        }
    }
    return nullptr;
}
template <typename T, typename Attribute, typename Registry, typename Field, typename... Entries>
constexpr const Attribute* field_attribute_in(const Registry& registries, Field field, entry_list<Entries...>) noexcept
{
    const Attribute* found = nullptr;
    ((found = found ? found : field_attribute_at_entry<T, Attribute, Registry, Entries>(registries, field)), ...);
    return found;
}
// MARK: has
template <typename T, typename Attribute, typename Registry>
requires (attribute_detail::registry_like<Registry>)
constexpr bool has(const Registry&) noexcept
{
    return std::is_base_of_v<attribute_entry<type_key<T>, Attribute>, Registry>;
}
template <typename T, auto Item, typename Attribute, typename Registry>
requires (attribute_detail::registry_like<Registry> && std::is_enum_v<T>)
constexpr bool has(const Registry&) noexcept
{
    return std::is_base_of_v<attribute_entry<item_key<T, Item>, Attribute>, Registry>;
}
template <typename T, auto Field, typename Attribute, typename Registry>
requires (attribute_detail::registry_like<Registry> && std::is_member_object_pointer_v<decltype(Field)>)
constexpr bool has(const Registry&) noexcept
{
    return std::is_base_of_v<attribute_entry<field_key<T, Field>, Attribute>, Registry>;
}
template <typename T, typename Attribute, typename Registry>
requires (attribute_detail::registry_like<Registry> && std::is_enum_v<T>)
constexpr bool has(const Registry& registries, T item) noexcept
{
    return item_attribute_in<T, Attribute>(registries, item, attribute_detail::entries_list_t<Registry>{}) != nullptr;
}
template <typename T, typename Attribute, typename Field, typename Registry>
requires (attribute_detail::registry_like<Registry> && std::is_member_object_pointer_v<Field> && std::is_same_v<T, member_pointer_class_t<Field> >)
constexpr bool has(const Registry& registries, Field field) noexcept
{
    return field_attribute_in<T, Attribute>(registries, field, attribute_detail::entries_list_t<Registry>{}) != nullptr;
}
// MARK: get
template <typename T, typename Attribute, typename Registry>
requires (attribute_detail::registry_like<Registry>)
constexpr const Attribute& get(const Registry& registries) noexcept
{
    static_assert(
        std::is_base_of_v<attribute_entry<type_key<T>, Attribute>, Registry>,
        "kawaii::refl: type attribute not registered"
    );
    return static_cast<const attribute_entry<type_key<T>, Attribute>&>(registries).value;
}
template <typename T, auto Item, typename Attribute, typename Registry>
requires (attribute_detail::registry_like<Registry> && std::is_enum_v<T>)
constexpr const Attribute& get(const Registry& registries) noexcept
{
    static_assert(
        std::is_base_of_v<attribute_entry<item_key<T, Item>, Attribute>, Registry>,
        "kawaii::refl: item attribute not registered"
    );
    return static_cast<const attribute_entry<item_key<T, Item>, Attribute>&>(registries).value;
}
template <typename T, auto Field, typename Attribute, typename Registry>
requires (attribute_detail::registry_like<Registry> && std::is_member_object_pointer_v<decltype(Field)>)
constexpr const Attribute& get(const Registry& registries) noexcept
{
    static_assert(
        std::is_base_of_v<attribute_entry<field_key<T, Field>, Attribute>, Registry>,
        "kawaii::refl: field attribute not registered"
    );
    return static_cast<const attribute_entry<field_key<T, Field>, Attribute>&>(registries).value;
}
template <typename T, typename Attribute, typename Registry>
requires (attribute_detail::registry_like<Registry> && std::is_enum_v<T>)
constexpr const Attribute& get(const Registry& registries, T item) noexcept
{
    const Attribute* found = item_attribute_in<T, Attribute>(registries, item, attribute_detail::entries_list_t<Registry>{});
    assert(found != nullptr && "kawaii::refl: item attribute not registered");
    return *found;
}
template <typename T, typename Attribute, typename Field, typename Registry>
requires (attribute_detail::registry_like<Registry> && std::is_member_object_pointer_v<Field> && std::is_same_v<T, member_pointer_class_t<Field> >)
constexpr const Attribute& get(const Registry& registries, Field field) noexcept
{
    const Attribute* found = field_attribute_in<T, Attribute>(registries, field, attribute_detail::entries_list_t<Registry>{});
    assert(found != nullptr && "kawaii::refl: field attribute not registered");
    return *found;
}
// MARK: iterator detail
namespace attribute_detail
{
template <typename Attribute, typename Registry, typename... Entries>
constexpr auto make_present_table(entry_list<Entries...>) noexcept
{
    return std::array<bool, sizeof...(Entries)>{
        entry_present_v<Registry, Entries, Attribute>...
    };
}
template <typename Registry, typename Attribute>
inline constexpr auto present_table_v = make_present_table<Attribute, Registry>(entries_list_t<Registry>{});
#if KAWAII_REFL_ATTRIBUTE_JUMP_TABLE_GET
template <typename Attribute, typename Entry, typename Registry>
struct entry_reader final
{
    static constexpr const Attribute* read(const Registry& registries)
    {
        return std::addressof(static_cast<const attribute_entry<typename Entry::key_type, Attribute>&>(registries).value);
    }
};
template <typename Attribute, typename Entry, typename Registry>
inline constexpr auto entry_reader_v = [] () -> const Attribute* (*)(const Registry&)
{
    if constexpr (entry_present_v<Registry, Entry, Attribute>)
        return &entry_reader<Attribute, Entry, Registry>::read;
    else
        return nullptr;
}();
template <typename Attribute, typename Registry, typename... Entries>
constexpr auto make_reader_table(entry_list<Entries...>) noexcept
{
    return std::array<const Attribute* (*)(const Registry&), sizeof...(Entries)>{
        entry_reader_v<Attribute, Entries, Registry>...
    };
}
template <typename Registry, typename Attribute>
inline constexpr auto reader_table_v = make_reader_table<Attribute, Registry>(entries_list_t<Registry>{});
#else
template <typename Attribute, std::size_t Index, typename Entry, typename Registry>
constexpr const Attribute* entry_attribute_value([[maybe_unused]] std::size_t anchor, [[maybe_unused]] const Registry& registries) noexcept
{
    if constexpr (entry_present_v<Registry, Entry, Attribute>)
    {
        if (anchor == Index)
            return std::addressof(static_cast<const attribute_entry<typename Entry::key_type, Attribute>&>(registries).value);
    }
    return nullptr;
}
template <typename Attribute, typename Registry, std::size_t... Indices, typename... Entries>
constexpr const Attribute* attribute_value_at(std::size_t anchor, const Registry& registries, std::index_sequence<Indices...>, entry_list<Entries...>) noexcept
{
    const Attribute* found = nullptr;
    ((found = found ? found : entry_attribute_value<Attribute, Indices, Entries, Registry>(anchor, registries)), ...);
    return found;
}
#endif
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
        const auto& table = attribute_detail::present_table_v<Registry, Attribute>;
        return m_anchor < table.size() && table[m_anchor];
    }
    template <typename Attribute>
    constexpr const Attribute& get() const noexcept
    {
        assert(m_registry != nullptr);
#if KAWAII_REFL_ATTRIBUTE_JUMP_TABLE_GET
        const auto& table = attribute_detail::reader_table_v<Registry, Attribute>;
        const Attribute* found = m_anchor < table.size() ? table[m_anchor](*m_registry) : nullptr;
#else
        constexpr std::size_t count = attribute_detail::entries_count_v<Registry>;
        const Attribute* found = m_anchor < count
            ? attribute_detail::attribute_value_at<Attribute>(
                m_anchor,
                *m_registry,
                std::make_index_sequence<count>{},
                attribute_detail::entries_list_t<Registry>{})
            : nullptr;
#endif
        assert(found != nullptr);
        return *found;
    }
};
// MARK: query detail
namespace attribute_detail
{
template <typename T, typename KeyTag, typename AttributeList, typename Registry, typename... Entries>
constexpr std::size_t match_count() noexcept
{
    return (std::size_t{0} + ... + (entry_matches_v<Registry, Entries, T, KeyTag, AttributeList> ? std::size_t{1} : std::size_t{0}));
}
template <std::size_t Index, typename Entry, typename Registry, typename T, typename KeyTag, typename AttributeList>
constexpr void push_matched_entry([[maybe_unused]] iterator_T<Registry>* result, [[maybe_unused]] const Registry& registry, [[maybe_unused]] std::size_t& position) noexcept
{
    if constexpr (entry_matches_v<Registry, Entry, T, KeyTag, AttributeList>)
        result[position++] = iterator_T<Registry>(registry, Index);
}
template <typename T, typename KeyTag, typename AttributeList, typename Registry, typename... Entries>
constexpr auto query_registry(const Registry& registry, entry_list<Entries...>)
{
    using iterator_type = iterator_T<Registry>;
    constexpr std::size_t count = match_count<T, KeyTag, AttributeList, Registry, Entries...>();
    std::array<iterator_type, count> result{};
    std::size_t position = 0;
    [&]<std::size_t... Indices>(std::index_sequence<Indices...>)
    {
        (push_matched_entry<Indices, Entries, Registry, T, KeyTag, AttributeList>(result.data(), registry, position), ...);
    }(std::make_index_sequence<sizeof...(Entries)>{});
    return result;
}
}
// MARK: query
template <typename T, typename... Attributes, typename Registry>
requires (sizeof...(Attributes) > 0 && attribute_detail::registry_like<Registry> && (std::is_enum_v<T> || std::is_class_v<T> || std::is_union_v<T>))
constexpr auto query(const Registry& registry)
{
    using key_tag = std::conditional_t<std::is_enum_v<T>, key_tag_item, key_tag_field>;
    return attribute_detail::query_registry<T, key_tag, attribute_pack<Attributes...> >(registry, attribute_detail::entries_list_t<Registry>{});
}
// MARK: apply detail
namespace attribute_detail
{
template <typename T, typename KeyTag, typename AttributeList, typename Entry, typename Registry, typename Function>
constexpr void apply_matched_entry([[maybe_unused]] Function& function) noexcept
{
    if constexpr (entry_matches_v<Registry, Entry, T, KeyTag, AttributeList>)
        function(Entry::key_type::value);
}
template <typename T, typename KeyTag, typename AttributeList, typename Registry, typename Function, typename... Entries>
constexpr void apply_registry(const Registry&, Function& function, entry_list<Entries...>) noexcept
{
    (apply_matched_entry<T, KeyTag, AttributeList, Entries, Registry>(function), ...);
}
}
// MARK: apply
template <typename T, typename... Attributes, typename Registry, typename Function>
requires (sizeof...(Attributes) > 0 && attribute_detail::registry_like<Registry> && (std::is_enum_v<T> || std::is_class_v<T> || std::is_union_v<T>))
constexpr void apply(const Registry& registry, Function&& function)
{
    using key_tag = std::conditional_t<std::is_enum_v<T>, key_tag_item, key_tag_field>;
    attribute_detail::apply_registry<T, key_tag, attribute_pack<Attributes...> >(registry, function, attribute_detail::entries_list_t<Registry>{});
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

#endif
