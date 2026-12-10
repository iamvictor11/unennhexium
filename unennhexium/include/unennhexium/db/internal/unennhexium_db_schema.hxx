// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#ifndef UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_SCHEMA_HXX
#define UNENNHEXIUM_DB_INTERNAL_UNENNHEXIUM_DB_SCHEMA_HXX
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace unennhexium_internal_db
{
// MARK: member_pointer_traits / tags
template <typename T>
struct member_pointer_traits;
template <typename RowType, typename MemberType>
struct member_pointer_traits<MemberType RowType::*>
{
    using row_type = RowType;
    using type = MemberType;
};
struct primary_key final {};
struct star final {};
struct asc final {};
struct desc final {};
// Join kinds: passed as the first argument of join(); omitting it means inner.
struct inner final {};
struct left final {};
struct right final {};
struct full final {};
struct cross final {};
template <typename T>
inline constexpr bool is_join_kind_v =
    std::is_same_v<T, inner> ||
    std::is_same_v<T, left> ||
    std::is_same_v<T, right> ||
    std::is_same_v<T, full> ||
    std::is_same_v<T, cross>;
// A left join (or full join) null-extends the joined side.
template <typename Kind>
inline constexpr bool is_left_extended_v = std::is_same_v<Kind, left> || std::is_same_v<Kind, full>;
// A right join (or full join) null-extends the left side; only allowed on the last joined table.
template <typename Kind>
inline constexpr bool is_right_extended_v = std::is_same_v<Kind, right> || std::is_same_v<Kind, full>;
// MARK: column
template <auto Member, typename KeyTag = void>
struct column final
{
    using traits = member_pointer_traits<decltype(Member)>;
    using row_type = typename traits::row_type;
    using type = typename traits::type;
    static constexpr auto member { Member };
    static constexpr bool primary { std::is_same_v<KeyTag, primary_key> };
};
template <typename T>
struct is_column final : std::false_type {};
template <auto Member, typename KeyTag>
struct is_column<column<Member, KeyTag>> final : std::true_type {};
template <typename T>
inline constexpr bool is_column_v = is_column<T>::value;
// MARK: column utilities
template <typename ColumnType>
using column_value_type_t = std::remove_cvref_t<typename ColumnType::type>;
template <typename Member>
using member_row_type_t = typename member_pointer_traits<std::remove_cvref_t<Member>>::row_type;
template <typename Member>
using member_value_type_t = std::remove_cvref_t<typename member_pointer_traits<std::remove_cvref_t<Member>>::type>;
template <auto Member>
using column_value_of = member_value_type_t<decltype(Member)>;
template <typename Member, typename Row, typename = void>
struct is_column_of final : std::false_type {};
template <typename Member, typename Row>
struct is_column_of<Member, Row, std::void_t<typename member_pointer_traits<std::remove_cvref_t<Member>>::row_type>> final :
    std::is_same<typename member_pointer_traits<std::remove_cvref_t<Member>>::row_type, Row> {};
template <typename Member, typename... Rows>
inline constexpr bool is_column_of_any_v = (is_column_of<Member, Rows>::value || ...);
// Whether two member pointers are the same column (different types are never equal).
template <auto Left, auto Right>
inline constexpr bool same_member_v = []
{
    if constexpr (std::is_same_v<std::remove_cvref_t<decltype(Left)>, std::remove_cvref_t<decltype(Right)>>)
        return Left == Right;
    else
        return false;
}();
// MARK: schema
template <typename... Columns>
struct schema final
{
    static_assert(
        sizeof...(Columns) > 0,
        "unennhexium::db::schema requires at least one column"
    );
    static_assert(
        (is_column_v<Columns> && ...),
        "unennhexium::db::schema requires db::column arguments"
    );
    using first_column = std::tuple_element_t<0, std::tuple<Columns...>>;
    using row_type = typename first_column::row_type;
    static_assert(
        (std::is_same_v<typename Columns::row_type, row_type> && ...),
        "unennhexium::db::schema requires every column to belong to the same row type"
    );
    using row_tuple = std::tuple<Columns...>;
    static constexpr size_t column_count = sizeof...(Columns);
    static constexpr size_t primary_count = (((Columns::primary) ? 1 : 0) + ...);
    static_assert(
        primary_count == 1,
        "unennhexium::db::schema requires exactly one column marked with db::primary_key"
    );
    inline static constexpr size_t primary_index = []
    {
        constexpr bool matches[] { Columns::primary..., false };
        for (size_t index = 0; index < sizeof...(Columns); ++index)
            if (matches[index])
                return index;
        return sizeof...(Columns);
    }();
};
template <typename T>
struct is_schema final : std::false_type {};
template <typename... Columns>
struct is_schema<schema<Columns...>> final : std::true_type {};
template <typename T>
inline constexpr bool is_schema_v = is_schema<T>::value;
// MARK: primary column
template <typename... Columns>
struct first_primary_column final
{
    using type = void;
};
template <typename Column, typename... Columns>
struct first_primary_column<Column, Columns...> final
{
    using type = std::conditional_t<
        Column::primary,
        Column,
        typename first_primary_column<Columns...>::type
    >;
};
template <typename Tuple>
struct first_primary_column_of;
template <typename... Columns>
struct first_primary_column_of<std::tuple<Columns...>> final
{
    using type = typename first_primary_column<Columns...>::type;
};
// MARK: index declaration
// Member pointers directly: column order is key order; a table may declare several indexes with different orders.
template <typename Tuple>
struct member_tuple_values;
template <typename... Members>
struct member_tuple_values<std::tuple<Members...>> final
{
    using type = std::tuple<member_value_type_t<Members>...>;
};
template <typename Tuple, size_t Prefix, typename = std::make_index_sequence<Prefix>>
struct member_tuple_prefix;
template <typename Tuple, size_t Prefix, size_t... Indices>
struct member_tuple_prefix<Tuple, Prefix, std::index_sequence<Indices...>> final
{
    using type = std::tuple<std::tuple_element_t<Indices, Tuple>...>;
};
template <auto... Members>
requires (
    sizeof...(Members) > 0 &&
    (std::is_member_object_pointer_v<std::remove_const_t<decltype(Members)>> && ...)
)
struct index final
{
    using member_tuple = std::tuple<std::remove_const_t<decltype(Members)>...>;
    using first_member_type = std::tuple_element_t<0, member_tuple>;
    using row_type = typename member_pointer_traits<first_member_type>::row_type;
    static_assert(
        (std::is_same_v<typename member_pointer_traits<std::remove_const_t<decltype(Members)>>::row_type, row_type> && ...),
        "unennhexium::db::index requires every column to belong to the same row type"
    );
    inline static constexpr auto members { std::make_tuple(Members...) };
    static constexpr size_t column_count = sizeof...(Members);
    template <size_t IndexIndex>
    using member_at = std::tuple_element_t<IndexIndex, member_tuple>;
    template <size_t IndexIndex>
    using value_at = member_value_type_t<member_at<IndexIndex>>;
    using key_type = typename member_tuple_values<member_tuple>::type;
    template <size_t Prefix>
    using prefix_key_type = typename member_tuple_values<
        typename member_tuple_prefix<member_tuple, Prefix>::type
    >::type;
};
template <typename T>
struct is_index final : std::false_type {};
template <auto... Members>
struct is_index<index<Members...>> final : std::true_type {};
template <typename T>
inline constexpr bool is_index_v = is_index<T>::value;
}
namespace unennhexium::db
{
using ::unennhexium_internal_db::primary_key;
using ::unennhexium_internal_db::star;
using ::unennhexium_internal_db::inner;
using ::unennhexium_internal_db::left;
using ::unennhexium_internal_db::right;
using ::unennhexium_internal_db::full;
using ::unennhexium_internal_db::cross;
using ::unennhexium_internal_db::asc;
using ::unennhexium_internal_db::desc;
using ::unennhexium_internal_db::column;
using ::unennhexium_internal_db::schema;
using ::unennhexium_internal_db::index;
}

#endif
